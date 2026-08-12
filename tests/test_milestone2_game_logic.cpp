// ============================================================================
// SHATTERLANDS — Milestone 2 TDD Suite: Game Logic
// (combat resolution, diplomacy + adaptive AI, map generation, Reckoning,
//  turn ordering, win/loss evaluation, Chronicle generation)
//
// PREREQUISITE: every test in test_milestone1_foundations.cpp passes first.
// This file assumes Province, Unit, Warlord, Relationship, Registries, and
// CsvLoader are fully implemented — it only exercises the logic layer built
// on top of them (per 02_MILESTONE_2_GAME_LOGIC.md).
//
// Same TDD workflow as file 1: work top-to-bottom, implement just enough
// to pass each SECTION before moving to the next.
// ============================================================================

#include <catch2/catch_test_macros.hpp>
#include <random>
#include <memory>

#include "engine/military/Army.hpp"
#include "engine/military/CombatResolver.hpp"
#include "engine/diplomacy/DiplomacyEngine.hpp"
#include "engine/ai/DecisionScorer.hpp"
#include "engine/warlord/AIWarlord.hpp"
#include "engine/warlord/PlayerWarlord.hpp"
#include "engine/world/MapGenerator.hpp"
#include "engine/world/ProvinceGraph.hpp"
#include "engine/reckoning/ReckoningEngine.hpp"
#include "engine/run/RunState.hpp"
#include "engine/run/TurnResolver.hpp"
#include "engine/meta/Chronicle.hpp"
#include "engine/meta/LegacyProgress.hpp"
#include "engine/exceptions/GameExceptions.hpp"

// ----------------------------------------------------------------------------
// Shared test fixtures / helpers
// ----------------------------------------------------------------------------
namespace {

Army makeArmy(int ownerId, int locationProvinceId, int atk, int def, int strength) {
    Army army(ownerId, locationProvinceId);
    // Retinue's stat shape (balanced atk/def) is the simplest one to reason
    // about in a combat test — construct with explicit stats so tests don't
    // silently depend on assets/data/units.csv values changing later.
    army.addUnit(std::make_unique<Retinue>(atk, def, /*mob*/3, /*grainUpkeep*/3, /*ironCost*/10, strength));
    return army;
}

TerrainData flatOpenTerrain() {
    // Plains, zero defense bonus — isolates the test from terrain-modifier logic.
    return TerrainData{ TerrainType::Plains, 3, 0, 0, /*defenseBonus*/0 };
}

} // namespace

// ============================================================================
// 1. CombatResolver (Class Reference §9 / Milestone 2 §2)
// ============================================================================
TEST_CASE("A dramatically stronger attacker wins decisively and predictably", "[milestone2][combat]") {
    Army attacker = makeArmy(1, 10, /*atk*/10, /*def*/10, /*strength*/100); // power 1000
    Army defender = makeArmy(2, 11, /*atk*/5, /*def*/5, /*strength*/20);    // power 100
    Province target(11, TerrainType::Plains, 3, 0, 0);
    TerrainData terrain = flatOpenTerrain();
    std::mt19937 rng(12345);

    // With a 10:1 power ratio, the +/-0.15 variance roll can never flip the
    // outcome (baseOutcome caps at 0.6, floor for a win is 0.15) — this must
    // win across every seed, not just this one. Loop several seeds to prove it.
    int wins = 0;
    for (uint32_t seed = 0; seed < 20; ++seed) {
        std::mt19937 seededRng(seed);
        auto result = resolveCombat(attacker, defender, target, terrain, seededRng);
        if (result.attackerWon) wins++;
    }
    REQUIRE(wins == 20);
}

TEST_CASE("A dramatically weaker attacker loses decisively and predictably", "[milestone2][combat]") {
    Army attacker = makeArmy(1, 10, 5, 5, 20);
    Army defender = makeArmy(2, 11, 10, 10, 100);
    Province target(11, TerrainType::Plains, 3, 0, 0);
    TerrainData terrain = flatOpenTerrain();

    int losses = 0;
    for (uint32_t seed = 0; seed < 20; ++seed) {
        std::mt19937 seededRng(seed);
        auto result = resolveCombat(attacker, defender, target, terrain, seededRng);
        if (!result.attackerWon && !result.wasStalemate) losses++;
    }
    REQUIRE(losses == 20);
}

