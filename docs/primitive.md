# liquidlight mark primitive

the liquidlight mark is the observer frustum of liquidlight seen along its optical axis.

## construction

the mark's own description gives its construction.

- liquidlight's observer frustum seen along its optical axis
- the w × h display aperture is a square rim cut into four congruent corner parts, one for each n3a wake state (0 sleep, 1 phase_track, 2 delta_observe, 3 discontinuity)
- the concentric square of exactly half the rim's width is the first dyadic level of the hilbert cell hierarchy
- its four corner rays are the cone edges toward the rim, and the solid square at the centre is one persistent device-pixel observer at the apex
- the figure is invariant under the reflections x → −x and y → −y, each an involution
- rim half-width 171.5, arms 144, stroke 34, round caps and joins, gaps 21, pixel 55, ink width 377

## frame

- viewbox `0 0 512 512`, one `<path id="mark">` with `fill-rule="evenodd"`, fill `#000000` in `assets/mark.svg` and `#ffffff` in `assets/mark-dark.svg`
- ink box `377 x 377`, centred on `(256, 256)`
- 7 closed subpaths in lowercase relative commands

## canon wrapper

- the path is written in lowercase relative commands with every coordinate kept to the digit, and renders before and after match pixel for pixel

## checks

- resvg renders the mark at 512, 64 and 32 px on `#ffffff` and `#000000`
- evenodd and nonzero renders match pixel for pixel
- the dark file differs from the light file in its fill value alone
