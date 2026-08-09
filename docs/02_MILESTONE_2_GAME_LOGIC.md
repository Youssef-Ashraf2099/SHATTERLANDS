# SHATTERLANDS — Milestone 2: Game Logic

**Goal:** by the end of this milestone the full game should be playable end-to-end via console/debug-UI output (raylib window + ImGui debug panels is fine — final art comes in Milestone 3). A full run — map generation through Reckoning through victory/defeat — must be completable without any polished graphics.

---

## 1. Turn Structure (the `TurnResolver` — equivalent to your `Battle.performTurn()`)

Each turn resolves in this fixed order. This ordering matters — later steps depend on earlier ones being finalized first.

```
1. PLAYER ORDERS PHASE
   - Player queues actions: build, recruit, move army, diplomatic action, or pass
   - Multiple actions allowed per turn if resources permit (unlike the strict
     "one action per turn" of the AoT project — this game allows a build AND
     a diplomatic action AND an army move in the same turn, since there's no
     real-time pressure forcing single-action turns)

2. AI ORDERS PHASE
   - Each AIWarlord::decideTurn() runs, using DecisionScorer (Section 4 below)
   - AI orders are computed but not yet applied (simultaneous resolution)

3. RESOLUTION PHASE (deterministic order, same for all turns)
   a. Diplomatic actions resolve first (alliances/pacts/tribute change relationships
      before combat, so a last-minute alliance CAN prevent a war this same turn)
   b. Building construction completes, resources spent
   c. Army movement resolves
   d. Combat resolves for any armies that ended movement in a contested province
      (see Section 2 — CombatResolver)
   e. Province ownership changes from conquest apply
   f. Economy tick: resource generation from all owned provinces, upkeep deducted
   g. Loyalty adjusts (recently conquered provinces creep toward stability or rebel)
   h. Relationship scores decay slightly toward neutral (prevents permanent grudge-lock)

4. EVENT PHASE
   - Check Reckoning warning/arrival triggers (Section 5)
   - Roll for random minor events (small flavor events — optional for MVP, can be a
     post-launch content addition per the GDD's scope section)

5. WIN/LOSS CHECK
   - RunState::checkEndConditions() per the table in GDD Section 5.3
   - If run continues: increment turn counter, return to step 1
   - If run ends: hand off to Chronicle generation (Section 6) and Legacy payout (Section 7)
```

---

## 2. Combat Resolution Formula

Deterministic-but-randomized, and — critically — **the player should be able to estimate the outcome before committing**, per GDD Pillar 2 (depth from systems, not micro).

```
attackerPower = Σ(unit.attack * unit.currentStrength) for all units in attacking army
defenderPower = Σ(unit.defense * unit.currentStrength) for all units in defending army
             + terrainDefenseBonus(targetProvince.terrain)
             + fortificationBonus(targetProvince)   // scales with loyalty & any Watchtower building

powerRatio = attackerPower / defenderPower

baseOutcome = clamp((powerRatio - 1.0) * 0.5, -0.4, 0.6)   // -0.4 to 0.6 range
varianceRoll = uniform(-0.15, 0.15)                          // the "fog of war" element
resolvedOutcome = baseOutcome + varianceRoll

if resolvedOutcome > 0.15:
    ATTACKER WINS. Province changes hands. Loyalty resets to 20 (low, needs stabilizing).
    Both armies take casualties proportional to (1 - resolvedOutcome) for attacker,
    proportional to 1.0 for defender (defender's army is largely destroyed on a clear loss).
elif resolvedOutcome < -0.15:
    DEFENDER WINS. Attacker's army takes heavy casualties, retreats to nearest owned province.
else:
    STALEMATE. Both armies take moderate casualties, no province changes hands.
    (This is the "close fight" outcome — keeps combat from being fully predictable
    even when the player has done the power-ratio math correctly.)
```

**Siege Engines** modify this: attacking a province with a Watchtower building or loyalty > 70 without at least 1 Siege Engine in the attacking army applies a flat -0.25 penalty to `resolvedOutcome` (fortified provinces are very hard to take with field troops alone — this gives Siege Engines a clear, teachable purpose without a full unit-type rock-paper-scissors table).

