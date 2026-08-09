# SHATTERLANDS — Class Reference Document

**Purpose:** this is the exact-spec companion to Milestone 1 — the same level of precision as the AoT project's Java milestone docs (every attribute typed and access-tagged, every method signed), so you can implement each class yourself without needing to ask what a method should look like.

**Conventions used throughout:**
- **Access**: `READ` = has a getter only. `READ+WRITE` = has getter and setter. `INTERNAL` = private, no accessor, only used inside the class itself.
- **Getter/setter naming**: `get<Name>()` / `set<Name>(...)`, matching your Java-habit naming — e.g. `int getBaseHealth()`, `void setCurrentHealth(int health)`. Boolean attributes use `is<Name>()`.
- All attributes are `private` unless stated. All methods listed are `public` unless marked `(internal helper)`.
- Setters must clamp/validate where noted — **do this even though C++ won't force you to**, it's the actual lesson carried over from your OOP course.

---

## 1. `engine/world/Terrain.hpp`

Not a class — an enum + a small data struct, no logic.

```cpp
enum class TerrainType { Plains, Forest, Hills, Coast, Mountains, Wetlands };

struct TerrainData {
    TerrainType type;
    int grainModifier;       // added to a province's base grain yield
    int ironModifier;
    int influenceModifier;
    int defenseBonus;        // added into CombatResolver's defenderPower
};
```

---

## 2. `engine/world/Province.hpp`

| Attribute | Type | Access | Notes |
|---|---|---|---|
| `id` | `int` | READ | Set once at construction, never changes |
| `terrain` | `TerrainType` | READ | Set once at construction |
| `baseGrainYield`, `baseIronYield`, `baseInfluenceYield` | `int` | READ | Set once at construction |
| `loyalty` | `int` | READ+WRITE | Clamp `[0,100]` in the setter |
| `buildingCode` | `int` (or `-1` for none) | READ+WRITE | `-1` = no building present |
| `ownerId` | `int` (or `-1` for wildlands) | READ+WRITE | |
| `neighborIds` | `std::vector<int>` | READ | Populated once by `MapGenerator`, treat as immutable after |
| `specialFeature` | `enum class SpecialFeature { None, Ruin, ResourceDeposit }` | READ | Set once at construction |

**Constructor**
```cpp
Province(int id, TerrainType terrain, int grain, int iron, int influence,
         SpecialFeature feature = SpecialFeature::None);
```

**Methods**
```cpp
bool isWildlands() const;                 // ownerId == -1
bool hasBuilding() const;                 // buildingCode != -1
int  effectiveGrainYield(const TerrainData& t) const;   // base + terrain modifier
int  effectiveIronYield(const TerrainData& t) const;
int  effectiveInfluenceYield(const TerrainData& t) const;
```

---

## 3. `engine/world/ProvinceGraph.hpp`

Owns all `Province` instances for one run. This is your equivalent of the `Lane` container role, scaled up to a graph.

| Attribute | Type | Access |
|---|---|---|
| `provinces` | `std::unordered_map<int, Province>` | INTERNAL |

**Methods**
```cpp
Province&       getProvince(int id);              // throws InvalidProvinceActionException if missing
const Province& getProvince(int id) const;
std::vector<int> getNeighbors(int id) const;
bool             areAdjacent(int a, int b) const;
std::vector<int> getProvincesOwnedBy(int warlordId) const;
bool             isFullyConnected() const;          // BFS/DFS reachability check, used by MapGenerator validation
void             addProvince(Province p);            // (internal helper — used only during generation)
```

---

## 4. `engine/world/MapGenerator.hpp`

