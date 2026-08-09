# SHATTERLANDS — External Library Reference

**Purpose:** the actual API surface you'll touch repeatedly, so you can code this yourself without needing to look up (or ask AI for) basic library usage every time. This is not exhaustive documentation for each library — it's the 20% of each API that covers 80% of what this specific project needs.

---

## 1. raylib — windowing, rendering, input

**Install:** via CMake `FetchContent` (recommended — no manual DLL management):
```cmake
include(FetchContent)
FetchContent_Declare(raylib GIT_REPOSITORY https://github.com/raysan5/raylib.git GIT_TAG 5.5)
FetchContent_MakeAvailable(raylib)
target_link_libraries(Shatterlands PRIVATE raylib)
```

### 1.1 Window & main loop
```cpp
InitWindow(1600, 900, "Shatterlands");
SetTargetFPS(60);
while (!WindowShouldClose()) {
    BeginDrawing();
        ClearBackground(RAYWHITE);
        // ... your rendering calls ...
    EndDrawing();
}
CloseWindow();
```

### 1.2 Shapes (this is ~90% of your map/UI rendering — no textures needed for MVP art)
```cpp
DrawRectangle(x, y, width, height, Color);
DrawRectangleRounded(Rectangle{x,y,w,h}, roundness, segments, Color);   // for UI panels
DrawCircle(x, y, radius, Color);
DrawPoly(Vector2 center, sides, radius, rotation, Color);                // approximates province blobs
DrawPolyLines(Vector2 center, sides, radius, rotation, Color);            // outline version
DrawLineEx(Vector2 start, Vector2 end, thickness, Color);
DrawTriangle(Vector2 v1, Vector2 v2, Vector2 v3, Color);
```
For actual irregular province "blob" shapes (not a regular polygon), use `DrawTriangleFan(Vector2* points, int pointCount, Color)` with a manually generated point list (your province border points from `MapGenerator`).

### 1.3 Text
```cpp
DrawText("Turn 12", x, y, fontSize, Color);
Font myFont = LoadFont("assets/fonts/YourFont.ttf");   // load once at startup, not per-frame
DrawTextEx(myFont, "Shatterlands", Vector2{x,y}, fontSize, spacing, Color);
int width = MeasureText("some string", fontSize);        // for centering/layout math
```

### 1.4 Textures (only needed for the ~25-35 icon assets, not for map geometry)
```cpp
Texture2D icon = LoadTexture("assets/art/unit_levy.png");   // load once at startup
DrawTexture(icon, x, y, WHITE);
DrawTextureEx(icon, Vector2{x,y}, rotation, scale, WHITE);
UnloadTexture(icon);   // on shutdown — don't forget this or you leak GPU memory
```

### 1.5 Input
```cpp
if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { Vector2 pos = GetMousePosition(); /* hit-test against province polygons */ }
if (IsKeyPressed(KEY_SPACE)) { /* e.g. end turn */ }
Vector2 wheel = GetMouseWheelMoveV();   // for map zoom
```

### 1.6 Camera (for panning/zooming the map — you want `Camera2D`, not the 3D camera)
```cpp
Camera2D camera = { 0 };
camera.zoom = 1.0f;
BeginMode2D(camera);
    // draw world-space stuff (the map) here
EndMode2D();
// draw screen-space UI (panels, text) OUTSIDE BeginMode2D/EndMode2D
```

### 1.7 Colors & math (Raymath — included with raylib)
```cpp
Color myColor = { 200, 50, 50, 255 };         // RGBA, 0-255
Color faded = Fade(myColor, 0.5f);              // alpha blend helper, useful for hover states
Vector2 a = {1,2}, b = {3,4};
Vector2 sum = Vector2Add(a, b);                  // #include "raymath.h"
float dist = Vector2Distance(a, b);               // used by MapGenerator's Poisson-disc sampling
float lerped = Lerp(0.0f, 1.0f, 0.3f);             // used for all your "juice" animations (Milestone 3 §5)
```

### 1.8 Timing (for tweens/animations, not game-turn timing — turns are not real-time)
```cpp
float dt = GetFrameTime();     // seconds since last frame, use for animation lerps
double t = GetTime();          // seconds since InitWindow — useful for one-off timed effects
```

---

## 2. Dear ImGui + rlImGui — debug UI first, real UI panels later

**Install:** `FetchContent` for both `imgui` and `rlImGui` (the raylib backend glue), or vendor them directly (both are small, header+source, commonly just dropped into `third_party/`).

