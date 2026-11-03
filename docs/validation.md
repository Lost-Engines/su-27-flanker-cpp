# Validation

Tests use synthetic malformed files and an optional external installation. No
original game assets are test fixtures in this repository.

The first resource comparison against the independent Python decoders covered
Squadron Commander’s Edition 1.5:

- Four BSGLIB archives, 1,773 members, every stored CRC checked.
- 364 model files, 3,096 nodes, 136,111 vertices and 44,021 surfaces.
- 208 missions, 2,298 aircraft groups and 11,201 waypoints; three recording tails.
- Eight palette-bearing cockpit images, 1,058,251 opaque pixels.

These totals match the independent decoders. Four bonus missions have known
LF-to-CRLF corruption; the validation tool accepts only the exact reversible
conversion, repairs in memory and reports each affected file. Installation
files are never rewritten. Raw images needing an external palette are not
included in the eight palette-bearing image checks.

This validates resource decoding, not a complete flight session.

## Software model renderer

All 364 SCE models were rendered at one fixed orientation and animated state,
with and without projected shadows. All 728 indexed 640×480 frames matched the
independent reference, covering 57,585 drawing commands. Twelve frames also
matched retained captures from the original x86 software renderer. This includes
model hierarchy, clipping, materials, authored ordering, stipple and light sprites.

An isolated X11 session exercised window creation, display presentation, rotation,
shadow toggling, model switching and clean exit. The window uses the CPU renderer;
OpenGL only presents the completed image.

Additional viewing angles, LOD states and world scenes are separate checks.

## Terrain and outdoor scenes

The C++ decoder reads 1,354 map members across MAP.LBB and MAP0.LBB, including
38,484 geometry nodes, 166,341 placements and 1,763 mesh records. These totals
match the independent decoder; shared content across the two libraries is
counted in each occurrence. The renderer uses MAP.LBB.

Fifteen complete 640×480 indexed frames match original x86 captures exactly:
six terrain/scenery views, the same six with sky bands, and three with ground
speckles. These exercise recursive terrain coverage, mesh detail selection,
scenery projection, painter ordering, shadows, runway marks and sky bands.

The current C++ scene inspector uses the original base palette. Time-of-day
updates, clouds, moving actors, target-camera focus traversal and the original
render-arena capacity policy remain integration work. Its movement keys move the
camera; they are not a substitute flight model.

## Flight routines

The C++ input, atmosphere, coefficient interpolation, engine response and aircraft
movement routines, flight preparation and all seven force regimes pass 38,642
comparisons. Of these, 1,787 compare complete before/after states captured from
the original during neutral and controlled flight, runway startup and a takeoff.
The remaining cases use independent Python ports already checked against the
original x86 code. These include 2,400 complete player-state
comparisons each for body conversion, 128 Hz movement and legacy 16 Hz movement.
The fixtures combine recorded flight states with boundary and constructed cases.
AddressSanitizer and UndefinedBehaviorSanitizer also pass the complete suite.
These comparisons do not yet validate a complete interactive flight session.

`flanker_flight_check INSTALLATION FIXTURES` reads a local FFC1 conformance file.
Each record contains a 32-bit operation, input length, output length, input bytes
and expected output bytes, all little endian. Test material is generated in the
analysis workspace and is not shipped. It retains no executable code and never
runs the original executable. The internal compatibility record in
`flight/detail` exists for whole-state comparisons; presentation code will use
semantic player accessors.
