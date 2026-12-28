---
title: Project rules - standing engineering rulings and their rationale
type: knowledge
status: living
created: 2026-12-21
updated: 2026-12-28
summary: Standing rules for CombatForge with rationale and concrete application guidelines. AGENTS.md summarizes them as one-liners; read the matching section here before work in that area.
---

# Project rules

Each rule is summarized in `AGENTS.md` as a one-liner; this doc records why the rule exists and how to apply it. Keep `AGENTS.md` and this file in sync.

## Architecture and module ownership

- **Foundation stack is fixed: GAS + Enhanced Input + StateTree.** Do not introduce parallel attribute, ability, input, or state-machine frameworks (such as Behavior Trees for combat AI or custom ability managers). Having one authoritative stack keeps player and AI combat unified and maintainable.
- **C++ core, thin Blueprint wrappers (AI-friendly development).** This project is actively co-developed with LLM agents (Codex, Claude Code, Gemini). Keep all core combat logic, state rules, and math in C++ and treat Blueprints strictly as thin configuration/asset-binding wrappers with little or no graph logic so agents can inspect, refactor, and unit-test every behavior without opaque binary Blueprint graphs.
- **AI-accessible data & custom tooling.** Prefer structured, inspectable data schemas over opaque binary blobs; as combat data structs grow complex, favor custom editor views backed by AI-readable formats over cramped built-in `UDataTable` grids.
- **Strict plugin boundary (`Plugins/CombatForge` vs `Source/CombatSystem`).** `CombatForge` is a reusable AAA action-combat framework targeting the bar of *Onimusha: Way of the Sword*, *Sekiro: Shadows Die Twice*, and *Monster Hunter Wilds*. Never let game-specific assets, boss mechanics, weapon gimmicks, or project terminology leak into `Plugins/CombatForge`. Ask: "Could another single-player action game reuse this unchanged?" If not, keep it in the game module.
- **Clear subsystem boundaries.** Input owns physical-to-logical mapping, ring buffer/state age tracking, preprocessing, sequence matching, deterministic arbitration, and intent emission. StateTree owns high-level state transitions, legality checks, and AI decision flow. GAS owns abilities, attributes, costs, cooldowns, gameplay effects, and cues. Animation Blueprints observe gameplay-approved state and never own authoritative combat decisions.

## Determinism and performance

- **Frame-based timing and deterministic arbitration.** Combat input buffers, command windows, simultaneous merges, and hold/charge thresholds must be frame-based rather than wall-clock based. Command conflict resolution always follows: (1) higher priority, (2) longer matched sequence, (3) smaller timing slack, (4) lower command ID. Avoid non-deterministic container iteration in arbitration or hot paths.
- **Zero-allocation hot paths.** Avoid per-frame heap allocations in `Tick`, input preprocessing, and command solving. Prefer fixed-size containers/buffers (`64-128` event ring capacity) and precompiled token arrays unless profiling justifies more complex structures.
- **Offline or init-time validation — trust lifecycle invariants.** Validate data assets and ownership invariants offline in editor tooling or once during initialization (`BeginPlay` / `check()`), rather than scattering defensive checks across hot paths or live gameplay callbacks. Do not add `if (GetWorld() != nullptr)` or repeated `if (GetCharacterMovement() != nullptr)` guards inside actors/components that only execute inside a live `UWorld`. Reserve runtime null checks strictly for values that can genuinely be null at runtime (dynamic combat targets, actors that may be destroyed mid-action, optional components, or editor/animation-preview entry points).

## Authoring, debugging, and code style

- **Data-driven authoring.** Author command tables, combo transitions, reaction profiles, timing windows, priorities, and consume behavior in data assets, GAS, and StateTree instead of branching on hardcoded move names or enemy archetypes.
- **Blueprint graph layout.** After adding, changing, removing, or reconnecting nodes in any Blueprint, including Animation Blueprints, always format each affected graph. Align related nodes, space branches apart, and minimize wire crossings without changing connections or values during formatting. Visually inspect the finished layout in Unreal Editor for overlaps, obscured labels, and hard-to-follow wires.
- **Temporary generated art.** Save generated images, videos, comparison renders, and review pages under the Git-ignored `Art/<Feature>/` folder at the project root. Reuse the feature folder and group related files by purpose, such as `Art/KatanaSprint/Pose/` and `Art/KatanaSprint/Video/`. Keep temporary outputs out of `Content/` and commits so the game can build and run without local review files.
- **Debuggability is mandatory.** Keep input timeline visibility, candidate match/rejection reasons, and state/combat diagnostics available in development builds.
- **Concise comments and clean UE categories.** Keep implementation comments brief and focused on invariants or traps. Put short doc comments directly above Blueprint-exposed `UPROPERTY` fields so editor tooltips live beside the declaration. Use flat singular `UPROPERTY` categories without `|` or `CombatForge`/`Combat` prefixes, and two-segment `Module|Feature` `UFUNCTION` categories (e.g. `CombatForge|Ability`).

## Design docs and workflow

- **Design contracts in `Doc/*.md` are authoritative.** Always inspect `Doc/` front matter or summaries before editing a covered subsystem. Never silently diverge code from design docs: either match the doc or update the doc with clear rationale in the same change.
- **Save plans before non-trivial work.** Store plans, merge proposals, and roadmaps in `.agents/plans/` with the required front matter, and update `Status`, steps, and `Log` alongside the work (`agent-docs.md`).
- **Only the user confirms.** Build verification and automated tests prove compilation and unit invariants, but gameplay feel and in-editor/PIE checks remain `awaiting-check` until the user confirms.
- **Commit messages:** short subject naming what changed, at most one line of body, no plan/phase/step/ticket references, and no `Co-Authored-By` trailers.