### 2.1 Setup (once, after `InitWindow`)
```cpp
rlImGuiSetup(true);   // true = dark theme
```

### 2.2 Per-frame usage (goes between `BeginDrawing()` and `EndDrawing()`)
```cpp
rlImGuiBegin();
    ImGui::Begin("Diplomacy");
        ImGui::Text("Relationship: %d", relationship.getScore());
        if (ImGui::Button("Propose Alliance")) { /* trigger DiplomacyEngine::performAction */ }
        ImGui::SliderInt("Map Size", &mapSize, 40, 70);
        static int selected = 0;
        const char* options[] = { "Easy", "Normal", "Hard" };
        ImGui::Combo("Trial", &selected, options, 3);
    ImGui::End();
rlImGuiEnd();
```

### 2.3 Common widgets you'll actually use in this project
```cpp
ImGui::Text(...);            ImGui::TextColored(ImVec4{...}, ...);
ImGui::Button(...);           ImGui::SmallButton(...);
ImGui::SliderInt/Float(...);   ImGui::Combo(...);   ImGui::Checkbox(...);
ImGui::ProgressBar(fraction, ImVec2(width, height));   // good fit for the relationship "gauge" (Milestone 3 §4.4)
ImGui::BeginChild/EndChild(...);   // for scrollable sub-panels (e.g. the Chronicle archive list)
ImGui::SameLine();             ImGui::Separator();     ImGui::Spacing();
```

**Recommendation:** use ImGui for *all* UI panels in this project, not just debug tools — a strategy game's UI is fundamentally "panels with text, buttons, and numbers," which is exactly what ImGui is good at, and it saves you from hand-rolling a custom UI/widget system from raylib primitives. Reserve raw raylib drawing for the map itself (Section 1.2) and any custom "juice" animation (Section 1.7-1.8).

---

## 3. Cereal — save/load serialization

**Install:** header-only, `FetchContent` or vendor directly, no compiled library needed.

### 3.1 Making a class serializable
Add a `serialize()` template method (can be `private` if you `friend cereal::access`):
```cpp
#include <cereal/cereal.hpp>
#include <cereal/types/vector.hpp>
#include <cereal/types/unordered_map.hpp>
#include <cereal/types/string.hpp>
#include <cereal/types/memory.hpp>   // needed for unique_ptr members (Army::units, Warlord list)

class Province {
    // ... existing members ...
    friend class cereal::access;
    template<class Archive>
    void serialize(Archive& ar) {
        ar(CEREAL_NVP(id), CEREAL_NVP(terrain), CEREAL_NVP(loyalty),
           CEREAL_NVP(buildingCode), CEREAL_NVP(ownerId), CEREAL_NVP(neighborIds));
    }
};
```

### 3.2 Saving/loading
```cpp
#include <cereal/archives/binary.hpp>   // fast, compact — use this for actual save files
#include <cereal/archives/json.hpp>     // human-readable — use this while debugging saves

// Save
{
    std::ofstream os(path, std::ios::binary);
    cereal::BinaryOutputArchive archive(os);
    archive(runState);
}
// Load
{
    std::ifstream is(path, std::ios::binary);
    cereal::BinaryInputArchive archive(is);
    archive(runState);
}
```

### 3.3 Polymorphic types (you'll need this for `Unit` subclasses and `Warlord` subclasses)
```cpp
#include <cereal/types/polymorphic.hpp>
CEREAL_REGISTER_TYPE(Levy);
CEREAL_REGISTER_TYPE(Retinue);
CEREAL_REGISTER_TYPE(SiegeEngine);
CEREAL_REGISTER_POLYMORPHIC_RELATION(Unit, Levy);
CEREAL_REGISTER_POLYMORPHIC_RELATION(Unit, Retinue);
CEREAL_REGISTER_POLYMORPHIC_RELATION(Unit, SiegeEngine);
// put this registration block in one .cpp file (e.g. main.cpp or a dedicated
// SerializationRegistry.cpp), not in headers, to avoid duplicate registration
```

---

## 4. CSV Parsing

**Recommendation: hand-roll it.** Your CSV schemas (Milestone 1 Section 4) are simple, fixed-column, comma-separated, no quoted-field edge cases needed. A dependency here buys you little. This also matches "code without AI as much as possible" well — it's genuinely simple code to own yourself.

