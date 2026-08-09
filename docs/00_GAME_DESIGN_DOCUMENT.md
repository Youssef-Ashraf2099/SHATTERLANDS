# SHATTERLANDS
### A Roguelike Conquest RTS — Game Design Document

**Version:** 0.1 (Living Document)
**Genre:** Roguelike RTS / 4X-lite / Grand Strategy hybrid
**Platform:** PC (Windows/Linux), offline single-player
**Target build:** Native .exe, no external runtime dependency
**Engine/Stack:** C++17, raylib (OpenGL), Dear ImGui, Cereal (save/serialization), GDAL not required (fictional maps)

---

## 1. Elevator Pitch

> Every run drops you onto a shattered, procedurally-generated continent as a fledgling warlord with one province and a handful of soldiers. You have roughly 20 turns before the **Reckoning** — a scripted continental crisis — forces a final confrontation. In that window you must expand your territory through conquest, alliance, tribute, or betrayal, build an economy that can survive it, and grow strong enough to either dominate the map or survive the Reckoning as the last sovereign power standing. Die or fall short, and you keep a slice of what you earned — a Legacy — which permanently unlocks new starting traits, doctrines, and warlord archetypes for your next run.

**One-line pitch:** *Slay the Spire's run structure meets Crusader Kings' diplomacy, played out in 25-minute sessions with the visual weight of a board game.*

---

## 2. Design Pillars

These five pillars are the filter for every design decision in this document. If a proposed feature doesn't clearly serve at least one pillar, cut it.

| Pillar | Meaning in practice |
|---|---|
| **1. Every run is a story** | Procedural generation + diplomacy AI must produce memorable, tellable moments (betrayals, last-stands, alliances of convenience), not just numbers going up. |
| **2. Depth from systems, not micro** | Combat is resolved by strategic decisions (army composition, positioning, timing) not twitch skill. No unit-by-unit clicking required to compete. |
| **3. Losing teaches, never punishes** | A failed run still pays out Legacy progress. The player should end every run — win or lose — wanting to start the next one within 10 seconds. |
| **4. Cheap to render, expensive to master** | Flat-shaded vector/geometric art keeps the asset budget tiny. All depth comes from systems, UI clarity, and readable game-state, not visual fidelity. |
| **5. The AI is a character, not a stat block** | Rival warlords have personalities, memories, and grudges that visibly affect their behavior. Diplomacy should feel like negotiating with a person, not a difficulty slider. |

---

## 3. Target Audience & Commercial Positioning

**Primary audience:** Fans of roguelike deckbuilders (Slay the Spire, Monster Train) who also like grand strategy (Crusader Kings, Civilization) but are put off by 40+ hour campaigns. This is the "I have 30 minutes tonight" strategy game.

**Comparable titles (for positioning, not copying):**
- *Slay the Spire* — run structure, meta-progression, "one more run" hook
- *Reigns* / *Reigns: Kings & Queens* — simple-graphics diplomacy with narrative weight
- *Dorfromantik* — proof that minimalist geometric art can carry a full commercial release
- *Election Year Knife Fight* / *Fog of Love* — lightweight negotiation-as-gameplay
- *Hegemony* (your other project) — same design DNA (data-driven, CSV-based systems) but opposite scope: long sessions vs. short runs

**Commercial plan:** itch.io first (early access, cheap, community feedback), premium one-time purchase in the **$6.99–$9.99** range, same tier as Hegemony. Steam release once the meta-progression loop is proven to retain players across 10+ runs in playtesting.

**Why this is more commercially viable than the AoT-derived version:** the original university project was a single, non-replayable scenario. A roguelike structure turns a "finished once" tower-defense game into a game people return to — replayability is the entire commercial thesis here.

---

## 4. Core Loop

### 4.1 The 30-Second Loop (moment-to-moment)
```
OBSERVE (map state, rival intentions) 
  → DECIDE (attack / negotiate / build / recruit) 
    → RESOLVE (turn advances, outcome shown) 
      → REACT (rival responses, new opportunities) 
        → repeat
```

### 4.2 The 25-Minute Loop (one run)
```
Run Start (1 province, 1 warlord, procedurally rolled map)
  → Early Game (turns 1-7): scout, secure home region, first diplomacy contacts
    → Mid Game (turns 8-16): expansion via conquest/vassalage, tech/building investment
      → Reckoning Warning (turn ~17): the crisis is telegraphed, final positioning
        → The Reckoning (turn ~20-25): scripted continental event forces confrontation
          → Run End (victory / defeat / survival) → Legacy payout → back to Run Start
```

