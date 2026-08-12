cmake_minimum_required(VERSION 3.20)
project(Shatterlands CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# =====================================================================
# Third-party dependencies (see 05_LIBRARY_REFERENCE.md)
# =====================================================================
FetchContent_Declare(raylib GIT_REPOSITORY https://github.com/raysan5/raylib.git GIT_TAG 5.5)
FetchContent_MakeAvailable(raylib)

FetchContent_Declare(imgui GIT_REPOSITORY https://github.com/ocornut/imgui.git GIT_TAG v1.91.5)
FetchContent_MakeAvailable(imgui)

FetchContent_Declare(rlimgui GIT_REPOSITORY https://github.com/raylib-extras/rlImGui.git GIT_TAG main)
FetchContent_MakeAvailable(rlimgui)

set(JUST_INSTALL_CEREAL ON CACHE BOOL "" FORCE)
FetchContent_Declare(cereal GIT_REPOSITORY https://github.com/USCiLab/cereal.git GIT_TAG v1.3.2)
FetchContent_MakeAvailable(cereal)

# =====================================================================
# ShatterlandsCore — the engine/ layer ONLY. No raylib/ImGui dependency,
# no main(). This is the split that makes testing possible at all: both
# the real game exe and the test exe link against this same library, so
# tests exercise the exact same compiled code the shipped game runs —
# never a duplicated/parallel implementation.
#
# Per the Milestone 1 architectural rule: engine/ must never #include
# anything from render/ or ui/. This target enforces that at the build
# level, since it never sees raylib or ImGui headers at all.
# =====================================================================
file(GLOB_RECURSE CORE_SOURCES "src/engine/*.cpp")
add_library(ShatterlandsCore STATIC ${CORE_SOURCES})
target_include_directories(ShatterlandsCore PUBLIC src)
target_link_libraries(ShatterlandsCore PUBLIC cereal)

# =====================================================================
# Shatterlands — the real, playable game executable
# =====================================================================
file(GLOB_RECURSE GAME_SOURCES
    "src/core/*.cpp"
    "src/render/*.cpp"
    "src/ui/*.cpp"
    "src/persistence/*.cpp"
)
add_executable(Shatterlands src/main.cpp ${GAME_SOURCES})
target_link_libraries(Shatterlands PRIVATE ShatterlandsCore raylib rlImGui)

# Assets must sit next to the .exe for relative paths ("assets/data/units.csv")
# to resolve at runtime — this is the actual fix for the old Java packaging pain.
add_custom_command(TARGET Shatterlands POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:Shatterlands>/assets
)

# =====================================================================
# Tests — opt-in, isolated subdirectory. Disabling this option (or not
# having the tests/ folder at all) never breaks the main game build.
# =====================================================================
option(SHATTERLANDS_BUILD_TESTS "Build the Catch2 test suite" ON)
if(SHATTERLANDS_BUILD_TESTS AND EXISTS "${CMAKE_SOURCE_DIR}/tests/CMakeLists.txt")
    enable_testing()
    add_subdirectory(tests)
endif()