```cpp
#include <fstream>
#include <sstream>
#include <vector>
#include <string>

std::vector<std::string> CsvLoader::splitLine(const std::string& line, char delimiter) {
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string field;
    while (std::getline(ss, field, delimiter)) fields.push_back(field);
    return fields;
}

template<typename T>
std::unordered_map<int, T> CsvLoader::load(const std::string& path,
        std::function<T(const std::vector<std::string>&)> rowParser,
        std::function<int(const T&)> keyExtractor) {
    std::ifstream file(path);
    if (!file.is_open()) throw InvalidCsvFormatException("<file not found>");
    std::unordered_map<int, T> result;
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        auto fields = splitLine(line);
        try {
            T item = rowParser(fields);
            result[keyExtractor(item)] = item;
        } catch (const std::exception&) {
            throw InvalidCsvFormatException(line);
        }
    }
    return result;
}
```
(If you later want quoted fields/embedded commas for flavor text columns, `rapidcsv` — single header — is the lowest-friction upgrade path. Not needed for MVP.)

---

## 5. Standard Library — the pieces you'll lean on constantly

| Header | Used for |
|---|---|
| `<vector>` | Almost everything list-like: neighbors, units in an army, event logs |
| `<unordered_map>` | All registries (keyed by int code), relationships (keyed by warlord id) |
| `<memory>` (`std::unique_ptr`, `std::make_unique`) | `Unit` and `Warlord` polymorphic ownership — **never use raw `new`/`delete` in this codebase**, `unique_ptr` everywhere an object is owned by exactly one container |
| `<optional>` | `TurnOrders` fields that may or may not be set this turn |
| `<random>` (`std::mt19937`, `std::uniform_real_distribution`) | `CombatResolver`'s variance roll, AI epsilon-exploration, map generation — **seed one RNG per run from the run seed, pass it by reference everywhere**, never construct ad-hoc RNGs, or your "seeded map reproduces the same run" guarantee (GDD Section 15) breaks |
| `<algorithm>` (`std::sort`, `std::max_element`, `std::accumulate`) | Sorting candidate actions by score in `AIController`, summing army power |
| `<stdexcept>` | Base for your exception hierarchy |

---

## 6. CMake — the build system that actually solves your old Java-to-exe problem

**Minimal top-level `CMakeLists.txt` shape:**
```cmake
cmake_minimum_required(VERSION 3.20)
project(Shatterlands CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(raylib GIT_REPOSITORY https://github.com/raysan5/raylib.git GIT_TAG 5.5)
FetchContent_MakeAvailable(raylib)
# ... same pattern for imgui/rlImGui/cereal ...

file(GLOB_RECURSE SOURCES "src/*.cpp")
add_executable(Shatterlands ${SOURCES})
target_include_directories(Shatterlands PRIVATE src)
target_link_libraries(Shatterlands PRIVATE raylib)

# copy assets next to the exe on build, so relative paths ("assets/data/units.csv") work
add_custom_command(TARGET Shatterlands POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:Shatterlands>/assets)
```

**Building (Windows, MinGW example):**
```
cmake -B build -G "MinGW Makefiles"
cmake --build build --config Release
```
The output `.exe` in `build/` (plus the copied `assets/` folder next to it) is your whole distributable — zip that folder for itch.io.

---

## 7. (Optional, recommended once Milestone 2 is underway) Catch2 — testing

```cmake
FetchContent_Declare(Catch2 GIT_REPOSITORY https://github.com/catchorg/Catch2.git GIT_TAG v3.7.1)
FetchContent_MakeAvailable(Catch2)
target_link_libraries(ShatterlandsTests PRIVATE Catch2::Catch2WithMain)
```
```cpp
#include <catch2/catch_test_macros.hpp>
TEST_CASE("Clear attacker advantage results in attacker win") {
    // arrange an Army with high power vs a weak defender, call resolveCombat, REQUIRE(result.attackerWon)
    REQUIRE(true);
}
```
This is what backs the Milestone 2 checklist items (combat formula edge cases, CSV loader validation, map connectivity across 100+ seeds) — worth setting up early rather than testing purely by playing the game manually.

---

## 8. Library Summary Table

| Library | Role | Install method |
|---|---|---|
| raylib | Window, rendering, input, camera, math | CMake FetchContent |
| Dear ImGui + rlImGui | All UI panels | CMake FetchContent (both) |
| Cereal | Save/load serialization (run saves + meta-progression) | CMake FetchContent (header-only) |
| (hand-rolled) CSV parser | Loading all `assets/data/*.csv` registries | No dependency — own code |
| C++ Standard Library | Containers, smart pointers, RNG, algorithms | Built-in |
| Catch2 | Unit tests | CMake FetchContent |

That's the entire external dependency list for the whole game — five items, four of which are one `FetchContent_Declare` block each.
