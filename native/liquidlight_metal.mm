// liquidlight_metal.mm: Apple Metal observer backend of the liquidlight reference core.
//
// The GPU kernel is the text of native/liquidlight_query.h (the same K-step query the C11 core compiles),
// built at run time. This host drives the Glass-Shatter experiment with two changes relative to the CPU host:
//   observe  the GPU computes the query samples of each active batch; the core commits them (ll_commit_batch);
//   audit    the GPU recomputes the full lattice; its samples must equal the persistent lattice
//            (ll_audit_rows_external), and the C11 audit must agree on the same frame (cross audit).
// The core state lives in one page-aligned arena that the GPU reads in place (shared memory, zero copies).
//
// API path: the Metal 4 command model (MTL4CommandQueue, MTL4CommandBuffer, MTL4ArgumentTable, MTL4Compiler)
// when the device supports it and every object is created; otherwise the classic MTLCommandQueue. The JSON
// document records which path executed.
//
// Build: clang++ -std=c++17 -O3 -Wall -Wextra -Werror -ObjC++ -fobjc-arc -framework Metal -framework Foundation

#import <Foundation/Foundation.h>
#import <Metal/Metal.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/mman.h>
#include <unistd.h>

#include "liquidlight_core.h"
#include "../tests/bench_glass_shatter.h"

static const char *kQueryText =
#include "liquidlight_query_msl.inc"
;

static const char *kKernels = R"MSL(
kernel void ll_k_active(const device LlQueryFrame *fr [[buffer(0)]],
                        const device uint *cells [[buffer(1)]],
                        const device uint *plate [[buffer(2)]],
                        const device uint *hil4 [[buffer(3)]],
                        const device uint *active [[buffer(4)]],
                        device uint *out [[buffer(5)]],
                        uint tid [[thread_position_in_grid]]) {
    const uint a = active[tid];
    const LlSample s = llq_observe(fr, cells, plate, hil4, a % fr->width, a / fr->width);
    out[tid * 3u] = s.w0;
    out[tid * 3u + 1u] = s.w1;
    out[tid * 3u + 2u] = s.w2;
}

kernel void ll_k_rows(const device LlQueryFrame *fr [[buffer(0)]],
                      const device uint *cells [[buffer(1)]],
                      const device uint *plate [[buffer(2)]],
                      const device uint *hil4 [[buffer(3)]],
                      const device uint *active [[buffer(4)]],
                      device uint *out [[buffer(5)]],
                      uint2 gid [[thread_position_in_grid]]) {
    const LlSample s = llq_observe(fr, cells, plate, hil4, gid.x, gid.y);
    const uint i = (gid.y * fr->width + gid.x) * 3u;
    out[i] = s.w0;
    out[i + 1u] = s.w1;
    out[i + 2u] = s.w2;
}
)MSL";

struct MetalCtx {
    id<MTLDevice> dev = nil;
    id<MTLCommandQueue> queue = nil;
    id<MTLComputePipelineState> psoActive = nil, psoRows = nil;
    // Metal 4 objects
    id<MTL4CommandQueue> queue4 = nil;
    id<MTL4CommandAllocator> alloc4 = nil;
    id<MTL4CommandBuffer> cb4 = nil;
    id<MTL4ArgumentTable> table4 = nil;
    id<MTLComputePipelineState> pso4Active = nil, pso4Rows = nil;
    id<MTLResidencySet> residency = nil;
    bool useMetal4 = false;
    std::string apiPath = "classic MTLCommandQueue";
    std::string fallbackReason;
    // per-run resources
    id<MTLBuffer> arenaBuf = nil, frameBuf = nil, outBuf = nil;
    uint8_t *arena = nullptr;
    uint64_t arenaBytes = 0;
    uint64_t offCells = 0, offPlate = 0, offHil4 = 0;
    uint32_t width = 0, height = 0;
    // ledgers
    LlBenchBackend *be = nullptr;
    uint64_t crossAuditFrames = 0, crossAuditCpuMismatch = 0, crossAuditGpuMismatch = 0, crossAuditDisagree = 0, dispatches = 0;
};

