# SHATTERLANDS — Milestone 1: File & Project Structure

**Goal:** by the end of this milestone you should have a compiling, empty-but-structured project — every module exists as headers/stubs, CMake builds a runnable (blank window) executable, and your core data structures are defined even though no gameplay logic runs yet. This mirrors what Milestone 1 of your university project achieved (package hierarchy + data structures + CSV loading) but in C++.

---

## 1. Toolchain

| Tool | Purpose |
|---|---|
| C++17 | Language |
| CMake (3.20+) | Build system — this is what solves your old "can't build Java to exe" problem; CMake + a static/MinGW build produces a real portable .exe |
| raylib | Windowing, rendering, input |
| Dear ImGui (+ rlImGui backend) | Debug UI first, real game UI panels later |
| Cereal | Save/load serialization (run state + meta-progression save) |
| A CSV parsing approach: either a tiny hand-rolled parser (recommended — matches your DataLoader class from the AoT project, low dependency count) or a single-header lib like `rapidcsv` |

**Deliverable check for this milestone:** `cmake --build .` produces `Shatterlands.exe` that opens a raylib window and closes cleanly. Nothing else needs to work yet.

---

## 2. Directory / Module Hierarchy

This directly mirrors the `game.engine.*` package structure from your AoT project — same separation of concerns, translated to C++ namespaces and folders.

```
Shatterlands/
├── CMakeLists.txt
├── assets/
│   ├── data/                  # CSV files — the equivalent of your titans.csv/weapons.csv
│   │   ├── units.csv
│   │   ├── buildings.csv
│   │   ├── terrains.csv
│   │   ├── warlord_personalities.csv
│   │   ├── warlord_archetypes.csv
│   │   ├── reckoning_templates.csv
│   │   └── diplomacy_actions.csv
│   ├── fonts/
│   ├── sfx/
│   └── art/                   # populated in Milestone 3
├── src/
│   ├── main.cpp                        # entry point, window/game-loop bootstrap only
│   ├── core/                           # namespace sl::core
│   │   ├── Application.hpp/.cpp        # top-level state machine (MainMenu/RunSetup/InRun/Chronicle)
│   │   ├── GameState.hpp/.cpp          # enum + transition rules
│   │   └── Config.hpp                  # window size, constants
│   ├── engine/                         # namespace sl::engine — the "sim" layer, no rendering code allowed here
│   │   ├── world/
│   │   │   ├── Province.hpp/.cpp
│   │   │   ├── ProvinceGraph.hpp/.cpp   # generation + adjacency, equivalent role to your Lane class
│   │   │   ├── MapGenerator.hpp/.cpp
│   │   │   └── Terrain.hpp              # enum + terrain data struct
│   │   ├── economy/
│   │   │   ├── Resource.hpp             # enum Grain/Iron/Influence
│   │   │   ├── Building.hpp/.cpp
│   │   │   └── BuildingRegistry.hpp/.cpp # equivalent to your WeaponRegistry pattern
│   │   ├── military/
│   │   │   ├── Unit.hpp/.cpp
│   │   │   ├── UnitRegistry.hpp/.cpp
│   │   │   ├── Army.hpp/.cpp
│   │   │   └── CombatResolver.hpp/.cpp
│   │   ├── diplomacy/
│   │   │   ├── Relationship.hpp/.cpp
│   │   │   ├── DiplomaticAction.hpp/.cpp
│   │   │   ├── MemoryLog.hpp/.cpp        # the "grudges" event log per warlord
│   │   │   └── DiplomacyEngine.hpp/.cpp
│   │   ├── ai/
│   │   │   ├── WarlordPersonality.hpp/.cpp
│   │   │   ├── DecisionScorer.hpp/.cpp   # the weighted-scoring adaptive model (Section 9.4 of GDD)
│   │   │   └── AIController.hpp/.cpp
│   │   ├── warlord/
│   │   │   ├── Warlord.hpp/.cpp          # base class: player and AI both derive from this
│   │   │   ├── PlayerWarlord.hpp/.cpp
│   │   │   └── AIWarlord.hpp/.cpp
│   │   ├── reckoning/
│   │   │   ├── ReckoningTemplate.hpp
│   │   │   └── ReckoningEngine.hpp/.cpp
│   │   ├── run/
│   │   │   ├── RunState.hpp/.cpp         # the "Battle" class equivalent — owns everything for one run
│   │   │   └── TurnResolver.hpp/.cpp     # the "performTurn()" equivalent
│   │   ├── meta/
│   │   │   ├── LegacyProgress.hpp/.cpp
│   │   │   ├── WarlordArchetype.hpp
│   │   │   └── Chronicle.hpp/.cpp        # run summary text generation
│   │   ├── dataloader/
│   │   │   └── CsvLoader.hpp/.cpp        # equivalent to your DataLoader class
│   │   └── exceptions/
│   │       └── GameExceptions.hpp        # InvalidProvinceAction, InsufficientResources, InvalidCsvFormat
│   ├── render/                           # namespace sl::render — all raylib drawing lives here, never touches engine internals directly except via read-only views
│   │   ├── MapRenderer.hpp/.cpp
│   │   ├── UnitIconRenderer.hpp/.cpp
│   │   ├── PortraitGenerator.hpp/.cpp    # procedural warlord portraits
│   │   └── Theme.hpp                     # palette, spacing constants
│   ├── ui/                               # namespace sl::ui — ImGui panels, MVC "View+Controller" equivalent
│   │   ├── screens/
│   │   │   ├── MainMenuScreen.hpp/.cpp
│   │   │   ├── RunSetupScreen.hpp/.cpp
│   │   │   ├── InRunScreen.hpp/.cpp      # the main game screen: map + side panels
│   │   │   ├── DiplomacyPanel.hpp/.cpp
│   │   │   ├── BattleResolutionPanel.hpp/.cpp
│   │   │   └── ChronicleScreen.hpp/.cpp
│   │   └── widgets/
│   │       ├── ProvinceTooltip.hpp/.cpp
│   │       └── ResourceBar.hpp/.cpp
│   └── persistence/
│       ├── SaveGame.hpp/.cpp             # mid-run save/resume
│       └── MetaSave.hpp/.cpp             # Legacy/unlocks, persists across runs
└── tests/
    ├── test_combat_resolver.cpp
    ├── test_diplomacy_engine.cpp
    ├── test_map_generator.cpp
    └── test_csv_loader.cpp
```

