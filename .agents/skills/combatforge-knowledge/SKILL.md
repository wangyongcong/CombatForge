---
name: combatforge-knowledge
description: "Index of CombatForge project knowledge docs under .agents/knowledge/ and design contracts under Doc/. Use before working on combat input, framework architecture, GAS abilities, StateTree, animation contracts, standing rules, or project plans."
---

# CombatForge Knowledge Router

Project standing rules, architecture notes, and committed design contracts live in `.agents/knowledge/` and `Doc/`. Do not load them blindly - pick only the doc(s) that match your task.

## How to read

- Inspect active plans without opening them: `grep -H -E '^(status|summary):' .agents/plans/*.md`.
- Inspect knowledge docs without opening them: `grep -H -E '^(status|summary):' .agents/knowledge/*.md`.
- For docs over ~15 KB, list `## ` headings first and read only the section your task needs.
- For committed design contracts in `Doc/*.md`, inspect front matter and `## Summary` first before reading full content.

## Knowledge Index

### Rules & Workflow
- **Project standing rules**: `.agents/knowledge/project-rules.md` - Rationale and application details for every rule summarized in `AGENTS.md`.
- **Agent docs & plan lifecycle**: `.agents/knowledge/agent-docs.md` - `.agents/` layout, front matter schema, plan statuses, and archiving rules. Read before creating, updating, or closing any doc in `.agents/`.

### Committed Design Contracts (`Doc/`)
- **Combat input runtime (V2)**: `Doc/CombatInputSystem.md` - Cardinal-only MUGEN-simplified V2 combat input runtime, token age counters, arbitration, and debugging.
- **Combat input matcher redesign**: `Doc/CombatInputSystemV2.md` - Incremental token-state matcher redesign notes (`~30a`, `/30a`, hold/release/charge).
- **Combat system framework**: `Doc/CombatSystemFramework.md` - High-level ownership contract across input, StateTree, GAS, animation, character/controller, and AI.
