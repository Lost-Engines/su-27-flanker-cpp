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
