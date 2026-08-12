# Shatterlands — Test Suite

## Folder placement

Drop these three files straight into a `tests/` folder at your project root, next to (not inside) `src/`:

```
Shatterlands/
├── CMakeLists.txt                    <- top-level, replace with the one provided
├── src/
│   └── engine/...
├── assets/
│   └── data/...
└── tests/
    ├── CMakeLists.txt                <- provided
    ├── test_milestone1_foundations.cpp
    └── test_milestone2_game_logic.cpp
```

The top-level `CMakeLists.txt` I generated already contains `add_subdirectory(tests)` behind an `if(EXISTS ...)` check, so nothing breaks if `tests/` is temporarily absent — but once you drop these files in, it picks them up automatically on the next `cmake` configure.

## One-time prerequisites

- CMake 3.20+
- A C++17 compiler (MSVC, MinGW-w64, GCC, or Clang)
- Internet access **the first time you configure** — CMake's `FetchContent` downloads raylib, ImGui, rlImGui, Cereal, and Catch2 automatically. After the first successful configure, everything is cached locally and subsequent builds are fully offline.

## Build

From the project root:

```bash
cmake -B build -G "MinGW Makefiles"          # Windows/MinGW — swap generator if you use MSVC/Ninja/Makefiles
cmake --build build --target ShatterlandsTests
```

This builds **only** the test binary (`ShatterlandsCore` + `ShatterlandsTests`) — it does not require raylib/ImGui to compile successfully first, since the core engine library has zero rendering dependency. That decoupling is the actual point of the `ShatterlandsCore` split in the new CMakeLists.txt.

## Run

Two ways, pick whichever fits your workflow:

**Via CTest** (recommended — gives per-`TEST_CASE` pass/fail, integrates with CI later):
```bash
cd build
ctest --output-on-failure
```

**Directly** (gives Catch2's own richer output/filtering):
```bash
# Windows
build\tests\ShatterlandsTests.exe

# Linux/macOS
./build/tests/ShatterlandsTests
```

## Useful Catch2 command-line options (run directly, not via ctest)

```bash
ShatterlandsTests.exe --list-tests             # see every registered TEST_CASE without running them
ShatterlandsTests.exe -s                       # show successful assertions too, not just failures
ShatterlandsTests.exe [milestone1]              # run only Milestone 1 tests (tag filter)
ShatterlandsTests.exe [combat]                  # run only the CombatResolver tests
ShatterlandsTests.exe [milestone1][province]    # AND filter — both tags must match
ShatterlandsTests.exe "A dramatically*"         # run by test name (wildcard supported)
```

## The actual TDD workflow

1. Build the test target. It will **fail to compile** — expected, nothing's implemented yet.
2. Read the first compile error. It's telling you which header/class to create next.
3. Write the minimum code in `src/engine/...` to make that one error go away.
4. Rebuild. Repeat until it compiles.
5. Run it. Fix failing assertions one `TEST_CASE` at a time, top to bottom in the file.
6. Once `test_milestone1_foundations.cpp` fully passes, move to `test_milestone2_game_logic.cpp` — it assumes Milestone 1 is done.

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| `fatal error: engine/world/Province.hpp: No such file or directory` | Header doesn't exist yet — this is correct/expected in TDD, go write it |
| CMake configure fails trying to reach github.com | No network on first configure — FetchContent needs it once to download dependencies |
| A CSV-loading test fails with "file not found" even though your code is correct | You're running the exe from the wrong working directory — either `cd` into `build/tests/` first, or always run via `ctest` from `build/`, since that's what triggers the asset-copy step correctly |
| Tests build but `ctest` reports "No tests were found" | `catch_discover_tests` runs at build time by invoking the test binary — make sure the build actually succeeded before running `ctest`, not just configured |
| Linker errors about duplicate `main()` | Don't add `#include <catch2/catch_test_macros.hpp>` together with your own `main()` in a test file — `Catch2::Catch2WithMain` already provides `main()` for you |