static MetalCtx g;

static std::string shaderSource() {
    std::string s = "#include <metal_stdlib>\nusing namespace metal;\n#define LLQ_MSL 1\n";
    s += kQueryText;
    s += kKernels;
    return s;
}

static MTLCompileOptions *compileOptions() {
    MTLCompileOptions *opt = [MTLCompileOptions new];
    opt.mathMode = MTLMathModeSafe;
    opt.languageVersion = MTLLanguageVersion4_0;
    return opt;
}

static bool setupClassic(NSString *src) {
    NSError *err = nil;
    id<MTLLibrary> lib = [g.dev newLibraryWithSource:src options:compileOptions() error:&err];
    if (!lib) { fprintf(stderr, "metal: library compile failed: %s\n", err.localizedDescription.UTF8String); return false; }
    g.psoActive = [g.dev newComputePipelineStateWithFunction:[lib newFunctionWithName:@"ll_k_active"] error:&err];
    g.psoRows = [g.dev newComputePipelineStateWithFunction:[lib newFunctionWithName:@"ll_k_rows"] error:&err];
    if (!g.psoActive || !g.psoRows) { fprintf(stderr, "metal: pipeline failed: %s\n", err.localizedDescription.UTF8String); return false; }
    g.queue = [g.dev newCommandQueue];
    return g.queue != nil;
}

static bool setupMetal4(NSString *src) {
    if (@available(macOS 26.0, *)) {
        if (![g.dev supportsFamily:MTLGPUFamilyMetal4]) { g.fallbackReason = "device does not report MTLGPUFamilyMetal4"; return false; }
        @try {
            NSError *err = nil;
            id<MTL4Compiler> compiler = [g.dev newCompilerWithDescriptor:[MTL4CompilerDescriptor new] error:&err];
            if (!compiler) { g.fallbackReason = "MTL4Compiler creation failed"; return false; }
            MTL4LibraryDescriptor *ld = [MTL4LibraryDescriptor new];
            ld.source = src;
            ld.options = compileOptions();
            ld.name = @"liquidlight";
            id<MTLLibrary> lib = [compiler newLibraryWithDescriptor:ld error:&err];
            if (!lib) { g.fallbackReason = std::string("MTL4 library compile failed: ") + (err ? err.localizedDescription.UTF8String : "?"); return false; }
            for (int k = 0; k < 2; k++) {
                MTL4LibraryFunctionDescriptor *fd = [MTL4LibraryFunctionDescriptor new];
                fd.name = k == 0 ? @"ll_k_active" : @"ll_k_rows";
                fd.library = lib;
                MTL4ComputePipelineDescriptor *pd = [MTL4ComputePipelineDescriptor new];
                pd.computeFunctionDescriptor = fd;
                id<MTLComputePipelineState> pso = [compiler newComputePipelineStateWithDescriptor:pd compilerTaskOptions:nil error:&err];
                if (!pso) { g.fallbackReason = std::string("MTL4 pipeline failed: ") + (err ? err.localizedDescription.UTF8String : "?"); return false; }
                if (k == 0) g.pso4Active = pso; else g.pso4Rows = pso;
            }
            g.queue4 = [g.dev newMTL4CommandQueue];
            g.alloc4 = [g.dev newCommandAllocator];
            g.cb4 = [g.dev newCommandBuffer];
            MTL4ArgumentTableDescriptor *td = [MTL4ArgumentTableDescriptor new];
            td.maxBufferBindCount = 6;
            g.table4 = [g.dev newArgumentTableWithDescriptor:td error:&err];
            if (!g.queue4 || !g.alloc4 || !g.cb4 || !g.table4) { g.fallbackReason = "MTL4 queue, allocator, command buffer or argument table creation failed"; return false; }
            return true;
        } @catch (NSException *ex) {
            g.fallbackReason = std::string("MTL4 exception: ") + ex.reason.UTF8String;
            return false;
        }
    }
    g.fallbackReason = "operating system older than macOS 26";
    return false;
}