### 4.3 The Meta Loop (across many runs)
```
Complete run → earn Legacy Points + Chronicle entry (this run's "story")
  → spend Legacy Points on: new warlord archetypes, starting doctrines, map biomes,
    difficulty modifiers ("Trials"), cosmetic banners/heraldry
  → unlocked content changes the texture of future runs → replay value compounds
```

---

## 5. Run Structure

### 5.1 Turns, not real-time
Unlike a traditional RTS, SHATTERLANDS is **turn-based with simultaneous resolution** (all players/AI submit orders, then the turn resolves at once). This is a deliberate genre choice:
- Eliminates the need for real-time unit animation and pathfinding polish (asset/dev cost win)
- Supports pause-and-think strategic decisions, matching Pillar 2 (depth from systems, not micro)
- Matches your Hegemony pacing philosophy (pause & queue) but compressed further

A full run is **20-25 turns**, each turn representing roughly one "season." At ~1 minute of real decision time per turn average, this naturally produces the 20-35 minute session target.

### 5.2 The Reckoning (the roguelike "descent" pressure)
Every roguelike needs a clock that prevents turtling. SHATTERLANDS uses **the Reckoning**: a scripted, procedurally-flavored continental crisis (a Great Horde migration, a plague, a rival hegemon's crusade — randomized per run from a pool of 6-8 templates) that is telegraphed starting turn ~12 and fully arrives turn ~20. The player and every AI warlord must be strong enough to survive or benefit from it. This:
- Forces expansion (Pillar: no passive play)
- Gives each run a distinct "flavor" and climax (Pillar 1: every run is a story)
- Is data-driven — Reckoning templates live in a CSV, easy to add more post-launch

### 5.3 Win / Loss / Survive conditions
| Outcome | Condition | Legacy payout |
|---|---|---|
| **Domination** | Control 60%+ of continental provinces by run end | Highest |
| **Reckoning Survivor** | Still hold your capital province after the Reckoning resolves | High |
| **Vassal Empire** | End the run as the dominant power in a web of vassals (indirect control) | Medium-high |
| **Defeat (capital lost)** | Your capital province is conquered | Low but non-zero — partial credit for turns survived + provinces ever held |
| **Reckoning Wipe** | The Reckoning event overwhelms the whole continent (everyone loses) | Low, flavored as a "grim ending" Chronicle entry — still fun to read |

Critically: **there is no run that pays zero Legacy.** This is the core anti-frustration mechanic (Pillar 3).

---

## 6. World & Territory System

### 6.1 Procedural map generation
- Fictional continent, **not** real-world geography (avoids the GDAL/real-map overhead you used in Hegemony — this game is meant to be lighter)
- Generated as a **province graph**: 40-70 provinces (scales with difficulty/map size setting), each a node with 3-6 neighbor connections, not a hex grid — this simplifies both rendering (draw provinces as simple polygons/blobs) and pathfinding logic (graph traversal instead of grid pathfinding)
- Each province has: terrain type (plains/forest/hills/coast/mountains/wetlands — 6 types), a base resource yield, and 0-2 special features (a resource deposit, a strategic chokepoint, a ruin granting a one-time bonus)
- Procedural generation seeded — same seed reproduces same map (supports "daily challenge" seeds later as a retention feature)

### 6.2 Territory ownership & control
- Every province has an owner (a warlord, including the player or an AI), or is unclaimed ("wildlands")
- Provinces have a **Loyalty** stat (0-100): freshly conquered provinces start low, rebel risk is high; loyalty rises over time or with garrisons/policy choices
- Border provinces determine **contact**: warlords only know about (and can interact with) rivals whose territory borders or has been scouted — this creates natural "fog of politics," not just fog of war

---

## 7. Economy System

Deliberately simple — 3 core resources, not 8+ (contrast with Hegemony's deeper economic sim; this game needs to resolve fast per-turn).

| Resource | Generated by | Spent on |
|---|---|---|
| **Grain** | Farmland provinces, plains terrain | Population growth, army upkeep (armies starve without it) |
| **Iron** | Hills/mountain provinces, deposits | Buildings, unit recruitment, siege equipment |
| **Influence** | Capital + diplomacy actions + shrines/ruins | Diplomacy actions (proposals, bribes), Legacy-unlocked doctrines mid-run |

Each province can build **one building per turn slot**, chosen from a small fixed set (Farm, Mine, Barracks, Watchtower, Shrine, Market) — deliberately few building types so the strategic depth comes from *where* and *when* to build, not from parsing a huge tech tree mid-run.

---

## 8. Military System

### 8.1 Army composition (stat-based, not counter-based — matching your Hegemony combat philosophy)
Three unit archetypes, each with **Attack / Defense / Mobility** stats rather than hard rock-paper-scissors counters:

| Unit | Role | Notes |
|---|---|---|
| **Levies** | Cheap, fast to raise | Low stats, high grain upkeep, good for garrisons |
| **Retinue** | Iron-cost professional troops | Balanced stats, the backbone of a real army |
| **Siege Engines** | Iron+turns to build | Needed to take fortified/high-loyalty provinces, weak in the open |

Combat between two armies resolves via a deterministic-but-randomized formula (full formula spec lives in Milestone 2 doc) factoring in stat totals, terrain modifier, and a small variance roll — readable enough that a player can predict likely outcomes, per Pillar 2.

### 8.2 No unit micro during battle
Battles resolve at the "declare attack, see outcome" level — no real-time unit control. This is the single biggest asset/dev-cost saver in the whole design: **no combat animation systems, no unit AI pathing during battle, no particle-heavy VFX budget required.** Battle outcomes are communicated via a short animated summary panel (troop icons, a resolved bar-fight-style tug-of-war animation, casualties tally) — cheap to build, satisfying to watch.

---

## 9. Diplomacy System

This is the heart of what makes SHATTERLANDS different from a generic 4X-lite.

### 9.1 Relationship model
Every AI warlord tracks a relationship score with every other warlord they've had contact with, plus a small set of **remembered events** (you broke a treaty with them turn 6; they helped you against a common enemy turn 11). These remembered events modify future behavior — this is the "grudges and memory" system, same philosophy as your Hegemony AI design, scaled down to fit a 20-turn run.

### 9.2 Diplomatic actions available to the player
| Action | Effect |
|---|---|
| **Propose Alliance** | Mutual defense pact; breaking it later has a large relationship/reputation penalty |
| **Offer Tribute** | Pay Grain/Iron/Influence to improve relations or buy peace |
| **Demand Vassalage** | Threaten/coerce a weaker neighbor into vassal status (their provinces stay theirs but they pay you tribute and can't attack you) |
| **Propose Non-Aggression Pact** | Lighter than alliance, shorter-term, lower reputation cost if broken |
| **Incite Rebellion** | Covertly reduce a rival province's Loyalty (Influence cost) |
| **Declare War** | No diplomacy needed, but has a Reputation cost affecting all future negotiations |

### 9.3 AI warlord personalities (data-driven, CSV-defined — same approach as Hegemony's faction rules)
Each AI warlord is instantiated from a personality template (CSV row) defining weights like `aggression`, `loyalty_to_pacts`, `opportunism`, `grudge_persistence`, `expansion_greed`. This means new personalities are content, not code — you can add "The Zealot," "The Merchant-Prince," "The Turncoat" post-launch without touching engine logic.

### 9.4 Lightweight adaptive AI ("SML" — the data-driven learning layer)
Rather than a full ML model (heavy, hard to tune, unpredictable — bad fit for a strategy game where players want to *understand* the AI), SHATTERLANDS uses a **tractable online-adjustment system**:
- Each AI warlord tracks simple running statistics about the player's behavior this run (aggression ratio, betrayal count, preferred unit mix)
- A small weighted-scoring model (not a neural net — a transparent, tunable linear model over ~6-8 features) shifts that AI's decision weights turn-to-turn in response
- Example: if the player has broken 2 prior pacts, all AI warlords' `trust_of_player` modifier drops, making alliance offers harder to land — the game "remembers" you're a treaty-breaker within a run
- This is genuinely "data-driven AI" without the commercial/technical risk of shipping an actual trained ML model in an offline single-player game — and it's explainable, which matters for player trust in a strategy game

---

## 10. Roguelike Meta-Progression

### 10.1 Legacy Points
Earned every run based on: provinces controlled, turns survived, diplomacy achievements (alliances kept, rivals vassalized), and run outcome tier (Section 5.3 table).

### 10.2 What Legacy Points unlock
- **Warlord Archetypes**: new starting playable characters with unique starting bonuses and a personal trait (e.g., "The Diplomat" starts with +Influence and cheaper diplomacy; "The Reaver" starts with stronger Levies but worse starting relations)
- **Doctrines**: run-start policy choices (e.g., "Iron Discipline" = armies never starve but cost more Grain upkeep)
- **Map biomes/sizes**: unlock larger continents (more provinces, longer runs) or unusual biome mixes (archipelago maps, mountain-heavy maps) for variety
- **Trials**: opt-in difficulty modifiers for bonus Legacy (e.g., "Early Reckoning" — crisis arrives turn 14 instead of 20)
- **Chronicle** cosmetic unlocks: banner colors, warlord portraits, title flavor text — zero gameplay effect, pure "collection" hook for Achiever-type players

### 10.3 The Chronicle (narrative retention hook)
After every run, a short auto-generated summary ("The Chronicle") is written from the run's actual event log — who you allied with, who betrayed you, your final fate. This is cheap to build (template-based text generation from logged events, not real NLG) but is the single best "I want to tell someone about this run" feature a roguelike can have, and it directly serves Pillar 1.

---

## 11. Player Psychology & Retention Hooks

| Motivation type (Bartle) | How SHATTERLANDS serves them |
|---|---|
| **Achiever** | Legacy unlock tree, victory-tier grading, Trials for bonus challenge |
| **Explorer** | Procedural maps, varied Reckoning event types, Chronicle reading back |
| **Socializer** | (Offline single-player — served indirectly via shareable Chronicle text/screenshots, seed-sharing for "try my map") |
| **Killer** | Domination win condition, betrayal mechanics, war as a valid primary strategy |

**Reward schedule design:** run outcomes use a **variable** schedule (Section 5.3 — payout varies with performance, never zero) layered on a **fixed** meta-schedule (every run, guaranteed, grants at least a Chronicle entry and some Legacy). This combination is deliberately addictive without being predatory — there's no monetized loot box or timer-gated mechanic; the "variable reward" here is narrative/strategic outcome, not a paywalled RNG box.

---

## 12. Difficulty & Balancing

- **Dynamic-lite**: AI aggression/expansion weights scale mildly with player's current strength (prevents runaway snowballing in either direction) — but stays subtle enough not to feel like rubber-banding
- **Selection**: player picks map size and Trials at run start — explicit difficulty selection, not hidden
- Balancing data (unit stats, building costs, AI personality weights, Reckoning severity) all lives in CSVs — matches your Hegemony workflow, lets you rebalance without recompiling

---

## 13. Art Style & UI

- **Flat-shaded vector/geometric art.** Provinces are rendered as soft-edged polygon blobs in faction colors (same visual language you already validated in Hegemony's flat-icon unit rendering). No terrain texture painting needed — terrain type communicated via a simple icon overlay + color tint per province.
- Warlord portraits: simple geometric/silhouette avatars (procedurally color/shape varied from a small part library), not hand-illustrated — this is the single biggest asset-cost reducer for the "characters with personality" pillar
- UI is the actual star of this game's visual identity — treat it like a board game / card game UI (clean panels, iconography, legible numbers) rather than trying to compete on world rendering fidelity
- Full detail in Milestone 3 doc

## 14. Audio Direction
- Minimal, mood-driven ambient loops per biome (3-4 tracks total for MVP)
- UI/event stingers for key beats (alliance formed, betrayal, Reckoning warning, victory/defeat) — these carry a disproportionate amount of the emotional weight for very little asset cost
- No licensed music; commission or use royalty-free/CC-licensed tracks to avoid the exact copyright problem that motivated leaving the AoT theme behind

---

## 15. Replayability & Procedural Generation Summary
- Seeded province graph generation
- Randomized Reckoning template per run (6-8 templates at launch)
- Randomized AI personality assignment per run (drawn from a growing pool as Legacy unlocks add more)
- Randomized special province features (ruins, deposits)
- Result: structurally similar 20-turn shape every run (predictable enough to master), but different *story* every time (Pillar 1)

---

## 16. Scope & MVP Definition

**MVP (what "done" means for a sellable v1.0):**
- 1 continent size, ~50 provinces
- 3 unit types, 6 building types, 3 resources
- 4 Reckoning templates
- 5 AI personality templates
- 4 warlord archetypes (1 unlocked at start, 3 Legacy-unlockable)
- Full diplomacy action set (Section 9.2)
- Chronicle text generation
- Save/resume mid-run (not just meta-save)

**Explicitly out of scope for v1.0** (candidates for post-launch content patches): multiplayer, naval warfare, larger map sizes, daily-challenge seeds, additional Reckoning templates, Steam Workshop/modding support.

---

## 17. Risks & Mitigations

| Risk | Mitigation |
|---|---|
| Diplomacy AI feels shallow/predictable | Weighted-scoring model (Section 9.4) with per-run adaptive memory; playtest specifically for "did the AI surprise you" |
| 20-turn runs feel too short for meaningful strategy | Playtest turn count early with a paper/Excel prototype before writing engine code (see Milestone 2) |
| Flat/geometric art reads as "cheap" rather than "stylish" | Invest disproportionate polish in UI typography, color palette, and the Chronicle/portrait system — these are what players screenshot |
| Scope creep (this doc already lists a lot) | MVP list in Section 16 is the actual contract — anything not on it goes to a post-launch backlog, not v1.0 |
| Overlap/confusion with your other project (Hegemony) | Keep positioning distinct in marketing: Hegemony = deep long-session grand strategy; Shatterlands = fast roguelike run-based strategy. Different audience entry point, shared design DNA. |

---

*End of core Game Design Document. See milestone documents 01, 02, and 03 for implementation breakdown.*