**Key architectural rule carried over from your AoT project's MVC requirement:** `engine/` must never `#include` anything from `render/` or `ui/`. The simulation must be fully testable and runnable with zero rendering code (this is what lets `tests/` run headless, and is exactly the separation your Milestone 3 Java GUI doc asked for).

---

## 3. Core Data Structures (define now, implement logic in Milestone 2)

### 3.1 `Province`
```cpp
class Province {
    int id;                    // READ ONLY after creation
    Terrain terrain;            // READ ONLY
    int baseGrainYield, baseIronYield, baseInfluenceYield;  // READ ONLY
    int loyalty;                 // READ+WRITE, clamped [0,100]
    Building* building = nullptr; // READ+WRITE, may be null
    Warlord* owner = nullptr;    // READ+WRITE, null = wildlands
    std::vector<int> neighborIds; // READ ONLY, graph adjacency
public:
    Province(int id, Terrain terrain, int grain, int iron, int influence);
    // getters/setters per the READ/WRITE table above
    bool isWildlands() const;
};
```

### 3.2 `Unit` (abstract base, mirrors your `Titan`/`Weapon` abstract class pattern)
```cpp
class Unit {
protected:
    int baseAttack, baseDefense, baseMobility;   // READ ONLY, set at construction
    int grainUpkeep, ironCost;                    // READ ONLY
    int currentStrength;                            // READ+WRITE — represents troop count/health
public:
    Unit(int atk, int def, int mob, int grainUpkeep, int ironCost, int strength);
    virtual ~Unit() = default;
    virtual UnitType getType() const = 0;   // pure virtual, like your TITAN_CODE pattern
    // getters/setters
};
class Levy : public Unit { /* ... */ };
class Retinue : public Unit { /* ... */ };
class SiegeEngine : public Unit { /* ... */ };
```

