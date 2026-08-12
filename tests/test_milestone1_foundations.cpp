// ============================================================================
// SHATTERLANDS — Milestone 1 TDD Suite: Foundations
// (attributes, class structure, registries, exceptions, CSV loading)
//
// HOW TO USE THIS FILE (this is TDD, not a post-hoc test suite):
//   1. None of this compiles yet — that's expected. Write the class/header
//      it's asking for (per 04_CLASS_REFERENCE.md), the minimum needed to
//      make ONE SECTION compile and pass, then move to the next.
//   2. Work top-to-bottom. Later sections depend on earlier classes existing.
//   3. Every REQUIRE below encodes a specific decision from the design docs —
//      where a test forces a behavior that wasn't 100% pinned down in the
//      docs (e.g. exact exception type on a registry miss), it's called out
//      in a comment. Treat those as YOUR calls to finalize, not typos.
//
// Build target: link against Catch2::Catch2WithMain (see 05_LIBRARY_REFERENCE.md §7)
// ============================================================================

#include <catch2/catch_test_macros.hpp>
#include <fstream>
#include <cstdio>
#include <memory>

#include "engine/world/Terrain.hpp"
#include "engine/world/Province.hpp"
#include "engine/military/Unit.hpp"
#include "engine/military/UnitRegistry.hpp"
#include "engine/economy/Building.hpp"
#include "engine/warlord/Warlord.hpp"
#include "engine/warlord/PlayerWarlord.hpp"
#include "engine/warlord/AIWarlord.hpp"
#include "engine/diplomacy/Relationship.hpp"
#include "engine/exceptions/GameExceptions.hpp"
#include "engine/dataloader/CsvLoader.hpp"

// Small RAII helper so CSV-loading tests don't leave junk files behind and
// don't repeat the same six lines of file-writing boilerplate everywhere.
struct TempCsvFile {
    std::string path;
    explicit TempCsvFile(const std::string& contents)
        : path(std::string(std::tmpnam(nullptr)) + ".csv") {
        std::ofstream f(path);
        f << contents;
    }
    ~TempCsvFile() { std::remove(path.c_str()); }
};

// ============================================================================
// 1. Terrain (Milestone 1 §1 / Class Reference §1)
// ============================================================================
TEST_CASE("TerrainData holds its modifiers without transformation", "[milestone1][terrain]") {
    TerrainData hills{ TerrainType::Hills, /*grainMod*/0, /*ironMod*/3, /*influenceMod*/0, /*defenseBonus*/10 };
    REQUIRE(hills.type == TerrainType::Hills);
    REQUIRE(hills.grainModifier == 0);
    REQUIRE(hills.ironModifier == 3);
    REQUIRE(hills.influenceModifier == 0);
    REQUIRE(hills.defenseBonus == 10);
}

// ============================================================================
// 2. Province (Class Reference §2)
// ============================================================================
TEST_CASE("Province construction sets read-only fields exactly once", "[milestone1][province]") {
    Province p(/*id*/7, TerrainType::Coast, /*grain*/3, /*iron*/0, /*influence*/2);

    REQUIRE(p.getId() == 7);
    REQUIRE(p.getTerrain() == TerrainType::Coast);
    REQUIRE(p.getBaseGrainYield() == 3);
    REQUIRE(p.getBaseIronYield() == 0);
    REQUIRE(p.getBaseInfluenceYield() == 2);
}

TEST_CASE("A freshly constructed Province is wildlands with no building", "[milestone1][province]") {
    Province p(1, TerrainType::Plains, 3, 0, 0);
    REQUIRE(p.isWildlands());           // ownerId defaults to -1
    REQUIRE_FALSE(p.hasBuilding());     // buildingCode defaults to -1
}

TEST_CASE("Province.setOwnerId flips isWildlands()", "[milestone1][province]") {
    Province p(1, TerrainType::Plains, 3, 0, 0);
    p.setOwnerId(42);
    REQUIRE(p.getOwnerId() == 42);
    REQUIRE_FALSE(p.isWildlands());
}

TEST_CASE("Province.setBuildingCode flips hasBuilding()", "[milestone1][province]") {
    Province p(1, TerrainType::Plains, 3, 0, 0);
    p.setBuildingCode(4); // e.g. Watchtower
    REQUIRE(p.hasBuilding());
    REQUIRE(p.getBuildingCode() == 4);
    p.setBuildingCode(-1);
    REQUIRE_FALSE(p.hasBuilding());
}

TEST_CASE("Province.setLoyalty clamps to [0,100]", "[milestone1][province]") {
    Province p(1, TerrainType::Plains, 3, 0, 0);

    p.setLoyalty(150);
    REQUIRE(p.getLoyalty() == 100);

    p.setLoyalty(-30);
    REQUIRE(p.getLoyalty() == 0);

    p.setLoyalty(55);
    REQUIRE(p.getLoyalty() == 55);
}

