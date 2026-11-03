# Su-27 Flanker C++

A C++26 reconstruction of Su-27 Flanker, based on Squadron Commander's Edition
1.5. This is an early implementation: original-data readers are working; the
flight simulator is still being built.

The program uses files from an existing installation. Original game assets,
executables, disc images and extracted resources are not included in this repo.

## Building

Use a C++26 compiler and CMake 3.30 or later:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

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

