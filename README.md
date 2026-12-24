# CombatForge

`CombatForge` is a reusable, cutting-edge, deterministic, data-driven AAA single-player third-person action combat foundation built on **Unreal Engine 5.9**. It is designed to serve as the core combat framework for future action games, featuring physically accurate blade-on-blade and hand-to-hand combat on par with *Onimusha: Way of the Sword*, *Sekiro: Shadows Die Twice*, and *Monster Hunter Wilds*.

## Architecture & Engineering Principles

CombatForge is built around Unreal Engine's native gameplay foundation stack with strict subsystem ownership:

- **Gameplay Ability System (GAS):** Attributes, costs, cooldowns, gameplay effects, gameplay cues, and combat abilities.
- **Enhanced Input:** Physical input ingestion feeding deterministic action/command buffering (`UCombatForgeActionInput` for 3rd-person action combat, with `UCombatForgeCommandInput` kept as an optional MUGEN-style motion-input sibling).
- **StateTree:** Unified high-level state machine for both player and AI combat flow.
- **Animation Contracts:** Animation Blueprints observe gameplay-approved state and never own authoritative combat decisions.

### AI-Friendly Engineering Model

This repository is intentionally structured for co-development with LLM coding agents (Codex, Claude Code, Antigravity/Gemini):

- **Core systems in C++:** All authoritative combat logic, math, state transitions, and arbitration live in readable, diffable C++.
- **Thin Blueprint wrappers:** Blueprints act strictly as lightweight configuration and asset-wiring wrappers with minimal or no graph logic.
- **Data-driven & inspectable:** Moves, windows, reactions, priorities, and tuning live in data assets and structured data (expanding toward custom editor data views backed by AI-readable text formats where built-in DataTables are awkward for complex structs).
- **Automated combat verification:** Deterministic unit tests and an upcoming automated combat capture & validation harness verify input buffering, timing windows, hit/deflect resolution, and combat invariants.

## Repository Layout

| Path | Purpose |
|---|---|
| [`Plugins/CombatForge/`](Plugins/CombatForge/) | Reusable, game-agnostic combat framework (`CombatForge` runtime + `CombatForgeEditor` editor tooling & automation tests). Must stay free of game-specific assets, tags, or boss quirks. |
| [`Source/CombatSystem/`](Source/CombatSystem/) | Game/sandbox module hosting showcase characters, demo integration, and UE target definitions (`BuildSettingsVersion.V8`, `EngineIncludeOrderVersion.Unreal5_9`). |
| [`Doc/`](Doc/) | Committed architecture and system design contracts. Read front matter and summaries before modifying covered subsystems. |
| [`Config/`](Config/) | Project, input, and editor defaults (including UE 5.9 built-in MCP server auto-start on port `18959`). |
| [`AGENTS.md`](AGENTS.md) / [`CLAUDE.md`](CLAUDE.md) | Canonical project rules and coding guidelines shared across Codex, Claude Code, and Antigravity. |
| [`.agents/knowledge/`](.agents/knowledge/) & [`.agents/skills/`](.agents/skills/) | Tracked long-term project knowledge (`agent-docs.md`, `project-rules.md`) and Agent Skills (`combatforge-knowledge`). Machine-local plans live in gitignored `.agents/plans/`. |

## Design Contracts

- [`Doc/CombatSystemFramework.md`](Doc/CombatSystemFramework.md) — Subsystem ownership and runtime data flow across input, StateTree, GAS, animation, character/controller, and AI.
- [`Doc/CombatInputSystem.md`](Doc/CombatInputSystem.md) — Deterministic fixed-step V2 combat input runtime specification.
- [`Doc/CombatInputSystemV2.md`](Doc/CombatInputSystemV2.md) — Incremental token-state matcher redesign notes.

## Roadmap

1. **Migrate & Fix:** Port proven generic subsystems (`MeleeTrace`, `GameplayMessageRouter`, Framework, GAS Abilities, Animation contracts, TimeDilation, StateTree/AI) into UE 5.9 while resolving bugs and removing game-specific leakage.
2. **System-by-System Refactor:** Harden each subsystem for AAA responsiveness and determinism (upgraded 3rd-person buffered input, GAS ASC tag consolidation, atomic hit `ExecutionCalculation`, pause-safe stacked HitStop, symmetric combatant Guard/Deflect/Posture, composition-first characters & AttributeSets).
3. **Blade-on-Blade & Hand-to-Hand Combat:** Physically accurate weapon-to-weapon contact detection, clash/bind/deflect geometry, procedural IK recoil, and hand-to-hand grappling on par with *Onimusha: Way of the Sword*.
4. **Custom Designer & AI-Readable Data Pipeline:** Custom Unreal Editor data views synced with AI-readable structured data formats for complex nested combat structs.
5. **Automated Combat Capture & Validation Harness:** Deterministic scenario runner, per-frame combat telemetry capture, automated assertion tests, and playable showcase demos.

## Getting Started

### Prerequisites

- **Unreal Engine 5.9** registered as EngineAssociation `5.9`
- **Git LFS** (`git lfs install` — `.uasset`, `.umap`, `.ubulk`, `.uptnl`, and raw art/media assets are LFS-tracked via [`.gitattributes`](.gitattributes))
- Visual Studio 2022 C++ toolchain (Windows 10/11 SDK)

### Build & Run

1. Clone the repository and pull LFS assets: `git lfs pull`.
2. Build the editor target from CLI (or open `CombatSystem.uproject` in Unreal Editor 5.9 / Rider):
   ```powershell
   C:\projects\UnrealEngine\UE_5.9\Engine\Build\BatchFiles\Build.bat CombatSystemEditor Win64 Development -Project="C:\projects\CombatForge\CombatSystem.uproject" -WaitMutex -FromMsBuild
   ```
3. Open [`CombatSystem.uproject`](CombatSystem.uproject) in Unreal Engine 5.9.

### UE 5.9 Built-In MCP Server & AI Agents

Unreal Engine 5.9's built-in `ModelContextProtocol` server (`AllToolsets`, `EditorToolset`, `BlueprintToolsets`, `GASToolsets`, `StateTreeToolset`, `InputToolset`, `RewindDebuggerToolset`, `AutomationTestToolset`, `LiveCodingToolset`) is pre-configured in [`Config/DefaultEditorPerProjectUserSettings.ini`](Config/DefaultEditorPerProjectUserSettings.ini) to auto-start on **`http://127.0.0.1:18959/mcp`** whenever Unreal Editor opens.

- **Claude Code:** Uses [`CLAUDE.md`](CLAUDE.md) (`@AGENTS.md`), [`.mcp.json`](.mcp.json), and a local `.claude/skills` directory junction pointing to `.agents/skills`.
- **Codex & Antigravity:** Automatically discover [`AGENTS.md`](AGENTS.md) and `.agents/skills/*/SKILL.md`, with local MCP configs in `.codex/config.toml` and `.gemini/settings.json` (gitignored).