TEST_CASE("Province effective yields add the terrain modifier to the base yield", "[milestone1][province]") {
    // Mountains: grainMod -1, ironMod +4, influenceMod 0 (terrains.csv row 4)
    TerrainData mountains{ TerrainType::Mountains, -1, 4, 0, 20 };
    Province p(1, TerrainType::Mountains, /*grain*/2, /*iron*/1, /*influence*/0);

    REQUIRE(p.effectiveGrainYield(mountains) == 1);   // 2 + (-1)
    REQUIRE(p.effectiveIronYield(mountains) == 5);    // 1 + 4
    REQUIRE(p.effectiveInfluenceYield(mountains) == 0); // 0 + 0
}

// ============================================================================
// 3. Unit + subclasses (Class Reference §6)
// ============================================================================
TEST_CASE("Levy/Retinue/SiegeEngine report the correct UNIT_CODE", "[milestone1][unit]") {
    // Values per assets/data/units.csv: Levies=1, Retinue=2, Siege Engine=3
    Levy levy(3, 2, 2, 2, 0, 50);
    Retinue retinue(6, 6, 3, 3, 10, 50);
    SiegeEngine siege(8, 1, 1, 4, 25, 50);

    REQUIRE(levy.getUnitCode() == Levy::UNIT_CODE);
    REQUIRE(levy.getUnitCode() == 1);
    REQUIRE(retinue.getUnitCode() == 2);
    REQUIRE(siege.getUnitCode() == 3);
}

TEST_CASE("Unit.getEffectiveAttack/Defense scale with currentStrength", "[milestone1][unit]") {
    // baseAttack=6, baseDefense=6, strength=50 => effective 300/300
    Retinue retinue(6, 6, 3, 3, 10, 50);
    REQUIRE(retinue.getEffectiveAttack() == 300);
    REQUIRE(retinue.getEffectiveDefense() == 300);

    retinue.setCurrentStrength(10);
    REQUIRE(retinue.getEffectiveAttack() == 60);
}

TEST_CASE("Unit.setCurrentStrength clamps at zero, never negative", "[milestone1][unit]") {
    Levy levy(3, 2, 2, 2, 0, 20);
    levy.setCurrentStrength(-5);
    REQUIRE(levy.getCurrentStrength() == 0);
}

TEST_CASE("A Unit at zero strength reports isDestroyed()", "[milestone1][unit]") {
    Levy levy(3, 2, 2, 2, 0, 1);
    REQUIRE_FALSE(levy.isDestroyed());
    levy.setCurrentStrength(0);
    REQUIRE(levy.isDestroyed());
}

// ============================================================================
// 4. Warlord + subclasses (Class Reference §16)
// ============================================================================
TEST_CASE("PlayerWarlord and AIWarlord correctly report isPlayerControlled", "[milestone1][warlord]") {
    PlayerWarlord player(1, "You", 250, 250, 0, /*capitalProvinceId*/5);
    AIWarlord ai(2, "The Conqueror", 250, 250, 0, /*capitalProvinceId*/11,
                 WarlordPersonality{1, "The Conqueror", 0.85f, 0.20f, 0.80f, 0.60f, 0.90f});

    REQUIRE(player.isPlayerControlled());
    REQUIRE_FALSE(ai.isPlayerControlled());
}

TEST_CASE("Warlord resource setters clamp at zero", "[milestone1][warlord]") {
    PlayerWarlord player(1, "You", 10, 10, 10, 5);
    player.setGrain(-100);
    REQUIRE(player.getGrain() == 0);
}

TEST_CASE("Warlord constructor stores capitalProvinceId and starting resources exactly", "[milestone1][warlord]") {
    PlayerWarlord player(1, "You", 250, 125, 0, 5);
    REQUIRE(player.getId() == 1);
    REQUIRE(player.getName() == "You");
    REQUIRE(player.getGrain() == 250);
    REQUIRE(player.getIron() == 125);
    REQUIRE(player.getInfluence() == 0);
    REQUIRE(player.getCapitalProvinceId() == 5);
}

TEST_CASE("getRelationship lazily creates a neutral relationship on first contact", "[milestone1][warlord][relationship]") {
    PlayerWarlord player(1, "You", 250, 250, 0, 5);

    Relationship& rel = player.getRelationship(/*rivalWarlordId*/99);
    REQUIRE(rel.getScore() == 0);

    // Second call must return the SAME relationship instance (by reference), not a fresh one —
    // mutate it, then re-fetch and confirm the mutation persisted.
    rel.recordEvent(MemoryEvent{ MemoryEvent::Type::TributePaid, /*turn*/3, /*magnitude*/10 });
    Relationship& relAgain = player.getRelationship(99);
    REQUIRE(relAgain.getScore() == 10);
}

