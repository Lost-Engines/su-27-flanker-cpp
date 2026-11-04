# Su-27 Flanker C++

A C++26 reconstruction of Su-27 Flanker, based on Squadron Commander's Edition
1.5. The original terrain and models are working, and an early flight mode now
connects the recovered flight equations to the cockpit instruments. Mission
systems and combat are still being integrated.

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


## Flight preview

```sh
./build/flanker --data-dir /path/to/flanker --flight --mission T_FREEF.MIS
```

Arrow keys control pitch and roll; Z/X control rudder. Keypad plus/minus adjust
throttle. G operates the gear, F the flaps, B the airbrake and W holds the wheel
brakes. A engages automatic flight, H altitude hold, and K requests a Cobra
when its flight conditions permit it. S or Pause pauses the simulation.

Backspace cycles route, return and landing guidance; the backtick key skips to
the next waypoint or airfield. The 1 key returns to neutral navigation mode.
Guidance feeds the HUD, compass/ILS and head-down route display. A engages the
autopilot using the current guidance; throttle remains under manual control.

F1 selects the cockpit, F2 an outside view, F3 a tower or flyby view, and F6 a
damped chase view. Keypad 4/6 and 8/2 rotate external views; multiply/divide zoom.
Repeated F3 places a new flyby camera. Views can also be adjusted while paused.

Keypad 1–9 moves the cockpit view. Keypad 5 centres it; keypad 0 or decimal looks
down at the lower instruments. Escape exits this preview. Pitch retains its
position when released, following the original keyboard controls.

The HUD, needles, attitude indicator, compass and actuator lamps use the live
flight state. The head-down display shows the mission route and selected airfield.
Sky, terrain and cockpit lighting follow mission time. Clouds use the mission
weather; sun glare, blackouts and redouts use the original palette effects. Combat and
sensors, mirrors, mission completion and full collision scheduling remain
integration work. This is not yet a complete playable mission. See [validation](docs/validation.md) for the
original-code comparisons and their limits.
