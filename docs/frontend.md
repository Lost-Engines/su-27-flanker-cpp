# Mission-planning interface

Startup opens the Open Mission dialog over Squadron Commander's Edition 1.5's
map workspace. Cancelling leaves an empty workspace for mission authoring;
`--mission` and `--replay` continue to launch the supplied file directly.
The original menu tree, command IDs, keyboard accelerators, dialog positions,
control labels and bitmap artwork drive portable controls. This replaces the
previous mission-browser cards and field-list editor. The DOS and Windows
frontends share much of this design; SCE 1.5 remains the reconstruction target.

## Connected screens

| Screen | Working interactions |
| --- | --- |
| Workspace | Open/new/save, undo/restore, pan/zoom, coordinate grid, object placement, route construction, dragging, classification and flight launch |
| Open/Save | Mission classification filters, briefing preview, folders, user missions, situations, recordings and saved debriefings |
| Aircraft | Type, side, flight size, sortie, skills, relative start time, random factor; simultaneous waypoint, payload and summary windows |
| Waypoints | Action, altitude, speed, insertion/deletion, previous/next, initial-route-point lock |
| Payload | Original aircraft/sortie presets, fuel percentage, weapon list and mass totals |
| Route summary | Original distance/time and minimum-fuel estimate, including take-off, landing and attack allowances |
| Ground units | Separate ship, SAM, radar and static-object catalogues, side, heading, skill and random factor |
| Targets | Attack/defend designation and original region/target zoom levels |
| Briefing | Title, instructions, side and start time; text selection, typing and clipboard editing |
| Options | Failures, weather, skill limits, survivability and classification permissions |
| Preferences | Ground detail, mirrors, sound, renderer, editor units and map colours |
| Joystick | Connected-device selection, live indicators, centre calibration, thrust direction, rudder/throttle enablement and modern axis/button assignments |
| Preview | Original six object categories, names, technical descriptions, model rendering and bitmap controls |
| Debriefing | Original layout, event filters, totals and saved reports |
| Network | Original TCP/IP dialog connected to the existing IPv4 implementation |
| Flight interruption | Original Save/Recover/Quit/Cancel layout from FSIM.LBB; Quit returns to the editor |

## Comparison and checks

Reference captures were made from an isolated SCE 1.5 Wine installation. They
cover the map workspace, Open, briefing, aircraft placement and route creation,
and the flight interrupt/return sequence. A separate isolated X11 session runs
the C++ application through Open, briefing, joystick setup, preferences, preview,
flight launch, interruption, return and exit. Neither session sends input to the
normal desktop or writes into the reference installation.

`editor_ui` checks the 34 editor dialogs, the flight interrupt dialog, 114
bitmaps and 30 accelerators. It exercises text replacement, accept/cancel,
disabled controls and keyboard navigation through nested menus. File-list checks
cover the visible scrollbar thumb, dragging, arrow and page scrolling, wheel and
keyboard movement, and lists that fit without scrolling.
`editor_workflow` authors and saves a mission using the recovered controls,
including route placement, wing size, player selection, payloads, weather
validation, preference cancellation, classification and password rejection.
It checks cancelled placement and unsaved-close protection as well as launch.
The existing native route, weather-default and classification comparisons remain
separate from these interface checks.

The original Win32 accelerator records are eight bytes, including a padding
word. The earlier analysis reader incorrectly used six; both the converter and
analysis index now use the correct stride.

## Remaining differences

The application still presents a 640×480 framebuffer with square-pixel integer
scaling. SCE's Windows editor instead resizes to the desktop, supports docking
and uses Windows scrollbars and window decorations. The portable controls use
a proportional bitmap font derived from Liberation Sans in place of the
operating system's MS Sans Serif. Text editing does not reproduce every Windows
edit-control behaviour.

The folder selector replaces DOS/Windows drive letters with the installed
mission collection and application user-data folders. Bundled missions are
read-only. The flight interrupt Save button currently creates a uniquely named
saved situation; it does not open the original Windows filename prompt.
The extra joystick axis/button window accommodates current controllers.
Physical joystick calibration remains untested on hardware.

Windows printing, WinHelp, AVI video playback, video editing and IPX are disabled.
The recent-file menu is not yet populated. Desktop docking, object-status bulk
editing and every original map decoration are not reproduced. Further comparisons are needed for complete pixel and interaction parity
with the original Windows application.
