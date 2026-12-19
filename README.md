# Chess

Cross-platform chess game (human vs built-in AI engine), written in C++20
with CMake and raylib. This is milestone M0: project skeleton only.

## Prerequisites

- CMake 3.24 or newer
- A C++20 compiler (Clang, GCC, or MSVC)
- Git (dependencies are fetched with FetchContent)
- Ninja (optional, but recommended on macOS and Linux)

On Linux, raylib also needs the X11 and OpenGL development packages:

```sh
sudo apt-get update
sudo apt-get install -y libx11-dev libxrandr-dev libxinerama-dev \
  libxcursor-dev libxi-dev libgl1-mesa-dev libglu1-mesa-dev
```

## Build and test

### macOS

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
./build/src/app/chess
```

### Linux

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
./build/src/app/chess
```

### Windows (PowerShell)

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

With the default Visual Studio generator, the executable is at
`build\src\app\Release\chess.exe`. With Ninja, use
`cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release` and the
executable is at `build\src\app\chess.exe`.

## Options

- `CHESS_BUILD_APP=ON` — build the `chess` GUI application.
- `CHESS_BUILD_TESTS=ON` — build the `chess_tests` test suite.
- `CHESS_SANITIZE=OFF` — enable AddressSanitizer and
  UndefinedBehaviorSanitizer (non-MSVC only), e.g.
  `-DCHESS_SANITIZE=ON`.