// Runs one compute dispatch and waits for it. Returns the GPU execution time in seconds.
static double dispatch(bool rows, uint64_t activeOffset, uint32_t countX, uint32_t countY) {
    g.dispatches++;
    if (g.useMetal4) {
        if (@available(macOS 26.0, *)) {
            id<MTLComputePipelineState> pso = rows ? g.pso4Rows : g.pso4Active;
            [g.alloc4 reset];
            [g.cb4 beginCommandBufferWithAllocator:g.alloc4];
            id<MTL4ComputeCommandEncoder> enc = [g.cb4 computeCommandEncoder];
            [enc setComputePipelineState:pso];
            [g.table4 setAddress:g.frameBuf.gpuAddress atIndex:0];
            [g.table4 setAddress:g.arenaBuf.gpuAddress + g.offCells atIndex:1];
            [g.table4 setAddress:g.arenaBuf.gpuAddress + g.offPlate atIndex:2];
            [g.table4 setAddress:g.arenaBuf.gpuAddress + g.offHil4 atIndex:3];
            [g.table4 setAddress:g.arenaBuf.gpuAddress + activeOffset atIndex:4];
            [g.table4 setAddress:g.outBuf.gpuAddress atIndex:5];
            [enc setArgumentTable:g.table4];
            const NSUInteger w = pso.threadExecutionWidth;
            if (rows) [enc dispatchThreads:MTLSizeMake(countX, countY, 1) threadsPerThreadgroup:MTLSizeMake(w, pso.maxTotalThreadsPerThreadgroup / w, 1)];
            else [enc dispatchThreads:MTLSizeMake(countX, 1, 1) threadsPerThreadgroup:MTLSizeMake(w, 1, 1)];
            [enc endEncoding];
            [g.cb4 endCommandBuffer];
            dispatch_semaphore_t done = dispatch_semaphore_create(0);
            __block double gpu = 0.0;
            __block bool failed = false;
            MTL4CommitOptions *opts = [MTL4CommitOptions new];
            [opts addFeedbackHandler:^(id<MTL4CommitFeedback> fb) {
                gpu = fb.GPUEndTime - fb.GPUStartTime;
                failed = fb.error != nil;
                dispatch_semaphore_signal(done);
            }];
            id<MTL4CommandBuffer> list[1] = { g.cb4 };
            [g.queue4 commit:list count:1 options:opts];
            dispatch_semaphore_wait(done, DISPATCH_TIME_FOREVER);
            if (failed) { fprintf(stderr, "metal: MTL4 commit reported an error\n"); exit(4); }
            return gpu;
        }
    }
    id<MTLComputePipelineState> pso = rows ? g.psoRows : g.psoActive;
    id<MTLCommandBuffer> cb = [g.queue commandBuffer];
    id<MTLComputeCommandEncoder> enc = [cb computeCommandEncoder];
    [enc setComputePipelineState:pso];
    [enc setBuffer:g.frameBuf offset:0 atIndex:0];
    [enc setBuffer:g.arenaBuf offset:g.offCells atIndex:1];
    [enc setBuffer:g.arenaBuf offset:g.offPlate atIndex:2];
    [enc setBuffer:g.arenaBuf offset:g.offHil4 atIndex:3];
    [enc setBuffer:g.arenaBuf offset:activeOffset atIndex:4];
    [enc setBuffer:g.outBuf offset:0 atIndex:5];
    const NSUInteger w = pso.threadExecutionWidth;
    if (rows) [enc dispatchThreads:MTLSizeMake(countX, countY, 1) threadsPerThreadgroup:MTLSizeMake(w, pso.maxTotalThreadsPerThreadgroup / w, 1)];
    else [enc dispatchThreads:MTLSizeMake(countX, 1, 1) threadsPerThreadgroup:MTLSizeMake(w, 1, 1)];
    [enc endEncoding];
    [cb commit];
    [cb waitUntilCompleted];
    if (cb.error) { fprintf(stderr, "metal: command buffer error: %s\n", cb.error.localizedDescription.UTF8String); exit(4); }
    return cb.GPUEndTime - cb.GPUStartTime;
}

