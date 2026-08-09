# SHATTERLANDS — Milestone 3: Graphics, UI & Assets

**Goal:** turn the functionally-complete Milestone 2 build into a presentable, commercially-sellable product. This milestone is deliberately scoped to keep the asset list small — see GDD Pillar 4 ("cheap to render, expensive to master"). Nothing here should require a hired artist for the MVP; a solo developer with basic vector-drawing skills (Inkscape/Figma/Aseprite) can produce all of it.

---

## 1. Visual Identity

**Reference points (for mood only — do not copy):** *Dorfromantik*'s soft geometric shapes, *Reigns*' card-forward minimal UI, board-game components (think physical territory-control board games like Risk or Small World, rendered digitally).

**Palette:** 5-6 faction colors (must be colorblind-distinguishable — check with a simulator), a neutral "wildlands" gray-green, and a small terrain-tint palette (6 terrains × subtle tint on top of faction color, not competing with it).

**Shape language:** provinces are soft-edged rounded polygons ("blobs"), not hard hexes — reinforces the "shattered lands" theme and is more forgiving to procedurally generate attractively than a rigid grid.

---

## 2. Complete Asset List (this is the entire MVP art budget — deliberately short)

### 2.1 Map rendering
| Asset | Type | Notes |
|---|---|---|
| Province fill | Procedural (code-generated polygon + color), **not an image asset** | Zero art cost |
| Province border | Procedural stroke | Zero art cost |
| Terrain icon overlay | 6 small vector icons (plains/forest/hills/coast/mountains/wetlands) | Simple, single-color glyphs |
| Special feature icons | 2 icons (ruin, resource deposit) | Same style as terrain icons |
| Capital marker | 1 icon | A simple crown/banner glyph |

### 2.2 Units & military
| Asset | Type | Notes |
|---|---|---|
| Unit icons | 3 icons (Levy/Retinue/Siege) | Flat geometric, faction-colored plate + icon, same pattern you already validated in Hegemony |
| Army stack marker | 1 icon + count badge | Procedural badge, no per-army art needed |
| Battle resolution panel | UI composition, not new art | Reuses unit icons in a "vs" layout with an animated tug-of-war bar (simple lerp animation, no sprite frames needed) |

### 2.3 Warlords
| Asset | Type | Notes |
|---|---|---|
| Warlord portraits | **Procedurally generated**, not hand-drawn | Part-library system: 4-6 base silhouette shapes × faction color × 4-5 "marking" overlay variants (a stripe, a symbol, a scar-line) combinatorially recombined — gives huge apparent variety from ~15 actual source pieces. See Section 3. |
| Personality "tell" icons | 5 small icons matching the 5 personality traits (aggression/loyalty/opportunism/grudge/greed) | Shown in diplomacy panel so players can visually read a rival's disposition |

### 2.4 UI chrome
| Asset | Type | Notes |
|---|---|---|
| Panel backgrounds, buttons, resource icons (Grain/Iron/Influence) | Vector, flat | 3 resource icons, ~6-8 reusable panel/button styles |
| Typography | 1-2 licensed/free fonts (e.g. a serif display font for headers evoking "chronicle/history," a clean sans for body/numbers) | No custom font creation needed |
| Chronicle screen background | 1 static illustrated or procedural texture (parchment-style gradient, not literal art) | Can be a shader/gradient effect rather than an image |

**Total unique hand-made image assets for MVP: roughly 25-35 small vector icons + a handful of UI chrome pieces.** Everything else is procedural composition or raylib-drawn primitives (rectangles, rounded rects, polygons, lerped animations). This is the entire point of Pillar 4.

---

## 3. Procedural Portrait System (detail — this is the most "clever" asset-cost-saver in the whole game)

```
Layer 1 — Silhouette base (4-6 variants): head/shoulders shape, e.g. "stern," "gaunt,"
  "broad," "hooded" — drawn once each as a simple flat silhouette
Layer 2 — Faction color fill: applied programmatically, not baked into the art
Layer 3 — Marking overlay (4-5 variants): a scar, a face paint stripe, a circlet/crown
  variant, a hood/no-hood toggle — drawn once each as a transparent overlay
Layer 4 — Accent color (a secondary color pulled from a small curated palette,
  applied to Layer 3 only) — programmatic, not a separate asset

Combinatorial output: 5 silhouettes × 5 markings × (faction colors, ~6) × (accent
colors, ~6) = hundreds of visually distinct portraits from ~10 actual drawn pieces.
```
This directly implements GDD Section 13 and is the technical answer to "how do we make each AI warlord feel like a character without hiring a portrait artist for every one."

---

## 4. UI Screen Inventory & Requirements

Mirrors the checklist structure of your original Milestone 3 GUI requirements doc — same discipline, adapted content.