Stateless generator — no meaningful attributes, just a pipeline of static/free functions (or a class with only construction parameters, your choice — a namespace of free functions is arguably cleaner here since there's no state to own between calls).

```cpp
struct MapGenParams {
    int provinceCount;      // 40-70
    uint64_t seed;
    float ruinRuinFeatureChance = 0.15f;
};

ProvinceGraph generateMap(const MapGenParams& params,
                           const std::unordered_map<TerrainType, TerrainData>& terrainTable);

std::vector<int> selectStartingProvinces(const ProvinceGraph& graph, int warlordCount);
// greedy farthest-point selection, see Milestone 2 Section 4 step 7
```

---

## 5. `engine/economy/Building.hpp` + `BuildingRegistry.hpp`

**`BuildingRegistryEntry`** (plain data struct, loaded from CSV)
```cpp
struct BuildingRegistryEntry {
    int code;                 // READ ONLY
    std::string name;         // READ ONLY
    int grainCost, ironCost;  // READ ONLY
    enum class EffectType { GrainBoost, IronBoost, InfluenceBoost, DefenseBoost, LoyaltyBoost } effectType;
    int effectMagnitude;      // READ ONLY
};
```

**`BuildingRegistry`**
```cpp
class BuildingRegistry {
    std::unordered_map<int, BuildingRegistryEntry> entries;   // INTERNAL
public:
    void loadFromCsv(const std::string& path);                 // throws InvalidCsvFormatException
    const BuildingRegistryEntry& get(int code) const;           // throws if not found
    bool canAfford(int code, int grain, int iron) const;
};
```

---

## 6. `engine/military/Unit.hpp` (abstract base — mirrors your `Titan`/`Weapon` pattern exactly)

| Attribute | Type | Access | Notes |
|---|---|---|---|
| `baseAttack` | `int` | READ | Set once at construction |
| `baseDefense` | `int` | READ | Set once at construction |
| `baseMobility` | `int` | READ | Set once at construction |
| `grainUpkeep` | `int` | READ | Set once at construction |
| `ironCost` | `int` | READ | Set once at construction (recruitment cost, not upkeep) |
| `currentStrength` | `int` | READ+WRITE | Clamp `>= 0` in setter; represents remaining troop count/health |

**Constructor**
```cpp
Unit(int atk, int def, int mob, int grainUpkeep, int ironCost, int startingStrength);
virtual ~Unit() = default;
```

**Methods**
```cpp
virtual int getUnitCode() const = 0;      // pure virtual — mirrors your TITAN_CODE pattern
virtual std::string getUnitName() const = 0;
int  getEffectiveAttack() const;           // baseAttack * currentStrength, used by CombatResolver
int  getEffectiveDefense() const;
bool isDestroyed() const;                   // currentStrength <= 0
```

**Subclasses** (each just fixes `getUnitCode()`/`getUnitName()` and calls `super()` — same pattern as `PureTitan`/`AbnormalTitan` etc.)
```cpp
class Levy       : public Unit { public: static constexpr int UNIT_CODE = 1; /* ctor calls super */ int getUnitCode() const override { return UNIT_CODE; } };
class Retinue    : public Unit { public: static constexpr int UNIT_CODE = 2; /* ... */ };
class SiegeEngine: public Unit { public: static constexpr int UNIT_CODE = 3; /* ... */ };
```

---

## 7. `engine/military/UnitRegistry.hpp`

Same registry+factory pattern as `TitanRegistry`/`WeaponRegistry` in the original project.

```cpp
struct UnitRegistryEntry {
    int code; std::string name;
    int atk, def, mob, grainUpkeep, ironCost, defaultStrength;
};

class UnitRegistry {
    std::unordered_map<int, UnitRegistryEntry> entries;   // INTERNAL
public:
    void loadFromCsv(const std::string& path);
    std::unique_ptr<Unit> spawnUnit(int code, int strength) const;  // factory method — switches
                                                                       // on code, constructs the
                                                                       // right subclass
};
```

---

## 8. `engine/military/Army.hpp`

| Attribute | Type | Access |
|---|---|---|
| `ownerId` | `int` | READ |
| `units` | `std::vector<std::unique_ptr<Unit>>` | INTERNAL (expose via methods below, not the raw vector) |
| `locationProvinceId` | `int` | READ+WRITE |

**Methods**
```cpp
void addUnit(std::unique_ptr<Unit> unit);
void removeDestroyedUnits();                 // strips any Unit where isDestroyed() == true
int  totalAttackPower() const;                // sum of getEffectiveAttack() across all units
int  totalDefensePower() const;
int  totalGrainUpkeep() const;
bool hasSiegeEngine() const;
bool isEmpty() const;                          // units.empty()
```

---

## 9. `engine/military/CombatResolver.hpp`

Stateless — implements the formula from Milestone 2 Section 2.

```cpp
struct CombatResult {
    bool attackerWon;
    bool wasStalemate;
    float resolvedOutcome;         // for UI display / debugging
    int   attackerCasualtyPercent; // 0-100, for the casualty tally
    int   defenderCasualtyPercent;
};

CombatResult resolveCombat(const Army& attacker, const Army& defender,
                            const Province& targetProvince,
                            const TerrainData& terrainData,
                            std::mt19937& rng);   // pass the RNG in — never construct a new one
                                                     // per call, for testability/determinism with seeds

float estimateWinProbability(const Army& attacker, const Army& defender,
                              const Province& targetProvince,
                              const TerrainData& terrainData);
// used by the pre-battle UI panel (Milestone 3 Section 4.5) — must use the SAME power-ratio
// math as resolveCombat(), just without the variance roll, so the UI estimate is honest
```

---

## 10. `engine/diplomacy/Relationship.hpp`

```cpp
struct MemoryEvent {
    enum class Type { PactBroken, PactHonored, AidedInWar, Betrayed, TributePaid, WarDeclared };
    Type type;
    int  turnOccurred;   // READ ONLY once recorded
    int  magnitude;       // READ ONLY once recorded — how much this should weigh in scoring
};

class Relationship {
    int score;                          // READ+WRITE, clamp [-100,100]
    std::vector<MemoryEvent> history;    // READ (append-only externally, via recordEvent)
public:
    Relationship();                       // starts at score = 0 (neutral)
    void recordEvent(MemoryEvent e);       // appends to history AND applies e.magnitude to score
                                             // (clamped) in one call — keeps them from ever
                                             // going out of sync
    int getScore() const;
    const std::vector<MemoryEvent>& getHistory() const;
    void decayTowardNeutral(int amount);     // called once per turn resolution (Milestone 2 §1.3.h)
};
```

---

## 11. `engine/diplomacy/DiplomaticAction.hpp`

```cpp
enum class DiplomaticActionType {
    ProposeAlliance, OfferTribute, DemandVassalage,
    ProposeNonAggressionPact, InciteRebellion, DeclareWar
};

struct DiplomaticActionRegistryEntry {   // loaded from diplomacy_actions.csv
    DiplomaticActionType type;    // READ ONLY
    int influenceCost;             // READ ONLY
    int relationshipDelta;         // READ ONLY
    int reputationDelta;           // READ ONLY
};
```

---

## 12. `engine/diplomacy/DiplomacyEngine.hpp`

The main logic class for this module — most of your actual "game rules" code lives here.

| Attribute | Type | Access |
|---|---|---|
| `actionRegistry` | `std::unordered_map<DiplomaticActionType, DiplomaticActionRegistryEntry>` | INTERNAL |

**Methods**
```cpp
void loadActionsFromCsv(const std::string& path);

// Throws InsufficientResourcesException if influenceCost > available influence.
// Throws InvalidProvinceActionException if the two warlords have no contact (never bordered/scouted).
void performAction(DiplomaticActionType action, Warlord& actor, Warlord& target,
                    ProvinceGraph& graph, int currentTurn);

bool canPerformAction(DiplomaticActionType action, const Warlord& actor, const Warlord& target) const;
// used by UI to gray-out illegal actions BEFORE the player clicks — same discipline as
// your original GUI milestone's "prevent then explain" exception handling philosophy
```

---

## 13. `engine/ai/WarlordPersonality.hpp`

```cpp
struct WarlordPersonality {   // loaded from warlord_personalities.csv, one instance per AI warlord
    int code;                  // READ ONLY
    std::string name;          // READ ONLY
    float aggression;           // READ ONLY, 0.0-1.0
    float loyaltyToPacts;        // READ ONLY, 0.0-1.0
    float opportunism;           // READ ONLY, 0.0-1.0
    float grudgePersistence;     // READ ONLY, 0.0-1.0
    float expansionGreed;        // READ ONLY, 0.0-1.0
};
```

---

## 14. `engine/ai/DecisionScorer.hpp`

```cpp
struct DecisionContext {
    float playerAggressionRatio;
    float playerBetrayalCount;
    float playerMilitaryStrengthRelative;   // player's power / this AI's power
    float playerEconomicStrengthRelative;
    float currentRelationshipScore;          // normalized to [-1,1] before scoring
    int   turnsUntilReckoning;
};

class DecisionScorer {
public:
    // Pure function — no internal state — makes this trivially unit-testable.
    float scoreAction(DiplomaticActionType action, const DecisionContext& ctx,
                       const WarlordPersonality& weights) const;

    // Builds a DecisionContext from live game state — the "adaptive" part (Milestone 2 §3.2)
    static DecisionContext buildContext(const AIWarlord& self, const Warlord& target,
                                          const RunState& runState);
};
```

---

## 15. `engine/ai/AIController.hpp`

```cpp
struct TurnOrders {
    std::optional<DiplomaticActionType> diplomaticAction;
    int diplomaticTargetWarlordId = -1;
    std::optional<int> buildingToConstruct;      // building code, target province chosen internally
    std::optional<std::pair<int,int>> armyMove;    // {armyId, destinationProvinceId}
};

class AIController {
    DecisionScorer scorer;   // INTERNAL
public:
    TurnOrders decideTurn(AIWarlord& self, const RunState& runState);
    // internally: for each candidate action/target pair, call scorer.scoreAction(),
    // pick highest-scoring legal action, apply epsilon-random exploration
    // (small chance to pick 2nd-best) to avoid fully deterministic AI
};
```

---

## 16. `engine/warlord/Warlord.hpp` (abstract base)

| Attribute | Type | Access |
|---|---|---|
| `id` | `int` | READ |
| `name` | `std::string` | READ |
| `grain`, `iron`, `influence` | `int` | READ+WRITE (clamp `>= 0`) |
| `ownedProvinceIds` | `std::vector<int>` (or query `ProvinceGraph` directly — pick one source of truth, don't duplicate) | READ |
| `relationships` | `std::unordered_map<int, Relationship>` keyed by rival warlord id | INTERNAL (expose via `getRelationship(int rivalId)`) |
| `capitalProvinceId` | `int` | READ |

**Constructor**
```cpp
Warlord(int id, std::string name, int startingGrain, int startingIron,
        int startingInfluence, int capitalProvinceId);
virtual ~Warlord() = default;
```

**Methods**
```cpp
virtual bool isPlayerControlled() const = 0;
Relationship& getRelationship(int rivalWarlordId);            // creates a neutral one on first contact
bool          ownsCapital(const ProvinceGraph& graph) const;
int           provinceCount(const ProvinceGraph& graph) const;
```

**Subclasses**
```cpp
class PlayerWarlord : public Warlord { public: bool isPlayerControlled() const override { return true; } };
class AIWarlord      : public Warlord {
    WarlordPersonality personality;    // READ, set once at construction
    AIController controller;           // INTERNAL
public:
    bool isPlayerControlled() const override { return false; }
    TurnOrders decideTurn(const RunState& runState);   // delegates to controller.decideTurn(*this, runState)
};
```

---

## 17. `engine/reckoning/ReckoningTemplate.hpp` + `ReckoningEngine.hpp`

```cpp
struct ReckoningTemplate {   // loaded from reckoning_templates.csv
    int code; std::string name;             // READ ONLY
    int warningTurn, arrivalTurn;              // READ ONLY
    enum class EffectType { Horde, Plague, Crusade, SuccessionCrisis } effectType;  // READ ONLY
    int severity;                               // READ ONLY, 1-5
    std::string flavorText;                     // READ ONLY
};

class ReckoningEngine {
    ReckoningTemplate active;    // READ, chosen once at run start
    bool warningFired = false;    // INTERNAL
    bool hasArrived = false;      // READ
public:
    void selectTemplate(const std::vector<ReckoningTemplate>& pool, std::mt19937& rng);
    void checkAndFire(int currentTurn, RunState& runState);   // fires warning/arrival events at the right turns
    const ReckoningTemplate& getActive() const;
};
```

---

## 18. `engine/run/RunState.hpp` — the `Battle`-class equivalent, owns everything

| Attribute | Type | Access |
|---|---|---|
| `turnNumber` | `int` | READ+WRITE, starts at 1 |
| `graph` | `ProvinceGraph` | READ (mutable internally via methods, not direct external mutation) |
| `warlords` | `std::vector<std::unique_ptr<Warlord>>` | READ |
| `armies` | `std::vector<Army>` | READ |
| `diplomacyEngine` | `DiplomacyEngine` | INTERNAL |
| `reckoningEngine` | `ReckoningEngine` | INTERNAL |
| `eventLog` | `std::vector<MemoryEvent>` (reused type, or a dedicated `RunEvent` struct — your call) | READ, feeds Chronicle |
| `outcome` | `RunOutcome` (enum, `InProgress` by default) | READ |

**Methods**
```cpp
Warlord*       getWarlord(int id);
Warlord*       getPlayerWarlord();
RunOutcome     evaluateOutcome() const;         // Milestone 2 Section 8
bool           isRunOver() const;                // outcome != InProgress
```

---

## 19. `engine/run/TurnResolver.hpp`

```cpp
class TurnResolver {
public:
    // Implements the full ordered sequence from Milestone 2 Section 1.
    // Takes the player's already-queued TurnOrders plus computes AI orders internally.
    void resolveTurn(RunState& state, const TurnOrders& playerOrders);
private:
    void resolveDiplomacy(RunState& state);            // (internal helper)
    void resolveConstruction(RunState& state);          // (internal helper)
    void resolveMovement(RunState& state);                // (internal helper)
    void resolveCombat(RunState& state);                   // (internal helper)
    void resolveEconomyTick(RunState& state);               // (internal helper)
    void resolveLoyaltyDrift(RunState& state);               // (internal helper)
    void checkReckoning(RunState& state);                     // (internal helper)
};
```

---

## 20. `engine/meta/LegacyProgress.hpp`, `WarlordArchetype.hpp`, `Chronicle.hpp`

```cpp
struct WarlordArchetype {   // loaded from warlord_archetypes.csv
    int code; std::string name;         // READ ONLY
    std::string startingBonusType;        // READ ONLY
    int startingBonusMagnitude;             // READ ONLY
    int unlockCost;                          // READ ONLY, in Legacy Points
    std::string flavorText;                  // READ ONLY
};

class LegacyProgress {   // this is the MetaSave's payload, persists across runs
    int totalLegacyPoints;                              // READ+WRITE
    std::vector<int> unlockedArchetypeCodes;              // READ
    std::vector<int> unlockedDoctrineCodes;                 // READ
    std::vector<int> unlockedBiomeCodes;                      // READ
    std::vector<int> unlockedTrialCodes;                        // READ
    std::vector<std::string> chronicleArchive;                    // READ, past run summaries
public:
    void awardLegacy(int amount);
    bool tryUnlock(int code, int cost, std::vector<int>& targetList);  // returns false if insufficient points
    void archiveChronicle(std::string summary);
};

class Chronicle {
public:
    // Filters eventLog down to the ~6-10 most significant events (by MemoryEvent::magnitude
    // and a few hardcoded "always include" event types like Reckoning arrival), then fills
    // string templates. Returns the final run-summary text.
    static std::string generate(const RunState& finishedState);
};
```

---

## 21. `engine/dataloader/CsvLoader.hpp`

```cpp
class CsvLoader {
public:
    // rowParser converts a vector<string> (the split CSV fields) into a T, or throws
    // InvalidCsvFormatException on a malformed row (wrong field count, non-numeric where
    // a number was expected, etc.)
    template<typename T>
    static std::unordered_map<int, T> load(const std::string& path,
        std::function<T(const std::vector<std::string>&)> rowParser,
        std::function<int(const T&)> keyExtractor);
private:
    static std::vector<std::string> splitLine(const std::string& line, char delimiter = ',');  // (internal helper)
};
```

---

## 22. `engine/exceptions/GameExceptions.hpp`

```cpp
class GameActionException : public std::runtime_error {
protected:
    explicit GameActionException(const std::string& message) : std::runtime_error(message) {}
    // No public constructor with no args exposed at this level — mirrors your abstract-exception
    // pattern; only subclasses are instantiable, same spirit as your Java GameActionException.
};

class InvalidProvinceActionException : public GameActionException {
public:
    static constexpr const char* MSG = "Action attempted on an invalid or unowned province";
    InvalidProvinceActionException() : GameActionException(MSG) {}
    explicit InvalidProvinceActionException(const std::string& message) : GameActionException(message) {}
};

class InsufficientResourcesException : public GameActionException {
    int resourcesAvailable;   // READ+WRITE
public:
    static constexpr const char* MSG = "Not enough resources, available = ";
    explicit InsufficientResourcesException(int available)
        : GameActionException(MSG + std::to_string(available)), resourcesAvailable(available) {}
    InsufficientResourcesException(const std::string& message, int available)
        : GameActionException(message), resourcesAvailable(available) {}
    int getResourcesAvailable() const;
    void setResourcesAvailable(int value);
};

class InvalidCsvFormatException : public GameActionException {
    std::string offendingLine;   // READ+WRITE
public:
    static constexpr const char* MSG = "Invalid input detected while reading csv file, input = \n";
    explicit InvalidCsvFormatException(std::string line)
        : GameActionException(std::string(MSG) + line), offendingLine(std::move(line)) {}
    InvalidCsvFormatException(const std::string& message, std::string line)
        : GameActionException(message), offendingLine(std::move(line)) {}
    const std::string& getOffendingLine() const;
    void setOffendingLine(std::string value);
};
```

---

## 23. `persistence/SaveGame.hpp` + `MetaSave.hpp` (brief — mostly Cereal serialization, see Library Reference doc)

```cpp
class SaveGame {
public:
    static void save(const RunState& state, const std::string& path);   // throws std::ios_base::failure on I/O error
    static RunState load(const std::string& path);
};

class MetaSave {
public:
    static void save(const LegacyProgress& progress, const std::string& path);
    static LegacyProgress load(const std::string& path);   // returns a fresh default LegacyProgress if file doesn't exist yet
};
```

---

## 24. `render/` and `ui/` classes — lighter spec (library-driven, less custom-logic-heavy)

These modules are mostly thin wrappers around raylib/ImGui calls reading from `RunState` — there isn't much bespoke "logic" to spec precisely the way the engine classes above have, since their job is drawing, not deciding. Treat each `*Screen` class as: one `render(const RunState&)` method plus whatever ImGui widget-state (selected province id, open panel flags) it needs to remember between frames as ordinary private members. Build these iteratively against the engine classes above rather than pre-speccing every field — this is the one part of the project where "figure it out as you build the UI" is the right approach, not a fully upfront spec.

---

## 25. Cross-Reference: Class → CSV → Registry Map

Quick lookup table so you always know which file feeds which class.

| CSV file | Loaded into | Consumed by |
|---|---|---|
| `units.csv` | `UnitRegistry` | `Army` (via `spawnUnit`), `CombatResolver` |
| `buildings.csv` | `BuildingRegistry` | `TurnResolver::resolveConstruction` |
| `terrains.csv` | `std::unordered_map<TerrainType, TerrainData>` | `Province`, `CombatResolver`, `MapGenerator` |
| `warlord_personalities.csv` | `std::vector<WarlordPersonality>` | `AIWarlord`, `DecisionScorer` |
| `warlord_archetypes.csv` | `std::unordered_map<int, WarlordArchetype>` | Run Setup UI, `LegacyProgress` |
| `reckoning_templates.csv` | `std::vector<ReckoningTemplate>` | `ReckoningEngine` |
| `diplomacy_actions.csv` | `std::unordered_map<DiplomaticActionType, DiplomaticActionRegistryEntry>` | `DiplomacyEngine` |
