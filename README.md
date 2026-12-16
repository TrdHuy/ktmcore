# ktmcore

A shared C++20 core for the Kiếm Thế client and bot. This scaffold builds an
empty static library with no engine or third-party dependencies.

## Architecture

- `ktmcli` will use the core through a GDExtension adapter maintained in the client.
- `ktmbot` will link the core directly.

Public headers belong in `include/ktmcore/` and implementations in `src/`.
Both trees reserve the same six module directories.

| Module | Planned responsibility |
| --- | --- |
| `network` | Transport and connection handling |
| `protocol` | Message definitions and dispatch |
| `serialization` | Binary encoding and decoding |
| `session` | Session lifecycle |
| `state` | Shared game state |
| `gameplay` | Game rules and actions |

Engine bindings, rendering, input, and bot decisions belong in the consuming projects.

## Build on Linux

Use CMake 3.16 or later and a C++20 compiler. From the repository root, run

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

The build produces `build/libktmcore.a`. A parent CMake project can link the
library by adding its source directory and using the namespaced target.

```cmake
add_subdirectory(path/to/ktmcore)
target_link_libraries(my_app PRIVATE ktmcore::ktmcore)
```
