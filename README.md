# Su-27 Flanker C++

A C++26 reconstruction of Su-27 Flanker, based on Squadron Commander's Edition
1.5. This is an early implementation: the original terrain, scenery and model renderers are working in an interactive
scene inspector. Flight, combat and cockpit integration are still being built.

The program uses files from an existing installation. Original game assets,
executables, disc images and extracted resources are not included in this repo.

## Building

Use a C++26 compiler, CMake 3.30 or later and OpenGL development headers. GLFW
is found locally or fetched at a pinned revision:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Run `./build/flanker` and select an installation folder. On Linux the folder
picker uses Zenity or KDialog; alternatively:

```sh
./build/flanker --data-dir /path/to/flanker
```

The selection is remembered. The scene inspector starts at the player location
in the free-flight mission. Use WASD to move, Q/E to descend/climb, mouse dragging
or the arrow keys to look around, and Shift to move faster. `--mission FILE`
selects another mission; this currently places the camera and does not start its
simulation.

M switches between scenery and model inspection. In the model view, use the
mouse wheel to zoom, Page Up/Down to change model and S to toggle shadows.
Escape closes the window. The display uses nearest-neighbour
integer scaling and square pixels. `--help` lists capture and testing options.

To validate an installation's archives, models, missions and cockpit images:

```sh
./build/flanker_data_check /path/to/flanker
```

You can also configure `FLANKER_TEST_DATA` with an installation path to include
that check in CTest. It reads the installation without modifying it.

## Reconstruction approach

The reference work runs selected original x86 routines in isolated emulation and
compares their outputs with independent implementations. The C++ port retains
integer operation order, model hierarchy and drawing order. Tests distinguish
component comparisons from complete game integration; passing the former does
not establish the latter.

The primary target is the original indexed-colour software renderer at 640×480.
The alternate Windows rendering backends are separate compatibility work.

[Lost Engines](https://lostengines.com/) ·
[Source](https://github.com/Lost-Engines/su-27-flanker-cpp)


The fixed-point flight equations are now ported and checked against original
state captures. A headless mission runner now exercises connected takeoff and
airborne flight; the interactive scene inspector is not yet connected to it.
See [validation](docs/validation.md) for coverage and current limits.