**UI implication (relevant for Milestone 3):** show the player `powerRatio` and a rough win-probability band *before* they commit to an attack — this is what makes combat "readable" rather than a black box, which matters a lot for a strategy game's trust with its player.

---

## 3. Diplomacy Engine Logic

### 3.1 Relationship score changes (base deltas — tune via `diplomacy_actions.csv`, not hardcoded)

| Event | Relationship delta | Reputation delta (affects ALL other warlords' trust, not just this one) |
|---|---|---|
| Alliance proposed & accepted | +20 | 0 |
| Alliance broken by you | -60 to the wronged party | -25 (global) |
| Tribute paid | +10 (scaled by amount) | 0 |
| War declared on them | -40 | -10 (global) |
| Aided them in a war they were losing | +30 | +5 (global) |
| Vassalization demand accepted (they submit) | Relationship set to a "subdued" state (functionally neutral, not hostile) | 0 |
| Rebellion incited against them (if discovered) | -50 | -15 (global) |

### 3.2 `DecisionScorer` — the adaptive AI layer (GDD Section 9.4)

This is the core "SML" system. It is **not** a trained neural network — it's a transparent weighted-sum model, which is the right tool here because (a) it's tunable by hand via CSV without an ML pipeline, (b) it's explainable/debuggable, which matters enormously for shipping a strategy game where "the AI did something inexplicable" is a bug report, not a feature.

```cpp
// Pseudocode — full implementation detail is an engineering task, this defines the contract
struct DecisionContext {
    float playerAggressionRatio;   // wars declared / total interactions, running average
    float playerBetrayalCount;     // pacts broken by player, this run
    float playerMilitaryStrength;  // relative to this AI's own strength
    float playerEconomicStrength;
    float currentRelationshipScore;
    float turnsUntilReckoning;
};

struct PersonalityWeights {  // loaded from warlord_personalities.csv
    float aggression, loyaltyToPacts, opportunism, grudgePersistence, expansionGreed;
};

float scoreAction(DiplomaticActionType action, DecisionContext ctx, PersonalityWeights w);
// returns a utility score per candidate action; AI picks the highest-scoring legal action
// each turn, with a small randomization epsilon to avoid fully deterministic/predictable AI
```

**The "adaptive" part:** `DecisionContext` fields like `playerAggressionRatio` and `playerBetrayalCount` are running values updated every turn from the actual game log — so the AI's scoring inputs genuinely shift based on this specific run's history, without needing any offline training or model file. This is what "data-driven, adaptive AI" means in a shippable, debuggable, offline single-player context.

---

## 4. Procedural Map Generation Algorithm

1. Decide province count `N` (40-70, scaled by chosen map size)
2. Generate `N` province seed points via Poisson-disc sampling in a bounded 2D space (guarantees even spacing, avoids clumping — cheap and well-documented algorithm)
3. Build adjacency via Delaunay triangulation of the seed points, then prune to keep each province at 3-6 neighbors (drop the longest edges first)
4. Assign terrain per province via a simple noise function (Perlin/value noise) mapped to the 6 terrain types, with a light smoothing pass so terrain doesn't look like random static (adjacent provinces bias toward similar terrain)
5. Assign base resource yields from `terrains.csv` modifiers, then add small per-province random variance
6. Roll special features (ruins/deposits) on ~15% of provinces
7. Place warlord starting positions: pick `K` provinces (K = number of warlords this run) that are maximally spread apart (greedy farthest-point selection) — prevents a warlord spawning boxed in by two rivals turn 1
8. Validate: every province must be reachable from every other (graph connectivity check) — regenerate if not (rare with Delaunay-derived graphs, but must be checked)

---

## 5. Reckoning Engine Logic

```
On run start: randomly select 1 ReckoningTemplate from reckoning_templates.csv
  (weighted by difficulty setting if player chose a Trial modifier)

At warningTurn (e.g. turn 12): fire a UI event + Chronicle log entry telegraphing
  the crisis type (but not its exact severity) — this is the "tension ramp" moment

At arrivalTurn (e.g. turn 20): apply the Reckoning's effect. Effect types (data-driven
  per template, examples):
  - "Horde": spawns a large neutral hostile army that attacks the weakest warlord's
    provinces first, then expands — creates emergent alliance pressure
  - "Plague": all provinces below a loyalty threshold lose population/yield for 3 turns
  - "Crusade": the single strongest AI warlord gets a temporary large military bonus
    and an aggression spike — direct player-facing threat if the player is currently strongest
  - "Succession Crisis": a random AI warlord's provinces temporarily reduce loyalty
    sharply — a "free window" for opportunistic players, but also for other AI

Run continues 3-5 more turns after arrival for the dust to settle, then win/loss
  conditions are evaluated per GDD Section 5.3.
```

---

## 6. Chronicle Generation (template-based, not real NLG — keep this cheap and reliable)

The Chronicle system logs structured events during the run (`MemoryEvent`-style entries, plus province-ownership-change events, plus Reckoning events) into an ordered list. At run end, a template-fill pass turns the log into readable prose:

```
Templates keyed by event type + outcome, e.g.:
  "In turn {turn}, {playerName} broke their pact with {rivalName}, plunging the
   continent into distrust."
  "As the {reckoningName} bore down on the shattered lands, {playerName} stood
   alone with {provinceCount} provinces to their name."

Selection logic: pick the ~6-10 most narratively significant events from the full
log (weighted by magnitude — a betrayal or the Reckoning arrival always makes the
cut; routine building construction never does), fill templates, concatenate into
a short (150-300 word) run summary.
```

This is deliberately simple (string templates + a significance filter, not a language model) — reliable, fast, zero runtime dependency risk, and fully within scope for a solo commercial project.

---

## 7. Legacy / Meta-Progression Logic

```
legacyEarned = baseForOutcomeTier(outcome)          // GDD Section 5.3 table
             + provincesControlledAtEnd * PROVINCE_WEIGHT
             + turnsSurvived * SURVIVAL_WEIGHT
             + alliancesKeptCount * DIPLOMACY_WEIGHT
             + vassalsAcquiredCount * DIPLOMACY_WEIGHT

MetaSave (persists across runs, separate serialized file from any mid-run save):
  - totalLegacyPoints (spendable currency)
  - unlockedArchetypes[], unlockedDoctrines[], unlockedMapBiomes[], unlockedTrials[]
  - chronicleArchive[]  // every past run's summary text, browsable — this alone is
                          a nice "look how far I've come" retention screen
```

---

## 8. Win/Loss Evaluation Logic

Implements the GDD Section 5.3 table directly:
```cpp
RunOutcome RunState::evaluateOutcome() const {
    if (playerControlsProvincePercent() >= 0.60) return RunOutcome::Domination;
    if (player->ownsCapital() && reckoningHasResolved()) return RunOutcome::ReckoningSurvivor;
    if (player->vassalCount() >= majorityOfActiveWarlords()) return RunOutcome::VassalEmpire;
    if (!player->ownsCapital()) return RunOutcome::Defeat;
    if (allWarlordsLostCapitals()) return RunOutcome::ReckoningWipe;
    return RunOutcome::InProgress;
}
```

---

## 9. Milestone 2 Deliverable Checklist

- [ ] Full turn resolution loop runs start-to-finish without crashing across many simulated turns
- [ ] Map generation produces valid, fully-connected province graphs consistently (test with 100+ seeds in an automated test)
- [ ] Combat resolves per the formula above, with unit tests covering: clear win, clear loss, stalemate, siege-penalty case
- [ ] Diplomacy actions correctly mutate relationship scores and are visible to the adaptive `DecisionScorer`
- [ ] At least 2 full AI-vs-AI runs can be simulated headlessly (no player input) to sanity-check AI doesn't get stuck or make illegal moves — useful automated regression test long-term
- [ ] Reckoning triggers correctly at the templated turns and applies its effect
- [ ] Chronicle produces readable (not just structurally valid) text for at least 5 different run outcomes
- [ ] Win/loss/survive conditions correctly end the run and hand off to Legacy calculation
- [ ] Playable via ImGui debug panels + raylib window — ugly is fine, functionally complete is the bar
