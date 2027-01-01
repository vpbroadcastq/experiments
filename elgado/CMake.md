# How the demo and tests choose an HIDAPI implementation

CMake builds one static library, `sdmk2`. Both executables use that same
archive. The demo links the real HIDAPI so it can talk to a Stream Deck.
The tests link `fakehidapi` so they can exercise the library without hardware.

Each arrow points from a target to something it uses.

```text
                    HIDAPI headers
                       ↑       ↑
                       │       │
                    sdmk2   fakehidapi
                    ↗   ↖       ↑
                   /     \      │
                demo      tests─┘
                  │
                  ↓
             Real HIDAPI
```

## Why PRIVATE alone doesn't work here

Consider a call to `hid_write()` in [sdmk2.cpp](sdmk2/sdmk2.cpp).
The compiler needs the declaration from the HIDAPI header to check the
arguments. The archiver then puts the compiled object file into
`libsdmk2.a` with the reference to `hid_write` still unresolved. When a
linker pulls that object into an executable, it needs a definition.

CMake normally keeps track of which libraries supply those definitions.
That saves the application author from having to list every dependency
in a chain like this one.

```text
application
    └── library_a
            └── library_b
                    └── library_c
                            └── zlib
```

That's why the seemingly natural declaration below would cause a problem
for our tests.

```cmake
target_link_libraries(sdmk2 PRIVATE hidapi::hidapi)
```

For a [static library](https://cmake.org/cmake/help/latest/manual/cmake-buildsystem.7.html#static-libraries),
`PRIVATE` keeps HIDAPI's compilation requirements out of the public interface,
but CMake still carries the link dependency through to consumers. Linking
`tests` against `sdmk2` would put the real HIDAPI on the test link line too.
A missing fake function could then resolve to the real implementation.

## How the CMake files divide the work

The [top-level CMakeLists.txt](CMakeLists.txt) calls
`find_package(hidapi REQUIRED)` before adding the library and demo
subdirectories. Both can therefore use the imported target `hidapi::hidapi`.
Finding the package doesn't link anything by itself.

The [library](sdmk2/CMakeLists.txt) and the
[fake](sdmk2/tests/fakehidapi/CMakeLists.txt) each use the same generator
expression in their own directory.

```cmake
target_link_libraries(sdmk2 PRIVATE $<COMPILE_ONLY:hidapi::hidapi>)
target_link_libraries(fakehidapi PUBLIC $<COMPILE_ONLY:hidapi::hidapi>)
```

[`COMPILE_ONLY`](https://cmake.org/cmake/help/latest/manual/cmake-generator-expressions.7.html#genex:COMPILE_ONLY)
applies the imported target's compile requirements, including its header
search paths, and contributes nothing to the link line. This lets the
compiler check the [fake definitions](sdmk2/tests/fakehidapi/fakehidapi.cpp)
against the same declarations that the library uses.

Each executable then chooses one implementation explicitly.

```cmake
# demo/CMakeLists.txt
target_link_libraries(demo PRIVATE sdmk2 hidapi::hidapi)

# sdmk2/tests/CMakeLists.txt
target_link_libraries(tests PRIVATE GTest::gtest sdmk2 fakehidapi)
```

A new executable that calls the device API should follow one of these
examples. If the linker reports an undefined `hid_*` symbol, check the
executable's dependencies and whether the selected implementation defines
that function. The fake exposes the compile requirements publicly because
its [mock header](sdmk2/tests/fakehidapi/fakehidapi.h) uses HIDAPI types.

## Using the mock

Create a `fakehidapi::mock` before opening a device and assign callbacks
for every HIDAPI call the test expects, including `hid_close`. Destroy the
device before the mock. Calls without an active mock or a configured
callback print the function name and abort the process.

The mock is single-threaded. Create one instance per test.
See the [set_background tests](sdmk2/tests/set_background.cpp) for an example.

## Building with and without tests

The root `include(CTest)` defines `BUILD_TESTING` and defaults it to `ON`.
The [library](sdmk2/CMakeLists.txt) checks that option before adding
[tests](sdmk2/tests/CMakeLists.txt), which is where CMake finds GoogleTest
and adds `fakehidapi`.

| Command | Build type | Test targets |
| --- | --- | --- |
| `./ebuild` or `./ebuild debug` | Debug | Enabled |
| `./ebuild notest` or `./ebuild debug notest` | Debug | Disabled |
| `./ebuild release` | Release | Enabled |
| `./ebuild release notest` | Release | Disabled |

[ebuild](ebuild) sets the option explicitly on every configure, so a
previous `notest` setting won't stick in the CMake cache. Disabling tests
skips GoogleTest and the fake. The HIDAPI development package is still
required for the headers and the demo.

The script builds the test executable when enabled. To run the tests,
use `ctest --test-dir build --output-on-failure` for debug or substitute
`build-ship` for release. The script also accepts `ship` as an alias for
`release`.