// ============================================================================
// 5. Relationship (Class Reference §10)
// ============================================================================
TEST_CASE("A default Relationship starts neutral with empty history", "[milestone1][relationship]") {
    Relationship rel;
    REQUIRE(rel.getScore() == 0);
    REQUIRE(rel.getHistory().empty());
}

TEST_CASE("recordEvent appends to history AND applies magnitude to score in one call", "[milestone1][relationship]") {
    Relationship rel;
    rel.recordEvent(MemoryEvent{ MemoryEvent::Type::AidedInWar, 6, 30 });

    REQUIRE(rel.getScore() == 30);
    REQUIRE(rel.getHistory().size() == 1);
    REQUIRE(rel.getHistory()[0].type == MemoryEvent::Type::AidedInWar);
    REQUIRE(rel.getHistory()[0].turnOccurred == 6);
}

TEST_CASE("Relationship score clamps to [-100,100] across multiple events", "[milestone1][relationship]") {
    Relationship rel;
    rel.recordEvent(MemoryEvent{ MemoryEvent::Type::Betrayed, 1, -60 });
    rel.recordEvent(MemoryEvent{ MemoryEvent::Type::Betrayed, 4, -60 }); // would total -120
    REQUIRE(rel.getScore() == -100);
    // Both events must still be logged even though the score clamped —
    // the Chronicle needs the full history regardless of the clamp.
    REQUIRE(rel.getHistory().size() == 2);
}

TEST_CASE("decayTowardNeutral moves score toward zero without overshooting", "[milestone1][relationship]") {
    Relationship rel;
    rel.recordEvent(MemoryEvent{ MemoryEvent::Type::Betrayed, 1, -15 });
    REQUIRE(rel.getScore() == -15);

    rel.decayTowardNeutral(10);
    REQUIRE(rel.getScore() == -5);

    rel.decayTowardNeutral(10); // decay of 10 from -5 should stop AT zero, not go to +5
    REQUIRE(rel.getScore() == 0);
}

// ============================================================================
// 6. Registries (Class Reference §5, §7)
// ============================================================================
TEST_CASE("UnitRegistry.loadFromCsv + spawnUnit builds the correct concrete subclass", "[milestone1][registry]") {
    TempCsvFile csv(
        "code,name,attack,defense,mobility,grainUpkeep,ironCost\n"
        "1,Levies,3,2,2,2,0\n"
        "2,Retinue,6,6,3,3,10\n"
        "3,Siege Engine,8,1,1,4,25\n"
    );

    UnitRegistry registry;
    registry.loadFromCsv(csv.path);

    auto unit = registry.spawnUnit(/*code*/2, /*strength*/40);
    REQUIRE(unit->getUnitCode() == 2);
    REQUIRE(unit->getEffectiveAttack() == 6 * 40);
}

TEST_CASE("UnitRegistry.spawnUnit on an unknown code fails loudly rather than returning null", "[milestone1][registry]") {
    // Design decision this test locks in: an unregistered code is a programmer
    // error (bad CSV data or a typo'd code), not a recoverable game state, so
    // it should throw rather than return nullptr and let a caller null-deref later.
    TempCsvFile csv("code,name,attack,defense,mobility,grainUpkeep,ironCost\n1,Levies,3,2,2,2,0\n");
    UnitRegistry registry;
    registry.loadFromCsv(csv.path);
    REQUIRE_THROWS(registry.spawnUnit(999, 10));
}

TEST_CASE("BuildingRegistry.canAfford correctly checks both resources", "[milestone1][registry]") {
    TempCsvFile csv(
        "code,name,grainCost,ironCost,effectType,effectMagnitude\n"
        "1,Farm,0,5,GrainBoost,5\n"
    );
    BuildingRegistry registry;
    registry.loadFromCsv(csv.path);

    REQUIRE(registry.canAfford(1, /*grain*/0, /*iron*/5));   // exact cost is affordable
    REQUIRE_FALSE(registry.canAfford(1, /*grain*/0, /*iron*/4)); // one short
}

// ============================================================================
// 7. Exceptions (Class Reference §22)
// ============================================================================
TEST_CASE("InvalidProvinceActionException default constructor uses the exact spec'd MSG", "[milestone1][exceptions]") {
    InvalidProvinceActionException ex;
    REQUIRE(std::string(ex.what()) == "Action attempted on an invalid or unowned province");
}

TEST_CASE("InvalidProvinceActionException custom-message constructor overrides MSG", "[milestone1][exceptions]") {
    InvalidProvinceActionException ex("custom explanation");
    REQUIRE(std::string(ex.what()) == "custom explanation");
}