### 3.3 `Warlord` (abstract base — `PlayerWarlord` and `AIWarlord` both derive)
```cpp
class Warlord {
protected:
    std::string name;
    int grain = 0, iron = 0, influence = 0;    // READ+WRITE
    std::vector<int> ownedProvinceIds;          // READ ONLY externally, mutated via ProvinceGraph
    std::unordered_map<int, Relationship> relationships;  // keyed by rival warlord id
public:
    virtual ~Warlord() = default;
    virtual bool isPlayerControlled() const = 0;
    // getters/setters per convention
};
```

### 3.4 `Relationship` & `MemoryLog` (the diplomacy "grudges" system)
```cpp
struct MemoryEvent {
    enum class Type { PactBroken, PactHonored, AidedInWar, Betrayed, TributePaid };
    Type type;
    int turnOccurred;
    int magnitude;   // how much this should weigh
};

class Relationship {
    int score;                        // READ+WRITE, roughly [-100,100]
    std::vector<MemoryEvent> history;  // READ ONLY append-only, READ via getHistory()
public:
    void recordEvent(MemoryEvent e);
    int getScore() const;
};
```

### 3.5 Registries (direct equivalent of your `TitanRegistry`/`WeaponRegistry` pattern)
```cpp
struct UnitRegistryEntry { int code; std::string name; int atk, def, mob, grainUpkeep, ironCost; };
class UnitRegistry {
    std::unordered_map<int, UnitRegistryEntry> entries;
public:
    void loadFromCsv(const std::string& path);
    std::unique_ptr<Unit> spawnUnit(int code, int strength) const;  // factory method
};
// BuildingRegistry, WarlordPersonalityRegistry, ReckoningTemplateRegistry follow the identical pattern
```

### 3.6 Exceptions (mirrors your `GameActionException` hierarchy exactly)
```cpp
class GameActionException : public std::runtime_error { /* abstract-in-spirit base */ };
class InvalidProvinceActionException : public GameActionException {
    static constexpr const char* MSG = "Action attempted on an invalid or unowned province";
};
class InsufficientResourcesException : public GameActionException {
    int resourcesAvailable;
    static constexpr const char* MSG = "Not enough resources, available = ";
};
class InvalidCsvFormatException : public GameActionException {
    std::string offendingLine;
};
```

---

## 4. CSV Schemas (define the contracts now, populate real balance numbers in Milestone 2 playtesting)

**units.csv** — `code,name,attack,defense,mobility,grainUpkeep,ironCost`
**buildings.csv** — `code,name,grainCost,ironCost,effectType,effectMagnitude`
**terrains.csv** — `code,name,grainMod,ironMod,influenceMod,defenseBonus`
**warlord_personalities.csv** — `code,name,aggression,loyaltyToPacts,opportunism,grudgePersistence,expansionGreed`
**warlord_archetypes.csv** — `code,name,startingBonusType,startingBonusMagnitude,unlockCost,flavorText`
**reckoning_templates.csv** — `code,name,warningTurn,arrivalTurn,severity,flavorText`
**diplomacy_actions.csv** — `code,name,influenceCost,relationshipDelta,reputationDelta`

Loading logic (Milestone 2) reuses your existing DataLoader mental model: `CsvLoader::load<T>(path, parserFn)` returns a `std::unordered_map<int, T>` keyed by code, thrown `InvalidCsvFormatException` on malformed rows.

---

## 5. Milestone 1 Deliverable Checklist

- [ ] CMake project builds a blank raylib window to a real `.exe`
- [ ] Full folder/namespace structure above exists (stub files fine, can be empty class bodies)
- [ ] `Province`, `Unit` (+3 subclasses), `Warlord` (+2 subclasses), `Relationship`, all Registries, all Exceptions compile
- [ ] CSV schemas finalized (above) and one dummy row per file loads successfully through `CsvLoader`
- [ ] `tests/test_csv_loader.cpp` passes (basic unit test framework — Catch2 or a hand-rolled `assert`-based runner is fine for a solo project)
- [ ] Git repo initialized, `.gitignore` excludes build artifacts

Nothing needs to be *playable* yet — this milestone is purely architectural, same spirit as your original Milestone 1.