### 4.1 Main Menu
- New Run / Continue Run / Chronicle Archive / Legacy Unlocks / Settings / Quit
- Must display current total Legacy Points prominently (constant reminder of meta-progression, a proven retention pattern)

### 4.2 Run Setup Screen
- Map size selection
- Warlord archetype selection (locked archetypes shown grayed-out with unlock cost — classic "aspirational unlock" display, proven retention pattern)
- Trial modifier selection (optional difficulty modifiers for bonus Legacy)
- Seed display/entry (supports seed-sharing)

### 4.3 In-Run Screen (the main game screen)
Must always show, per your original checklist discipline:
- Current turn number and phase indicator (Early/Mid/Reckoning-Warning/Reckoning-Active)
- Player resources (Grain/Iron/Influence) with per-turn delta shown (+/- indicator)
- The province map (primary view, most screen real estate)
- A selected-province detail panel (owner, loyalty, building, garrison)
- A rival warlord relations strip (small portrait + relationship indicator per known rival — always visible, not buried in a submenu, since diplomacy is a core pillar)
- Turn end / "resolve turn" button, always reachable

### 4.4 Diplomacy Panel
- Opens on selecting a rival warlord
- Shows: relationship score (visualized, not just a number — e.g. a simple gauge), personality "tell" icons (Section 2.3), available diplomatic actions with cost and (where knowable) likely receptiveness hint
- Must clearly show *why* an action might fail (e.g. "relationship too low for alliance") — same "explain invalid actions to the player" discipline your original GUI milestone required for exceptions

### 4.5 Battle Resolution Panel
- Pre-battle: shows power ratio and estimated outcome band (per Milestone 2 Section 2) before the player commits
- Post-battle: animated resolution (simple lerp-based "tug of war" bar, casualty tally, outcome banner)

### 4.6 Reckoning Warning / Arrival overlay
- A distinct full-screen or banner treatment when the Reckoning is telegraphed and when it arrives — this is the game's dramatic climax beat and should look/feel different from routine turn UI

### 4.7 Run End / Chronicle Screen
- Outcome banner (Domination/Survivor/Vassal Empire/Defeat/Wipe)
- Generated Chronicle text (Milestone 2 Section 6)
- Legacy earned breakdown
- "Start New Run" prominent CTA (minimize friction back into the loop — this is the single most important UI flow in a roguelike, per Pillar 3)

### 4.8 Legacy Unlock Screen
- Tree/grid of unlockable archetypes, doctrines, biomes, Trials
- Clear spend/confirm flow

---

## 5. Animation & Juice (cheap wins, per raylib's strengths)

- Province ownership change: a brief color-flash/pulse on the conquered province, not a full animation sequence
- Resource ticker: numbers count up/down with a short tween rather than snapping instantly
- Turn transition: a short (300-500ms) fade/wipe, mostly to mask any per-turn computation hitching
- Battle resolution bar: simple eased lerp, 1-2 seconds, satisfying without requiring any sprite animation work

---

## 6. Audio Asset List

| Asset | Count | Notes |
|---|---|---|
| Ambient biome loops | 3-4 | Royalty-free/CC-licensed or commissioned; avoid the exact copyright trap that ended the AoT theme's commercial viability |
| UI stingers | ~8 (turn end, alliance formed, betrayal, war declared, battle won, battle lost, Reckoning warning, Reckoning arrival) | Short, punchy, can be sourced from a royalty-free SFX pack |
| Victory/defeat stings | 2-3 | Tied to Section 4.7 |

---

## 7. Packaging & Distribution (closing the original Java .exe pain point)

- CMake + static linking (or bundled DLLs) → single-folder distributable, no external runtime install required for the end user
- Test on a clean Windows VM/machine without dev tools installed before any itch.io upload — this is the actual verification step that was missing from the original project's Java attempt
- itch.io build: zip the exe + assets folder, butler-push if you want automated versioned uploads
- Consider a simple installer (Inno Setup) once past itch.io early access, ahead of a Steam listing

---

## 8. Milestone 3 Deliverable Checklist

- [ ] All screens in Section 4 implemented and navigable end-to-end
- [ ] Full asset list (Section 2) produced — target under 40 unique image files total
- [ ] Procedural portrait system produces visually distinct warlords across a test run of 20+ generated portraits
- [ ] Audio hooked up for all events in Section 6
- [ ] A full run is playable start-to-finish with no debug/placeholder UI visible
- [ ] Packaged build tested on a machine without your dev environment installed
- [ ] Colorblind-safe palette check passed
- [ ] Steam/itch.io store page assets (separate, small list: capsule image, 3-5 screenshots, a short trailer or GIF) — not part of the game build but needed for launch, worth planning for once this milestone is done