TEST_CASE("InsufficientResourcesException stores resourcesAvailable and embeds it in the message", "[milestone1][exceptions]") {
    InsufficientResourcesException ex(35);
    REQUIRE(ex.getResourcesAvailable() == 35);
    REQUIRE(std::string(ex.what()).find("35") != std::string::npos);

    ex.setResourcesAvailable(10);
    REQUIRE(ex.getResourcesAvailable() == 10);
}

TEST_CASE("InvalidCsvFormatException stores the offending line verbatim", "[milestone1][exceptions]") {
    InvalidCsvFormatException ex("3,BadRow,notAnInt");
    REQUIRE(ex.getOffendingLine() == "3,BadRow,notAnInt");
    REQUIRE(std::string(ex.what()).find("3,BadRow,notAnInt") != std::string::npos);
}

TEST_CASE("All game exceptions are catchable as std::exception (and as GameActionException)", "[milestone1][exceptions]") {
    // This is the actual regression risk with a custom exception hierarchy: a call
    // site that catches the base class must catch every subclass.
    int caught = 0;
    try { throw InvalidProvinceActionException(); }
    catch (const GameActionException&) { caught++; }
    try { throw InsufficientResourcesException(0); }
    catch (const GameActionException&) { caught++; }
    try { throw InvalidCsvFormatException("x"); }
    catch (const GameActionException&) { caught++; }
    REQUIRE(caught == 3);
}

// ============================================================================
// 8. CsvLoader (Class Reference §21 / Library Reference §4)
// ============================================================================
struct UnitRow { int code; std::string name; int atk; };

TEST_CASE("CsvLoader.load skips the header row and parses data rows", "[milestone1][csvloader]") {
    TempCsvFile csv(
        "code,name,attack,defense,mobility,grainUpkeep,ironCost\n"
        "1,Levies,3,2,2,2,0\n"
        "2,Retinue,6,6,3,3,10\n"
    );

    auto rowParser = [](const std::vector<std::string>& f) -> UnitRow {
        return UnitRow{ std::stoi(f[0]), f[1], std::stoi(f[2]) };
    };
    auto keyExtractor = [](const UnitRow& r) { return r.code; };

    auto result = CsvLoader::load<UnitRow>(csv.path, rowParser, keyExtractor);

    REQUIRE(result.size() == 2);        // NOT 3 — the header must not become a bogus row 0
    REQUIRE(result.at(1).name == "Levies");
    REQUIRE(result.at(2).atk == 6);
}

TEST_CASE("CsvLoader.load throws InvalidCsvFormatException on a malformed row", "[milestone1][csvloader]") {
    TempCsvFile csv(
        "code,name,attack,defense,mobility,grainUpkeep,ironCost\n"
        "notAnInt,Levies,3,2,2,2,0\n"
    );
    auto rowParser = [](const std::vector<std::string>& f) -> UnitRow {
        return UnitRow{ std::stoi(f[0]), f[1], std::stoi(f[2]) }; // std::stoi throws on "notAnInt"
    };
    auto keyExtractor = [](const UnitRow& r) { return r.code; };

    REQUIRE_THROWS_AS(
        CsvLoader::load<UnitRow>(csv.path, rowParser, keyExtractor),
        InvalidCsvFormatException
    );
}

TEST_CASE("CsvLoader.load throws on a missing file rather than silently returning empty", "[milestone1][csvloader]") {
    auto rowParser = [](const std::vector<std::string>& f) -> UnitRow {
        return UnitRow{ std::stoi(f[0]), f[1], std::stoi(f[2]) };
    };
    auto keyExtractor = [](const UnitRow& r) { return r.code; };
    REQUIRE_THROWS_AS(
        CsvLoader::load<UnitRow>("this/path/does/not/exist.csv", rowParser, keyExtractor),
        InvalidCsvFormatException
    );
}

TEST_CASE("CsvLoader.load ignores blank trailing lines", "[milestone1][csvloader]") {
    TempCsvFile csv(
        "code,name,attack,defense,mobility,grainUpkeep,ironCost\n"
        "1,Levies,3,2,2,2,0\n"
        "\n"   // trailing blank line, e.g. from a text editor's auto-newline
    );
    auto rowParser = [](const std::vector<std::string>& f) -> UnitRow {
        return UnitRow{ std::stoi(f[0]), f[1], std::stoi(f[2]) };
    };
    auto keyExtractor = [](const UnitRow& r) { return r.code; };

    auto result = CsvLoader::load<UnitRow>(csv.path, rowParser, keyExtractor);
    REQUIRE(result.size() == 1);
}

// ============================================================================
// Milestone 1 exit criteria (informal — this isn't a single TEST_CASE, it's a
// checklist): when every test above compiles AND passes, you've satisfied the
// 01_MILESTONE_1_FILE_STRUCTURE.md deliverable checklist's data-structure and
// CSV-loading items. The "CMake builds a blank window" and "folder structure
// exists" items aren't testable by Catch2 — verify those manually.
// ============================================================================
