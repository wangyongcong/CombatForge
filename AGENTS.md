# AGENTS.md

## The Coding Principles
### 1. Think Before Coding
**Don't assume. Don't hide confusion. Surface tradeoffs.**

Before implementing:
- State your assumptions explicitly. If uncertain, ask.
- If multiple interpretations exist, present them - don't pick silently.
- If a simpler approach exists, say so. Push back when warranted.
- If something is unclear, stop. Name what's confusing. Ask.

### 2. Simplicity First
**Minimum code that solves the problem. Nothing speculative.**
- No features beyond what was asked.
- No abstractions for single-use code.
- No "flexibility" or "configurability" that wasn't requested.
- No error handling for impossible scenarios.
- If you write 200 lines and it could be 50, rewrite it.

Ask yourself: "Would a senior engineer say this is overcomplicated?" If yes, simplify.

### 3. Surgical Changes
**Touch only what you must. Clean up only your own mess.**

When editing existing code:
- Don't "improve" adjacent code, comments, or formatting.
- Don't refactor things that aren't broken.
- Match existing style, even if you'd do it differently.
- If you notice unrelated dead code, mention it - don't delete it.

When your changes create orphans:
- Remove imports/variables/functions that YOUR changes made unused.
- Don't remove pre-existing dead code unless asked.

The test: Every changed line should trace directly to the user's request.

### 4. Goal-Driven Execution
**Define success criteria. Loop until verified.**

Transform tasks into verifiable goals:
- "Add validation" -> "Write tests for invalid inputs, then make them pass"
- "Fix the bug" -> "Write a test that reproduces it, then make it pass"
- "Refactor X" -> "Ensure tests pass before and after"

For multi-step tasks, state a brief plan:
```
1. [Step] -> verify: [check]
2. [Step] -> verify: [check]
3. [Step] -> verify: [check]
```

Strong success criteria let you loop independently. Weak criteria ("make it work") require constant clarification.

## Project Information
- Project: `CombatForge` (`CombatSystem.uproject`).
- Goal: Build a reusable, cutting-edge, deterministic, data-driven AAA single-player 3rd-person action combat foundation in UE5 for future action games, featuring physically accurate blade-on-blade and hand-to-hand combat on par with *Onimusha: Way of the Sword*, *Sekiro: Shadows Die Twice*, and *Monster Hunter Wilds*.
- Engine: Unreal Engine `5.9` (`C:\projects\UnrealEngine\UE_5.9`, `BuildSettingsVersion.V8`, `EngineIncludeOrderVersion.Unreal5_9`).
- AI-friendly engineering model (co-developed with LLM agents such as Codex, Claude Code, and Gemini):
  - Data-driven authoring, moving toward custom editor data views backed by AI-readable data formats where built-in DataTables are awkward for complex structs.
  - Core combat systems and logic implemented in C++.
  - Blueprints are thin configuration wrappers with none or minimal logic.
  - Automated combat capture and validation harness to drive reproducible unit and functional combat tests.
- Required foundation stack:
  - Gameplay Ability System (GAS): gameplay attributes, costs, cooldowns, effects, cues, and combat abilities.
  - Enhanced Input: physical input mapping, action definitions, and input ingestion.
  - StateTree: unified gameplay state machine for both player and AI decision flow.
  - Do not introduce parallel frameworks for these responsibilities unless explicitly requested.
- Module ownership:
  - `Plugins/CombatForge`: reusable, game-agnostic combat framework (input pipeline, StateTree runtime, GAS combat foundations, animation contracts, time dilation, hit/guard reactions, AI combat primitives). Must stay independent of any specific game's assets, terminology, or boss/enemy quirks.
  - `Source/CombatSystem`: game/sandbox module hosting project-specific characters, showcase demos, and integration glue.

## Agent Docs
Every agent (Codex, Claude Code, Antigravity, Cursor, or any other) follows these. The full rule, with the plan template and lifecycle, is `.agents/knowledge/agent-docs.md`; read it before creating, updating or closing any doc in `.agents`.
- `AGENTS.md` is the canonical rule file. `CLAUDE.md` imports `@AGENTS.md` so Claude Code loads the exact same rules without duplication.
- `.agents/skills/`: project Agent Skills (`<name>/SKILL.md` with `name` and `description` front matter), auto-discovered by Codex, Antigravity/Gemini, and Claude Code (via the `.claude/skills` directory junction).
- `.agents/knowledge/`: long-term project knowledge - system designs and standing rules. Describes how things are now. Procedures are skills in `.agents/skills/`; the `combatforge-knowledge` skill indexes the knowledge docs and `Doc/` contracts.
- `.agents/plans/`: plans, proposals, tickets, roadmaps and backlogs of unfinished work; memory that carries work across sessions. Done or superseded plans move to `.agents/plans/archive/`.
- `Doc/`: committed design contracts (`Doc/*.md`). Read document front matter or summary first before loading full content. If code and docs disagree, do not silently change behavior: align code to docs or update docs together with clear rationale.
- `.cache/<skill name>/`: files a skill or script keeps between runs, one subfolder per skill; git-ignored, safe to delete.
- `.agents/knowledge/` and `.agents/skills/` are tracked in git; `.agents/plans/`, `.claude/`, and `.cache/` are gitignored and stay local to this machine.
- Every file in `.agents/knowledge/` and `.agents/plans/` has front matter: `title`, `type` (`knowledge | plan | backlog`), `status` (`living | planned | in-progress | awaiting-check | on-hold | done | superseded | open`), `created`, `updated`, `summary`. Status details go in the doc's `## Status` section.
- Find before reading: `grep -H -E '^(status|summary):' .agents/plans/*.md` (or `.agents/knowledge/*.md`), then open only what the task needs; read large docs by `## ` section. File names are unique; find a doc named in text with `.agents/**/<name>.md`.
- Rule #1: before work bigger than a quick fix, save its plan in `.agents/plans/`. Update the plan's Status, steps and Log in the same change as the work. Only the user confirms a step; until then it is `awaiting-check`.
- Nothing the project needs lives only in a tool's private memory (Claude Code's auto-memory and the like); other agents can't see it.