TEST_CASE("Evenly matched armies produce a mix of outcomes across seeds (not deterministic)", "[milestone2][combat]") {
    // This is the test that actually validates the variance roll exists at all —
    // if someone "simplifies" resolveCombat to pure power comparison, this fails.
    int attackerWins = 0, defenderWins = 0, stalemates = 0;
    for (uint32_t seed = 0; seed < 100; ++seed) {
        Army attacker = makeArmy(1, 10, 6, 6, 50);
        Army defender = makeArmy(2, 11, 6, 6, 50);
        Province target(11, TerrainType::Plains, 3, 0, 0);
        TerrainData terrain = flatOpenTerrain();
        std::mt19937 seededRng(seed);
        auto result = resolveCombat(attacker, defender, target, terrain, seededRng);
        if (result.wasStalemate) stalemates++;
        else if (result.attackerWon) attackerWins++;
        else defenderWins++;
    }
    // Not asserting exact proportions (that's over-fitting the test to today's
    // constants) — just that ALL THREE outcome types actually occur.
    REQUIRE(attackerWins > 0);
    REQUIRE(defenderWins > 0);
    REQUIRE(stalemates > 0);
}

TEST_CASE("Attacking a fortified province without a Siege Engine applies the flat penalty", "[milestone2][combat]") {
    Army withoutSiege = makeArmy(1, 10, 8, 8, 60);
    Army withSiege(1, 10);
    withSiege.addUnit(std::make_unique<Retinue>(8, 8, 3, 3, 10, 60));
    withSiege.addUnit(std::make_unique<SiegeEngine>(8, 1, 1, 4, 25, 10));

    Province fortified(11, TerrainType::Hills, 0, 3, 0);
    fortified.setLoyalty(80); // > 70, triggers the fortification check per Milestone 2 §2
    TerrainData terrain{ TerrainType::Hills, 0, 3, 0, /*defenseBonus*/10 };
    Army defender = makeArmy(2, 11, 4, 4, 40);

    // Same seed for both so the only difference is siege-engine presence —
    // isolates the -0.25 penalty term specifically.
    std::mt19937 rngA(777), rngB(777);
    auto resultWithout = resolveCombat(withoutSiege, defender, fortified, terrain, rngA);
    auto resultWith = resolveCombat(withSiege, defender, fortified, terrain, rngB);

    REQUIRE(resultWith.resolvedOutcome > resultWithout.resolvedOutcome);
}

TEST_CASE("estimateWinProbability uses the same power math as resolveCombat, minus variance", "[milestone2][combat]") {
    // The UI honesty requirement from Milestone 2 §2: run many seeded resolveCombat
    // trials for a fixed matchup and confirm the attacker win RATE roughly tracks
    // what estimateWinProbability predicts. "Roughly" because variance is ±0.15
    // uniform — allow a generous tolerance band, this is a sanity check, not a
    // statistical proof.
    Province target(11, TerrainType::Plains, 3, 0, 0);
    TerrainData terrain = flatOpenTerrain();

    Army attacker = makeArmy(1, 10, 7, 7, 55);
    Army defender = makeArmy(2, 11, 6, 6, 55);
    float estimated = estimateWinProbability(attacker, defender, target, terrain);

    int wins = 0;
    const int trials = 200;
    for (int seed = 0; seed < trials; ++seed) {
        Army a = makeArmy(1, 10, 7, 7, 55);
        Army d = makeArmy(2, 11, 6, 6, 55);
        std::mt19937 rng(seed);
        if (resolveCombat(a, d, target, terrain, rng).attackerWon) wins++;
    }
    float actualRate = static_cast<float>(wins) / trials;
    REQUIRE(std::abs(actualRate - estimated) < 0.25f);
}

