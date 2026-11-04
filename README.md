# Su-27 Flanker C++

A C++26 reconstruction of Su-27 Flanker, based on Squadron Commander's Edition
1.5. Missions now run with aircraft, ground units, weapons, sensors, damage,
live cockpit instruments, sound and IPv4 multiplayer. Both the flat software
renderer and the smooth OpenGL renderer are available. This is an experimental
reconstruction; the comparison coverage and known limits are recorded below.

The program reads an existing installation. Original game assets, executables,
disc images and extracted resources are not included in this repository.

## Getting started

Download a package for your system from the
[latest release](https://github.com/Lost-Engines/su-27-flanker-cpp/releases/latest),
extract it and run `flanker` (`flanker.exe` on Windows). Choose your clean
Squadron Commander's Edition 1.5 installation when prompted, then select a mission.
The game files must be supplied separately.

## Building from source

Use a C++26 compiler, CMake 3.30 or later and OpenGL development headers. GLFW
and miniaudio use pinned versions when fetched by CMake.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/flanker
```

Select a Squadron Commander's Edition 1.5 installation folder. On Linux the
folder picker uses Zenity or KDialog, and the choice is remembered. A path can
also be supplied directly:

```sh
./build/flanker --data-dir /path/to/flanker --mission T_FREEF.MIS
```

The mission browser shows the installed missions, their classifications and
briefings, including the bonus missions when installed. Use the arrows or mouse
to select one, then Enter or Fly to begin.
Left/Right changes category; Page Up/Down scrolls long briefings.
`--mission FILE` launches directly. The display uses nearest-neighbour integer
scaling and square pixels.
`--scale N` chooses the window scale; `--no-sound` disables audio output.
Press M in mission selection to enable the rear-view mirrors, or launch with
`--mirrors`.

Press O in mission selection or the pause menu to choose controls, sound,
mirrors, ground detail and rendering mode. Keyboard is the default. For a joystick, select the
device, assign its axes and centre the stick before pressing C to calibrate.
Rudder and throttle can remain on the keyboard. Enter saves; Escape cancels.
If the selected device is disconnected, flight falls back to the keyboard.
Rendering changes apply to the next flight. Flat software rendering is the
default; choose Smooth for interpolated model, terrain and sky colours.
`--renderer flat` or `--renderer smooth` overrides the saved choice for a launch.
Settings live in `~/.config/flanker-cpp/settings` (or under `XDG_CONFIG_HOME`),
and `%APPDATA%/Lost Engines/flanker-cpp/settings` on Windows.

## Creating and editing missions

Press N in mission selection for a new mission, or E to edit the selected one.
F1–F4 select aircraft, ground units and failures, mission details, and weather.
Tab or the arrows select a field; Enter edits text and numbers. Left/Right
changes choices. The map supports wheel zoom and right-drag panning;
Ctrl+click moves a selected waypoint or ground object, and Shift+click adds a
waypoint. Ctrl+Z undoes a change.

Choose the player aircraft with the leader's **Me** setting. Flights have their
original aircraft types, payload presets, skills, routes and launch times.
Mission classifications retain the original editing permissions; protected
missions need their password to be declassified.

Ctrl+S saves a new file in the `missions` subdirectory alongside recordings.
Ctrl+F saves and flies it. Find saved work under **My missions** in the browser.
The installation's missions are never overwritten. Escape offers to save or
discard unsaved changes. The editor uses a portable layout rather than recreating
the old Windows dialogs.

## Flight controls

| Keys | Action |
| --- | --- |
| Arrow keys | Pitch and roll |
| Z / X | Rudder |
| Keypad + / − | Adjust throttle |
| Page Up / Down | Step through throttle settings |
| G / F / B / W | Gear / flaps / airbrake / wheel brakes |
| P | Brake parachute |
| A / H | Autopilot / altitude hold |
| K | Cobra, when flight conditions permit |
| 1–6 | Navigation and combat modes |
| Backspace | Cycle mode or selected weapon |
| Tab / Space | Select or lock target / fire |
| I / O | Radar / electro-optical system |
| Q | Countermeasures |
| Ctrl+W | Jettison; rearm when stationary on the ground |
| Ctrl+E | Eject |
| T | Aerobatic smoke |
| S or Pause | Pause / resume |
| Ctrl+A | Increase time acceleration |
| Ctrl+S | Cycle all sound, effects only and silence |
| Ctrl+C | Recalibrate the selected joystick centres |
| Ctrl+Q | Mission exit controls |

Keyboard pitch retains its position after release, following the original.
Ctrl+comma/slash trim roll, Ctrl+semicolon/period trim pitch, and Ctrl+Z/X trim
rudder. Ctrl+T clears trim.

F1 selects the cockpit; F2 aircraft, F3 tower/flyby, F4 ground units, F5 weapons,
F6 aircraft chase, F7 weapon chase, F8 ships and F9 the nearest aircraft.
Repeating a view key cycles
subjects; Shift filters the side. Mission permissions can disable external views.
F10 opens the tactical map; click a symbol for its details. Keypad 8/2/4/6 pans,
multiply/divide zooms, and 5 restores the overview. Ctrl or Alt speeds up map
movement. The map respects the mission's contact-visibility rules.
While the map is open, Ctrl+F10 toggles fast-forward. F11 shows the launch clock
and advances quickly until your aircraft appears; F1 returns to the cockpit.

Keypad 4/6 and 8/2 rotate external views; multiply/divide zoom. Keypad 1–9 moves
the cockpit view and 5 centres it. Hold keypad 0 to look down at the panel.
In the cockpit, multiply looks toward an aircraft, runway or ground aim point;
divide releases tracking. The helmet sight follows the selected head direction.
Views remain available while paused. Escape
opens temporary mission controls while the player is active; Ctrl+Q also works
after ejection or loss of the aircraft. From that menu, M returns to mission
selection, R restarts and Enter resumes. D opens the mission debrief: Tab switches
between unit statistics and weapon events, with side, initiator and result filters.

F saves a flight recording from the pause menu. Find it under Recordings in the
mission browser and press P (or click Watch Recording) to watch it. You can change
views during playback. `--replay FILE` opens a recording directly. Recordings are
saved under `~/.local/share/flanker-cpp/recordings` on Linux, or beneath
`XDG_DATA_HOME` when set. On Windows they use `%APPDATA%/Lost Engines/flanker-cpp`.
They replay the flight from its starting mission; they are not resumable saves.
Network recordings also load; the original format has weather and timing
limitations described in [validation](docs/validation.md#connected-multiplayer-missions).
Use the same ground-detail setting
when replaying: the original recording format does not store this preference.

S saves the current situation from the pause menu. Load it from **Saved situations**
in the mission browser. These use the original tactical-save format: aircraft,
stores, routes, ground units and lasting damage survive; in-flight projectiles
and transient effects do not. Files go in the `saves` subdirectory alongside
recordings. C recovers the aircraft after a crash or ejection when the mission
permits it. Recovery is not represented in the original recording format, so
recording export is unavailable afterwards; saving the situation still works.

## Multiplayer

Select a mission and press J to host or join. Enter the host's IPv4 address or
hostname when joining. UDP port 10325 is the default. Each player needs an
installation and a local mission supplying their **Me** flight; use the editor
to choose distinct flights or starting positions. The host supplies the shared
world, weather and other units. Mission files are not transferred automatically.

For two copies on the same computer, set the client's local port to 0 so it can
use a free port. Flight continues while multiplayer mission controls are open;
pause and time acceleration are disabled. Returning to mission selection leaves
the session. Clients are notified when the host leaves.

The same setup is available on the command line:

```sh
./build/flanker --mission host.mis --host
./build/flanker --mission client.mis --join 192.168.1.20
```

`--port N` selects the host port when joining. `--local-port N` changes the local
port; on the host this is the port clients should use. `--bind-address ADDRESS`
limits listening to one local IPv4 interface. No matchmaking service is used.
Compatibility with an original Windows peer has not yet been tested. IPX is not
implemented.

## Resource inspectors

`--inspect` opens the scenery inspector without simulation. WASD moves, Q/E
changes altitude, mouse dragging or arrow keys looks around, and Shift moves
faster. M switches between scenery and model inspection.

`--model NAME` opens a model directly. Drag to rotate, use the wheel to zoom,
Page Up/Down to change model and S to toggle shadows. Escape closes the inspector.
`--help` lists capture and testing options.

## Verification

The reconstruction retains the original integer arithmetic and indexed-colour
software renderer at 640×480. Selected original x86 routines run in isolated
emulation for comparison with the C++ implementation. Component tests and
retained mission comparisons are documented in [validation](docs/validation.md),
including what each check leaves untested.

To validate an installation's resources without changing them:

```sh
./build/flanker_data_check /path/to/flanker
```

Configure `FLANKER_TEST_DATA` with an installation path to include that check
in CTest. See [builds and releases](docs/build-release.md) for packaging and CI. The OpenGL scene uses the recovered screen-space submissions on a
modern colour target; historical driver pixels are not claimed to be identical.
The original editor layout, IPX transport and separate legacy graphics wrapper
are not reproduced. Physical joystick and original Windows-peer interoperability
still need testing.

[Lost Engines](https://lostengines.com/) ·
[Source](https://github.com/Lost-Engines/su-27-flanker-cpp)

GLFW and miniaudio retain their respective
upstream licences.