static void *metalArenaAlloc(void *, uint64_t bytes) {
    const uint64_t page = (uint64_t)getpagesize();
    g.arenaBytes = (bytes + page - 1) / page * page;
    void *p = mmap(nullptr, (size_t)g.arenaBytes, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
    if (p == MAP_FAILED) return nullptr;
    g.arena = (uint8_t *)p;
    return p;
}

static void metalArenaFree(void *, void *arena, uint64_t) {
    munmap(arena, (size_t)g.arenaBytes);
    g.arena = nullptr;
}

static void metalPrepare(void *) {
    @autoreleasepool {
        const LiquidLightFrameHeader *h = ll_frame_header();
        g.width = h->width; g.height = h->height;
        g.arenaBuf = [g.dev newBufferWithBytesNoCopy:g.arena length:(NSUInteger)g.arenaBytes
                                             options:MTLResourceStorageModeShared deallocator:nil];
        g.frameBuf = [g.dev newBufferWithBytes:ll_debug_ptr(4) length:(NSUInteger)ll_debug_bytes(4)
                                       options:MTLResourceStorageModeShared];
        g.outBuf = [g.dev newBufferWithLength:(NSUInteger)g.width * g.height * 12u options:MTLResourceStorageModeShared];
        if (!g.arenaBuf || !g.frameBuf || !g.outBuf) { fprintf(stderr, "metal: buffer creation failed\n"); exit(4); }
        g.offCells = (uint64_t)((uint8_t *)ll_cell_words() - g.arena);
        g.offPlate = (uint64_t)((uint8_t *)ll_plate_words() - g.arena);
        g.offHil4 = (uint64_t)((uint8_t *)ll_debug_ptr(3) - g.arena);
        if (g.useMetal4) {
            if (@available(macOS 26.0, *)) {
                NSError *err = nil;
                g.residency = [g.dev newResidencySetWithDescriptor:[MTLResidencySetDescriptor new] error:&err];
                if (!g.residency) { fprintf(stderr, "metal: residency set failed\n"); exit(4); }
                [g.residency addAllocation:g.arenaBuf];
                [g.residency addAllocation:g.frameBuf];
                [g.residency addAllocation:g.outBuf];
                [g.residency commit];
                [g.queue4 addResidencySet:g.residency];
            }
        }
    }
}

static void metalRelease(void *) {
    @autoreleasepool {
        if (g.useMetal4 && g.residency) {
            if (@available(macOS 26.0, *)) [g.queue4 removeResidencySet:g.residency];
        }
        g.residency = nil; g.arenaBuf = nil; g.frameBuf = nil; g.outBuf = nil;
    }
}

static void metalObserve(void *, uint32_t first, uint32_t count) {
    @autoreleasepool {
        const uint64_t activeOffset = (uint64_t)((const uint8_t *)ll_active_list() - g.arena) + (uint64_t)first * 4u;
        const double gpu = dispatch(false, activeOffset, count, 1);
        g.be->gpu_observe_s += gpu;
        g.be->gpu_observe_items += count;
        ll_commit_batch(first, count, (const uint32_t *)g.outBuf.contents);
    }
}

static uint32_t metalAudit(void *) {
    @autoreleasepool {
        const double gpu = dispatch(true, 0, g.width, g.height);
        g.be->gpu_audit_s += gpu;
        g.be->gpu_audit_items += (uint64_t)g.width * g.height;
        // cross audit: the C11 query on the same frame must reach the same verdict on every observer.
        // The C11 pass runs first and the audit ledger is reset, so the ledger the experiment reads
        // reflects exactly one pass (the GPU samples).
        const uint32_t cpuBad = ll_audit_rows(0, g.height);
        ll_audit_reset();
        const uint32_t gpuBad = ll_audit_rows_external(0, g.height, (const uint32_t *)g.outBuf.contents);
        g.crossAuditFrames++;
        if (cpuBad != gpuBad) g.crossAuditDisagree++;
        g.crossAuditCpuMismatch += cpuBad;
        g.crossAuditGpuMismatch += gpuBad;
        return gpuBad > cpuBad ? gpuBad : cpuBad;
    }
}

static void metalDescribe(void *, FILE *f) {
    fprintf(f, "  \"metal\": {\"device\": \"%s\", \"family_metal4\": %s, \"family_metal3\": %s, \"unified_memory\": %s, "
               "\"api_path\": \"%s\", \"fallback_reason\": \"%s\", \"shading_language\": \"MSL 4.0\", \"math_mode\": \"safe\", "
               "\"kernel_source\": \"native/liquidlight_query.h compiled at run time (same text as the C11 core)\", "
               "\"arena\": \"one page-aligned shared buffer read in place\", "
               "\"observe_batch_threads\": \"one compute dispatch per batch of up to 4,096 active observers\"},\n",
            g.dev.name.UTF8String,
            [g.dev supportsFamily:MTLGPUFamilyMetal4] ? "true" : "false",
            [g.dev supportsFamily:MTLGPUFamilyMetal3] ? "true" : "false",
            g.dev.hasUnifiedMemory ? "true" : "false",
            g.apiPath.c_str(), g.fallbackReason.c_str());
}

int main(int argc, char **argv) {
    @autoreleasepool {
        g.dev = MTLCreateSystemDefaultDevice();
        if (!g.dev) { fprintf(stderr, "metal: no device\n"); return 2; }
        bool forceClassic = false;
        for (int i = 1; i < argc; i++) if (!strcmp(argv[i], "--classic")) forceClassic = true;
        NSString *src = [NSString stringWithUTF8String:shaderSource().c_str()];
        if (!setupClassic(src)) return 3;
        if (forceClassic) g.fallbackReason = "classic path requested on the command line";
        else g.useMetal4 = setupMetal4(src);
        if (g.useMetal4) g.apiPath = "Metal 4 (MTL4CommandQueue, MTL4CommandBuffer, MTL4ArgumentTable, MTL4Compiler)";

        LlBenchBackend be;
        memset(&be, 0, sizeof be);
        be.name = g.useMetal4 ? "metal4-gpu-query+c11-commit" : "metal-classic-gpu-query+c11-commit";
        be.prepare = metalPrepare;
        be.observe = metalObserve;
        be.audit = metalAudit;
        be.release = metalRelease;
        be.describe = metalDescribe;
        be.arena_alloc = metalArenaAlloc;
        be.arena_free = metalArenaFree;
        g.be = &be;
        const int rc = ll_bench_main(argc, argv, &be);
        fprintf(stderr, "[metal] api_path=%s dispatches=%llu cross_audit_frames=%llu gpu_state_mismatch=%llu cpu_state_mismatch=%llu\n",
                g.apiPath.c_str(), (unsigned long long)g.dispatches, (unsigned long long)g.crossAuditFrames,
                (unsigned long long)g.crossAuditGpuMismatch, (unsigned long long)g.crossAuditCpuMismatch);
        // The two mismatch totals come from the frames of the suppressed-wake negative control, where a
        // nonzero count is the expected outcome; frames_with_different_verdict is the parity statement.
        printf("{\"metal_cross_audit\": {\"api_path\": \"%s\", \"dispatches\": %llu, \"audited_frames\": %llu, "
               "\"frames_with_different_verdict\": %llu, \"gpu_state_mismatch_total\": %llu, \"cpu_state_mismatch_total\": %llu}}\n",
               g.apiPath.c_str(), (unsigned long long)g.dispatches, (unsigned long long)g.crossAuditFrames,
               (unsigned long long)g.crossAuditDisagree,
               (unsigned long long)g.crossAuditGpuMismatch, (unsigned long long)g.crossAuditCpuMismatch);
        return rc;
    }
}