// ============================================================================
// 2. DiplomacyEngine (Class Reference §12 / Milestone 2 §3.1)
// ============================================================================
TEST_CASE("performAction throws InsufficientResourcesException when influence is too low", "[milestone2][diplomacy]") {
    DiplomacyEngine engine;
    engine.loadActionsFromCsv("assets/data/diplomacy_actions.csv"); // ProposeAlliance costs 20
    PlayerWarlord actor(1, "You", 250, 250, /*influence*/5, 5);
    AIWarlord target(2, "Rival", 250, 250, 0, 20,
                      WarlordPersonality{2, "The Diplomat", 0.2f, 0.9f, 0.3f, 0.4f, 0.3f});
    ProvinceGraph graph; // empty is fine for this test — the resource check should fail first

    REQUIRE_THROWS_AS(
        engine.performAction(DiplomaticActionType::ProposeAlliance, actor, target, graph, /*turn*/3),
        InsufficientResourcesException
    );
}

TEST_CASE("A successful ProposeAlliance applies the CSV relationshipDelta to both sides", "[milestone2][diplomacy]") {
    DiplomacyEngine engine;
    engine.loadActionsFromCsv("assets/data/diplomacy_actions.csv");
    PlayerWarlord actor(1, "You", 250, 250, /*influence*/50, 5);
    AIWarlord target(2, "Rival", 250, 250, 0, 20,
                      WarlordPersonality{2, "The Diplomat", 0.2f, 0.9f, 0.3f, 0.4f, 0.3f});
    ProvinceGraph graph;
    // NOTE: this test assumes contact between actor/target is established
    // some other way (e.g. bordering provinces, or a test-only bypass) —
    // if canPerformAction requires prior contact, set that up here first.

    engine.performAction(DiplomaticActionType::ProposeAlliance, actor, target, graph, 3);

    REQUIRE(actor.getRelationship(2).getScore() == 20);
    REQUIRE(target.getRelationship(1).getScore() == 20);
    REQUIRE(actor.getInfluence() == 30); // 50 - 20 cost
}

TEST_CASE("Declaring war on a CURRENT ALLY applies the harsher betrayal penalty, not the base war penalty", "[milestone2][diplomacy]") {
    // This test locks in the design gap flagged during CSV review: the base
    // diplomacy_actions.csv row for "Declare War" (-40/-10) is the stranger
    // case. Breaking an active alliance must be worse (-60/-25 per GDD §9.1),
    // and that difference has to live in DiplomacyEngine's logic, not the CSV.
    DiplomacyEngine engine;
    engine.loadActionsFromCsv("assets/data/diplomacy_actions.csv");
    PlayerWarlord actor(1, "You", 250, 250, 100, 5);
    AIWarlord target(2, "Rival", 250, 250, 0, 20,
                      WarlordPersonality{2, "The Diplomat", 0.2f, 0.9f, 0.3f, 0.4f, 0.3f});
    ProvinceGraph graph;

    engine.performAction(DiplomaticActionType::ProposeAlliance, actor, target, graph, 1);
    int scoreAfterAlliance = actor.getRelationship(2).getScore(); // should be 20

    engine.performAction(DiplomaticActionType::DeclareWar, actor, target, graph, 5);
    int scoreAfterBetrayal = actor.getRelationship(2).getScore();

    // Base war delta alone is -40; the alliance-break penalty must push it
    // meaningfully further than that from the post-alliance baseline.
    REQUIRE((scoreAfterAlliance - scoreAfterBetrayal) >= 60);
}

// ============================================================================
// 3. DecisionScorer / adaptive AI (Class Reference §14 / Milestone 2 §3.2)
// ============================================================================
TEST_CASE("scoreAction is a pure function: identical inputs always produce identical output", "[milestone2][ai]") {
    DecisionScorer scorer;
    DecisionContext ctx{ 0.3f, 1.0f, 1.2f, 0.9f, 0.1f, 8 };
    WarlordPersonality weights{ 1, "The Conqueror", 0.85f, 0.20f, 0.80f, 0.60f, 0.90f };

    float first = scorer.scoreAction(DiplomaticActionType::DeclareWar, ctx, weights);
    float second = scorer.scoreAction(DiplomaticActionType::DeclareWar, ctx, weights);
    REQUIRE(first == second);
}

