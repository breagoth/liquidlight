# liquidlight: universal display-observer optical transport primitive (reference core, revision -00)
#
#   make            native builds, both wasm modules, the Metal host
#   make test       verification suite at -O0 and -O3 (transcripts must be byte-identical), hash vectors
#                   against independent oracles, wasm import check, driver verification
#   make parity     the Glass-Shatter experiment on -O0, -O3, wasm32 and Metal; result vectors must be equal
#   make bench      the full benchmark on both certified lattices (long)
#   make accuracy   larger-sample consolidation-error study against the per-entity reference
#   make plato      Phase 3 exploration runner (build); make plato-run runs it and writes its receipt
#   make clean      remove build/ (wasm/ modules are rebuilt by `make wasm`)
#
# Every intermediate file stays inside this directory (build/). Nothing is written to /tmp.

CC       ?= cc
CXX      ?= clang++
WASM_CC  ?= /opt/homebrew/opt/llvm/bin/clang
OPENSSL  ?= /opt/homebrew/opt/openssl@3/bin/openssl
PYTHON   ?= python3
NODE     ?= node

CFLAGS   := -O3 -std=c11 -Wall -Wextra -Werror -ffp-contract=off
C0FLAGS  := -O0 -std=c11 -Wall -Wextra -Werror -ffp-contract=off
WFLAGS   := --target=wasm32 -O3 -msimd128 -mbulk-memory -fno-builtin -nostdlib -ffp-contract=off -std=c11 -Wall -Wextra -Werror
WLINK    := -Wl,--no-entry -Wl,--export-dynamic -Wl,--export=__heap_base -Wl,-z,stack-size=1048576
MMFLAGS  := -std=c++17 -O3 -Wall -Wextra -Werror -ObjC++ -fobjc-arc

CORE     := native/liquidlight_core.c
EXPER    := native/liquidlight_experiment.c
HDRS     := native/liquidlight_core.h native/liquidlight_query.h native/liquidlight_tables.h native/liquidlight_experiment.h
BENCH    := tests/bench_glass_shatter.c
PARITY_ARGS ?= --lattice 390x844 --n 100,10000

.PHONY: all native wasm metal tables test vectors parity bench frames accuracy plato plato-run clean

all: native wasm metal

native: build/test_core_o3 build/test_core_o0 build/bench_glass_shatter_o3 build/bench_glass_shatter_o0

build:
	@mkdir -p build

tables:
	$(PYTHON) -I tools/gen_tables.py > native/liquidlight_tables.h

build/test_core_o3: tests/test_core.c $(CORE) $(HDRS) | build
	$(CC) $(CFLAGS) tests/test_core.c $(CORE) -o $@

# The -O0 binaries are compiled to named objects and then linked: a one-step -O0 build passes randomly named
# temporary objects to the linker, and the linker UUID (16 bytes, plus the signature slot) then differs between
# builds of identical sources. With named objects the -O0 binaries are byte-reproducible like the -O3 ones.
build/o0/core.o: $(CORE) $(HDRS) | build
	@mkdir -p build/o0
	$(CC) $(C0FLAGS) -c $(CORE) -o $@

build/o0/experiment.o: $(EXPER) $(HDRS) | build
	@mkdir -p build/o0
	$(CC) $(C0FLAGS) -c $(EXPER) -o $@

build/o0/test_core.o: tests/test_core.c $(HDRS) | build
	@mkdir -p build/o0
	$(CC) $(C0FLAGS) -c tests/test_core.c -o $@

build/o0/bench.o: $(BENCH) tests/bench_glass_shatter.h $(HDRS) | build
	@mkdir -p build/o0
	$(CC) $(C0FLAGS) -c $(BENCH) -o $@

build/test_core_o0: build/o0/test_core.o build/o0/core.o
	$(CC) build/o0/test_core.o build/o0/core.o -o $@

build/bench_glass_shatter_o3: $(BENCH) tests/bench_glass_shatter.h $(CORE) $(EXPER) $(HDRS) | build
	$(CC) $(CFLAGS) $(BENCH) $(CORE) $(EXPER) -o $@

build/bench_glass_shatter_o0: build/o0/bench.o build/o0/core.o build/o0/experiment.o
	$(CC) build/o0/bench.o build/o0/core.o build/o0/experiment.o -o $@

wasm: wasm/liquidlight_core.wasm wasm/liquidlight_bench.wasm

wasm/liquidlight_core.wasm: $(CORE) $(HDRS)
	@mkdir -p wasm
	$(WASM_CC) $(WFLAGS) $(WLINK) $(CORE) -o $@

wasm/liquidlight_bench.wasm: $(CORE) $(EXPER) $(HDRS)
	@mkdir -p wasm
	$(WASM_CC) $(WFLAGS) $(WLINK) $(CORE) $(EXPER) -o $@

metal: build/liquidlight_metal

build/liquidlight_query_msl.inc: native/liquidlight_query.h native/liquidlight_tables.h tools/make_msl_inc.py | build
	$(PYTHON) -I tools/make_msl_inc.py native/liquidlight_query.h native/liquidlight_tables.h > $@