## Standing Rules
Reasons and examples live in `.agents/knowledge/project-rules.md` (change both together).
- Determinism first: combat input timing and arbitration are frame-based (never wall-clock), with explicit deterministic tie-breaking (`higher priority > longer matched sequence > smaller timing slack > lower command id`) and deterministic container iteration.
- Data-driven behavior: author commands, abilities, reactions, windows, priorities, and consume rules in data assets/GAS/StateTree rather than hardcoded per-move or per-enemy branches.
- C++ core, thin Blueprint wrappers: implement combat logic and state transitions in C++; keep Blueprints as thin configuration/asset-wiring wrappers with none or minimal graph logic so both humans and LLM agents can read, diff, and verify behavior in source.
- After editing Blueprint nodes, including Animation Blueprint nodes, always format each affected graph and visually verify that nodes do not overlap and wires are easy to follow.
- Save temporary generated art and review media in the Git-ignored `Art/<Feature>/` folder at the project root. Group related outputs by purpose, such as `Art/KatanaSprint/Pose/` and `Art/KatanaSprint/Video/`.
- Strict subsystem ownership: input emits deterministic tokens/intents only; StateTree owns high-level state transitions, legality, and AI flow; GAS owns abilities, attributes, costs, cooldowns, and effects; ABP observes gameplay-approved state and never owns authoritative combat decisions.
- Strict plugin boundary: never put game-specific types, assets, tags, or one-off boss mechanics in `Plugins/CombatForge`. If another single-player action game cannot reuse it unchanged, it does not belong in the plugin.
- Debuggability is mandatory: keep input timeline visibility, candidate rejection reasons, and state/combat diagnostics available in dev builds.
- Hot-path safety: avoid per-frame heap allocations in `Tick`, input preprocessing, and command matching; prefer fixed-size structures where practical.
- Validate configs and invariants offline or once during initialization; do not scatter defensive null checks (e.g. `GetWorld()`, `GetCharacterMovement()`) across live gameplay callbacks where lifecycle guarantees validity. Reserve runtime null checks for genuinely optional or dynamic values (targets, optional components, destroyed actors, editor preview boundaries).
- Keep source code comments few and concise, except brief doc comments above Blueprint-exposed `UPROPERTY` fields so editor tooltips stay beside the code.
- Markdown: one line per paragraph, never hard-wrapped.

## Coding Style & Naming Conventions
- Follow Unreal Engine C++ coding standards: PascalCase types with UE prefixes (`A`, `U`, `F`, `E`, `I`, `T`), `b` prefix for booleans, `CombatForge` prefix for public plugin types, and `COMBATFORGE_API` exports where needed.
- File names match primary class/type names; folder layout mirrors subsystem boundaries (`Input`, `Framework`, `Ability`, `StateTree`, `Animation`, `TimeDilation`, `Common`, `Interface`).
- `UPROPERTY` categories: flat, singular, title-cased purpose labels without `|` or `CombatForge`/`Combat` prefixes (e.g., `Hit Reaction`, `Time Dilation`, `Ability Set`). StateTree instance data uses `Context`, `Input`, `Parameter`, `Output`, `Message`. Leave internal/transient properties uncategorized.
- `UFUNCTION` categories (Blueprint-exposed / `CallInEditor`): two-segment `Module|Feature` (e.g., `CombatForge|Ability`, `CombatForge|Parry`, `CombatForge|State`, `CombatForge|Time Dilation`). Leave internal callbacks uncategorized.
- C++ StateTree task editor display names omit implementation prefixes such as `STT`; use readable task names only.
- When referencing Blueprint assets to create in docs/plans, always name their C++ parent class.
- Avoid spaces and non-ASCII characters in asset names and folder paths.

## Testing Guidelines
- Meaningful changes to combat input or core deterministic combat mechanics must include or update UE Automation/Functional tests under `Plugins/CombatForge/Source/CombatForgeEditor/Private/Tests/` (buffer expiry/wraparound, sequence alternatives, simultaneous merge, hold/release/charge boundaries, arbitration determinism, replay consistency).
- Do not add unit tests for purely visual/presentation components unless asked.
- Build verification uses UE 5.9 UBT: `C:\projects\UnrealEngine\UE_5.9\Engine\Build\BatchFiles\Build.bat CombatSystemEditor Win64 Development -Project="C:\projects\CombatForge\CombatSystem.uproject" -WaitMutex -FromMsBuild`.
- Only the user confirms gameplay feel and in-editor/PIE behavior; agents mark built work `awaiting-check` until confirmed.

## Commit Messages
- Keep them short: a subject of a few words naming what changed, and at most one line of body.
- Say what's in the commit. Never mention how the work was planned or split, such as "step 3", "phase 2", a ticket number or a milestone; other developers only need to know what the commit contains.
- Do not add a `Co-Authored-By` trailer or any other attribution line.
- Example: `Upgrade project to UE 5.9` / `Update uproject, target build settings to V8 and Unreal5_9 include order.`