TEST_CASE("Higher-aggression personalities score DeclareWar higher, all else equal", "[milestone2][ai]") {
    DecisionScorer scorer;
    DecisionContext ctx{ 0.3f, 0.0f, 1.0f, 1.0f, 0.0f, 10 };
    WarlordPersonality aggressive{ 1, "The Conqueror", 0.85f, 0.20f, 0.80f, 0.60f, 0.90f };
    WarlordPersonality peaceful{ 2, "The Diplomat", 0.20f, 0.90f, 0.30f, 0.40f, 0.30f };

    float aggressiveScore = scorer.scoreAction(DiplomaticActionType::DeclareWar, ctx, aggressive);
    float peacefulScore = scorer.scoreAction(DiplomaticActionType::DeclareWar, ctx, peaceful);
    REQUIRE(aggressiveScore > peacefulScore);
}

TEST_CASE("Rising playerBetrayalCount lowers the score of ProposeAlliance toward the player", "[milestone2][ai]") {
    // This IS the "adaptive"/data-driven behavior from GDD §9.4 — the whole
    // point of DecisionContext being rebuilt from live game state each turn.
    DecisionScorer scorer;
    WarlordPersonality weights{ 2, "The Diplomat", 0.20f, 0.90f, 0.30f, 0.40f, 0.30f };

    DecisionContext trustingCtx{ 0.1f, /*betrayals*/0.0f, 1.0f, 1.0f, 0.2f, 10 };
    DecisionContext wearyCtx{ 0.1f, /*betrayals*/3.0f, 1.0f, 1.0f, 0.2f, 10 };

    float trustingScore = scorer.scoreAction(DiplomaticActionType::ProposeAlliance, trustingCtx, weights);
    float wearyScore = scorer.scoreAction(DiplomaticActionType::ProposeAlliance, wearyCtx, weights);
    REQUIRE(wearyScore < trustingScore);
}

// ============================================================================
// 4. MapGenerator (Class Reference §4 / Milestone 2 §4)
// ============================================================================
TEST_CASE("generateMap produces exactly the requested province count", "[milestone2][mapgen]") {
    MapGenParams params{ /*provinceCount*/50, /*seed*/1337 };
    auto terrainTable = std::unordered_map<TerrainType, TerrainData>{
        { TerrainType::Plains, {TerrainType::Plains, 3,0,0,0} },
        { TerrainType::Forest, {TerrainType::Forest, 1,1,0,5} },
        { TerrainType::Hills, {TerrainType::Hills, 0,3,0,10} },
        { TerrainType::Coast, {TerrainType::Coast, 2,0,2,0} },
        { TerrainType::Mountains, {TerrainType::Mountains, -1,4,0,20} },
        { TerrainType::Wetlands, {TerrainType::Wetlands, 0,0,1,-5} },
    };
    ProvinceGraph graph = generateMap(params, terrainTable);
    REQUIRE(graph.getProvincesOwnedBy(-1).size() == 50); // all wildlands initially
}

TEST_CASE("generateMap ALWAYS produces a fully-connected graph, across many seeds", "[milestone2][mapgen]") {
    auto terrainTable = std::unordered_map<TerrainType, TerrainData>{
        { TerrainType::Plains, {TerrainType::Plains, 3,0,0,0} },
        { TerrainType::Forest, {TerrainType::Forest, 1,1,0,5} },
        { TerrainType::Hills, {TerrainType::Hills, 0,3,0,10} },
        { TerrainType::Coast, {TerrainType::Coast, 2,0,2,0} },
        { TerrainType::Mountains, {TerrainType::Mountains, -1,4,0,20} },
        { TerrainType::Wetlands, {TerrainType::Wetlands, 0,0,1,-5} },
    };
    // 100+ seeds per the Milestone 2 deliverable checklist item — this is the
    // single most important correctness property of the whole map system,
    // since a disconnected map can softlock a run.
    for (uint64_t seed = 0; seed < 100; ++seed) {
        MapGenParams params{ 50, seed };
        ProvinceGraph graph = generateMap(params, terrainTable);
        REQUIRE(graph.isFullyConnected());
    }
}