build/liquidlight_metal: native/liquidlight_metal.mm build/liquidlight_query_msl.inc $(BENCH) $(CORE) $(EXPER) $(HDRS) | build
	$(CC) $(CFLAGS) -c $(CORE) -o build/metal_core.o
	$(CC) $(CFLAGS) -c $(EXPER) -o build/metal_experiment.o
	$(CC) $(CFLAGS) -DLL_BENCH_NO_MAIN -c $(BENCH) -o build/metal_bench.o
	$(CXX) $(MMFLAGS) -Inative -Ibuild -c native/liquidlight_metal.mm -o build/metal_host.o
	$(CXX) build/metal_host.o build/metal_core.o build/metal_experiment.o build/metal_bench.o -framework Metal -framework Foundation -o $@

vectors: build/test_core_o3
	$(PYTHON) -I tools/verify_vectors.py build/test_core_o3 $(OPENSSL) build/vectors

test: build/test_core_o3 build/test_core_o0 wasm vectors
	@./build/test_core_o3 > build/test_o3.txt; rc3=$$?; ./build/test_core_o0 > build/test_o0.txt; rc0=$$?; \
	 tail -1 build/test_o3.txt; test $$rc3 -eq 0 -a $$rc0 -eq 0 || (echo "verification suite failed"; exit 1)
	@cmp build/test_o3.txt build/test_o0.txt && echo "-O0 and -O3 transcripts are byte-identical"
	@$(NODE) tools/check_wasm.mjs wasm/liquidlight_core.wasm wasm/liquidlight_bench.wasm
	@if [ -f tests/verify_driver.mjs ]; then $(NODE) tests/verify_driver.mjs; fi

parity: build/bench_glass_shatter_o3 build/bench_glass_shatter_o0 wasm/liquidlight_bench.wasm build/liquidlight_metal
	@# The hosts exit nonzero when a timing criterion misses; parity is decided by compare_parity.py, which
	@# requires every exact criterion to hold in every document and every result vector to be equal.
	-./build/bench_glass_shatter_o3 $(PARITY_ARGS) --backend-name cpu-c11-O3 --quiet --out build/parity-o3.json
	-./build/bench_glass_shatter_o0 $(PARITY_ARGS) --backend-name cpu-c11-O0 --quiet --out build/parity-o0.json
	-$(NODE) tests/bench_glass_shatter_wasm.mjs $(PARITY_ARGS) --quiet --out build/parity-wasm.json
	-./build/liquidlight_metal $(PARITY_ARGS) --quiet --out build/parity-metal.json > build/parity-metal-cross.json
	$(PYTHON) -I tools/compare_parity.py build/parity-o3.json build/parity-o0.json build/parity-wasm.json build/parity-metal.json --out build/parity.json

bench: build/bench_glass_shatter_o3 wasm/liquidlight_bench.wasm build/liquidlight_metal
	./build/bench_glass_shatter_o3 --backend-name cpu-c11-O3 --out build/bench-o3.json
	$(NODE) tests/bench_glass_shatter_wasm.mjs --out build/bench-wasm.json
	./build/liquidlight_metal --out build/bench-metal.json > build/bench-metal-cross.json

# Two frames of the reference scene from the present buffer (intact, and after 16 shatter frames), as PNG.
frames: tools/dump_frame.c $(CORE) $(HDRS) | build
	$(CC) $(CFLAGS) tools/dump_frame.c $(CORE) -o build/dump_frame
	@mkdir -p receipts/frames
	./build/dump_frame 1170 2532 10000 16 build/frame-1170x2532-n10000
	$(PYTHON) -I tools/ppm_to_png.py build/frame-1170x2532-n10000-intact.ppm receipts/frames/glass-1170x2532-n10000-intact.png
	$(PYTHON) -I tools/ppm_to_png.py build/frame-1170x2532-n10000-shatter.ppm receipts/frames/glass-1170x2532-n10000-shatter.png

# Larger-sample study of the consolidation error against the per-entity reference (not part of the experiment).
accuracy: build/accuracy_study
	./build/accuracy_study --out receipts/LIQUIDLIGHT-ACCURACY.json

build/accuracy_study: tests/accuracy_study.c $(CORE) $(HDRS) | build
	$(CC) $(CFLAGS) tests/accuracy_study.c $(CORE) -lm -o $@

build/o0/plato.o: tests/plato_liquidlight_explore.c $(HDRS) | build
	@mkdir -p build/o0
	$(CC) $(C0FLAGS) -c tests/plato_liquidlight_explore.c -o $@

plato: tests/plato_liquidlight_explore.c $(CORE) $(HDRS) build/o0/plato.o build/o0/core.o | build
	$(CC) $(CFLAGS) tests/plato_liquidlight_explore.c $(CORE) -o build/plato_liquidlight_explore_o3
	$(CC) build/o0/plato.o build/o0/core.o -o build/plato_liquidlight_explore_o0

# Runs the exploration at both optimization levels, checks the worked capsule, and assembles the receipt.
plato-run: plato
	./build/plato_liquidlight_explore_o3 --out build/plato-o3.json > build/plato-o3.txt
	./build/plato_liquidlight_explore_o0 --out build/plato-o0.json > build/plato-o0.txt
	cmp build/plato-o3.txt build/plato-o0.txt && cmp build/plato-o3.json build/plato-o0.json
	$(NODE) tools/check_capsule.mjs plato/capsules/c95-liquidlight-slab-exchange
	$(PYTHON) -I tools/make_plato_receipt.py
	$(PYTHON) -I tools/fill_plato.py

clean:
	rm -rf build