TEST_CASE("The same seed always reproduces an identical map", "[milestone2][mapgen]") {
    auto terrainTable = std::unordered_map<TerrainType, TerrainData>{
        { TerrainType::Plains, {TerrainType::Plains, 3,0,0,0} },
    };
    MapGenParams params{ 40, /*seed*/2024 };
    ProvinceGraph a = generateMap(params, terrainTable);
    ProvinceGraph b = generateMap(params, terrainTable);

    for (int id : a.getProvincesOwnedBy(-1)) {
        REQUIRE(a.getNeighbors(id) == b.getNeighbors(id));
        REQUIRE(a.getProvince(id).getTerrain() == b.getProvince(id).getTerrain());
    }
}

TEST_CASE("selectStartingProvinces returns N distinct, well-spread provinces", "[milestone2][mapgen]") {
    auto terrainTable = std::unordered_map<TerrainType, TerrainData>{
        { TerrainType::Plains, {TerrainType::Plains, 3,0,0,0} },
    };
    MapGenParams params{ 60, 55 };
    ProvinceGraph graph = generateMap(params, terrainTable);

    auto starts = selectStartingProvinces(graph, /*warlordCount*/4);
    REQUIRE(starts.size() == 4);

    // No duplicates.
    std::vector<int> sorted = starts;
    std::sort(sorted.begin(), sorted.end());
    REQUIRE(std::adjacent_find(sorted.begin(), sorted.end()) == sorted.end());

    // No two starting provinces should be direct neighbors — "maximally spread
    // apart" (Milestone 2 §4 step 7) at minimum rules out the trivial failure
    // of two warlords spawning next-door to each other.
    for (size_t i = 0; i < starts.size(); ++i)
        for (size_t j = i + 1; j < starts.size(); ++j)
            REQUIRE_FALSE(graph.areAdjacent(starts[i], starts[j]));
}

// ============================================================================
// 5. ReckoningEngine (Class Reference §17 / Milestone 2 §5)
// ============================================================================
TEST_CASE("ReckoningEngine fires the warning exactly once, at warningTurn", "[milestone2][reckoning]") {
    ReckoningEngine engine;
    std::vector<ReckoningTemplate> pool = {
        { 1, "The Great Horde Migration", 12, 20, 3, ReckoningTemplate::EffectType::Horde, "..." }
    };
    std::mt19937 rng(1);
    engine.selectTemplate(pool, rng);

    RunState state; // assumed default-constructible for a bare logic test — adjust if RunState needs a graph/warlords to construct at all
    for (int turn = 1; turn < 12; ++turn) engine.checkAndFire(turn, state);
    // (no direct "warning fired" getter was spec'd — if you add one, assert it
    // here; otherwise this test's real value is turn 12 below not throwing/
    // double-firing when called repeatedly across turns.)
    engine.checkAndFire(12, state);
    engine.checkAndFire(12, state); // calling twice on the same turn must not double-fire
}

TEST_CASE("ReckoningEngine.hasArrived flips true only at/after arrivalTurn", "[milestone2][reckoning]") {
    ReckoningEngine engine;
    std::vector<ReckoningTemplate> pool = {
        { 1, "The Great Horde Migration", 12, 20, 3, ReckoningTemplate::EffectType::Horde, "..." }
    };
    std::mt19937 rng(1);
    engine.selectTemplate(pool, rng);

    RunState state;
    for (int turn = 1; turn < 20; ++turn) {
        engine.checkAndFire(turn, state);
        REQUIRE_FALSE(engine.hasArrived());
    }
    engine.checkAndFire(20, state);
    REQUIRE(engine.hasArrived());
}

// ============================================================================
// 6. Win/Loss evaluation (Class Reference §18 / Milestone 2 §8)
// ============================================================================
// NOTE: these six tests each need a minimal-but-real RunState fixture (a small
// ProvinceGraph + a couple of Warlords). Exact fixture-building code depends
// on decisions you haven't locked yet (does RunState take an already-built
// ProvinceGraph in its constructor, or build one internally?) — the SHAPE of
// each test is below; fill in the fixture setup once that constructor exists.

TEST_CASE("evaluateOutcome returns Domination at >=60% province control", "[milestone2][outcome]") {
    // fixture: build a RunState where the player owns 6 of 10 provinces
    // REQUIRE(state.evaluateOutcome() == RunOutcome::Domination);
}

TEST_CASE("evaluateOutcome returns ReckoningSurvivor when capital held after Reckoning resolves", "[milestone2][outcome]") {
    // fixture: player owns < 60% but still owns capital; reckoningEngine.hasArrived() == true
    // REQUIRE(state.evaluateOutcome() == RunOutcome::ReckoningSurvivor);
}

TEST_CASE("evaluateOutcome returns VassalEmpire when player controls a majority of vassals", "[milestone2][outcome]") {
    // fixture: majority of active AI warlords are vassals of the player
    // REQUIRE(state.evaluateOutcome() == RunOutcome::VassalEmpire);
}

TEST_CASE("evaluateOutcome returns Defeat the instant the player loses their capital", "[milestone2][outcome]") {
    // fixture: player's capital province ownerId != player's id
    // REQUIRE(state.evaluateOutcome() == RunOutcome::Defeat);
}

TEST_CASE("evaluateOutcome returns ReckoningWipe when every warlord has lost their capital", "[milestone2][outcome]") {
    // fixture: all warlords, including player, have lost their capitals
    // REQUIRE(state.evaluateOutcome() == RunOutcome::ReckoningWipe);
}

TEST_CASE("evaluateOutcome returns InProgress when no end condition is met", "[milestone2][outcome]") {
    // fixture: fresh run state, turn 1
    // REQUIRE(state.evaluateOutcome() == RunOutcome::InProgress);
}

// ============================================================================
// 7. Chronicle generation (Class Reference §20 / Milestone 2 §6)
// ============================================================================
TEST_CASE("Chronicle::generate never returns an empty string for a finished run", "[milestone2][chronicle]") {
    // fixture: a RunState with at least one logged event and outcome != InProgress
    // std::string text = Chronicle::generate(state);
    // REQUIRE_FALSE(text.empty());
}

TEST_CASE("Chronicle::generate prioritizes high-magnitude events over routine ones", "[milestone2][chronicle]") {
    // fixture: eventLog with 20 low-magnitude "building constructed" entries
    // and 1 high-magnitude "alliance broken" entry.
    // std::string text = Chronicle::generate(state);
    // REQUIRE(text.find("broke") != std::string::npos or similar — depends on
    // final template wording, adjust once templates are written.
}

// ============================================================================
// 8. LegacyProgress (Class Reference §20)
// ============================================================================
TEST_CASE("awardLegacy accumulates total points", "[milestone2][legacy]") {
    LegacyProgress progress;
    progress.awardLegacy(50);
    progress.awardLegacy(30);
    REQUIRE(progress.getTotalLegacyPoints() == 80);
}

TEST_CASE("tryUnlock succeeds and deducts cost when affordable", "[milestone2][legacy]") {
    LegacyProgress progress;
    progress.awardLegacy(150);
    std::vector<int> archetypes;

    bool result = progress.tryUnlock(/*code*/3, /*cost*/150, archetypes);
    REQUIRE(result);
    REQUIRE(progress.getTotalLegacyPoints() == 0);
    REQUIRE(archetypes.size() == 1);
    REQUIRE(archetypes[0] == 3);
}

TEST_CASE("tryUnlock fails and changes nothing when unaffordable", "[milestone2][legacy]") {
    LegacyProgress progress;
    progress.awardLegacy(50);
    std::vector<int> archetypes;

    bool result = progress.tryUnlock(3, 150, archetypes);
    REQUIRE_FALSE(result);
    REQUIRE(progress.getTotalLegacyPoints() == 50); // unchanged
    REQUIRE(archetypes.empty());
}

// ============================================================================
// Milestone 2 exit criteria: sections 1-3 and 8 above should be fully
// runnable as-is once the corresponding classes exist. Sections 6-7 are
// intentionally left as commented fixture SHAPES rather than finished
// tests — RunState's exact construction contract is the one piece of doc 04
// that was deliberately left light (per the render/UI note), so fill those
// in once you've decided how a RunState gets built for a test in isolation
// from a full game bootstrap.
// ============================================================================
