---
title: Agent docs - where knowledge and plans live, and how plans move
type: knowledge
status: living
created: 2026-12-21
updated: 2026-12-21
summary: The layout of .agents, the front matter every doc carries, the plan lifecycle from planned to archive, and what may live in an agent's private memory. Read before creating, updating or closing any doc in .agents.
---

# Agent docs

Every agent working in this repository follows this: Codex, Claude Code, Antigravity, Cursor, any other, and people. `AGENTS.md` carries the short version (`CLAUDE.md` imports `@AGENTS.md`); change `AGENTS.md` and this doc together.

## Layout

| Where | What | Who reads it |
|---|---|---|
| `AGENTS.md` | Rules every session needs. Kept short because it is loaded in full every session. | Codex and Antigravity automatically; Claude Code via `CLAUDE.md` (`@AGENTS.md`) |
| `CLAUDE.md` | One-line `@AGENTS.md` import so Claude Code shares the exact same rule file with zero drift. | Claude Code automatically |
| `.agents/skills/` | Procedures, as Agent Skills (`<name>/SKILL.md`, plus optional `scripts/`, `references/`, `assets/`), and `combatforge-knowledge`, a short index routing tasks to knowledge docs and `Doc/` contracts. `.claude/skills` is a directory junction to this folder so Claude Code discovers the same skills. | Codex, Antigravity, and Claude Code, auto-discovered (progressive disclosure) |
| `.agents/knowledge/` | Long-term project knowledge: system designs and standing rules (`project-rules.md`). Describes how things are now. | Agents, when a task touches the area |
| `.agents/plans/` | Plans, proposals, tickets, roadmaps and backlogs of unfinished work. Memory that carries work across sessions. | The agent picking up that work |
| `.agents/plans/archive/` | Done or superseded plans. History: why things are the way they are. | Only when the reasoning behind something is needed |
| `Doc/` | Committed design contracts for CombatForge (`Doc/*.md`). Read front matter/summary first before full content. | Agents whenever working on the covered subsystem |
| `.cache/<skill name>/` | Files a skill or script keeps between runs, one subfolder per skill. Git-ignored (`/.cache/` in `.gitignore`), safe to delete. Never use a system temp folder or Unreal's `Intermediate/`/`Saved/`. | The skill that owns the subfolder |

`.agents/knowledge/` and `.agents/skills/` are tracked in git so every developer and agent shares them; `.agents/plans/`, `.claude/`, and `.cache/` are gitignored and stay local to this machine.

## Finding things without reading them

- Don't open docs to learn what they are. One command shows every active plan's state: `grep -H -E '^(status|summary):' .agents/plans/*.md` and the same over `.agents/knowledge/*.md` for knowledge.
- File names are unique across `.agents`. A doc named in text (`project-rules.md`) is found with the glob `.agents/**/project-rules.md`; a skill named in text is `.agents/skills/<name>/SKILL.md`.
- Read a large doc by section: list its `## ` headings, then read only the section the task needs.
- Knowledge wins over the archive. An archived plan describes the code as it was when it closed.

## Front matter

Every file in `.agents/knowledge/` and `.agents/plans/` starts with (`.agents/skills/<name>/SKILL.md` instead follows the Agent Skills spec with `name` and `description`):

```yaml
---
title: Example Plan Title
type: plan          # knowledge | plan | backlog
status: in-progress # see below
created: 2026-12-21
updated: 2026-12-21
summary: One line - what it covers, and for knowledge, when to read it.
---
```

| `status` | Meaning |
|---|---|
| `living` | A knowledge doc, kept current |
| `planned` | Written, nothing built; may be waiting for answers or approval |
| `in-progress` | Being built |
| `awaiting-check` | Built and compiles; the user has not yet confirmed it in the editor or in play |
| `on-hold` | Stopped on purpose; the Status section says what it waits for |
| `done` | Built and confirmed by the user |
| `superseded` | Replaced; the Status section names what replaced it |
| `open` | A backlog with items left |

Keep `status` to one word from this table. The detail (which steps are done, what is left, what it waits for) goes in the doc's `## Status` section. Values are plain YAML: never put `: ` inside `title` or `summary` (use ` - `).

## Plans and tickets

**Save the plan first.** Before work bigger than a quick fix, write a plan in `.agents/plans/`. A roadmap ticket is a plan doc of its own whose summary names the roadmap.

**Shape:**

1. `## Status` at the top: where it stands and the next step. Rewrite it; don't append to it.
2. `## Sources`: design docs (`Doc/*.md`), reference repos, and chat decisions it rests on, cited by name and date.
3. `## Decisions`: numbered, dated, who decided. A later decision that reverses one says so.
4. `## Steps`: each ends with `-> verify:` and what proves it.
5. `## Log` at the bottom: dated lines, append only. Sessions rarely need to read it.

**Working a plan.** A session reads the Status and Decisions, then the first step not done. In the same change as the work: tick the step, rewrite Status, add a Log line, set `updated`.

**Only the user confirms.** Agents cannot judge combat feel or verify PIE visually on their own. A built step is `awaiting-check` until the user reports on its verify list; record their words and the date. Never mark a step confirmed on your own.

**One place for a plan's state.** A plan's state lives in its own doc. A roadmap or another doc points to it by name; where it must summarize, update it in the same change. Never copy a plan's state into an agent's private memory.

**Closing a plan:**

1. Set `status` to `done` or `superseded` and add a last Log line.
2. Copy whatever stays true (contracts, invariants, decisions that bind later work) into the matching knowledge doc or `Doc/*.md`.
3. Move work left over into a backlog or a new plan, so it is not lost in the archive.
4. Move the file to `.agents/plans/archive/`.
5. Update full paths to it across `Source`, `Plugins`, `Doc`, and `.agents`. Text that names a doc by bare file name needs no change.

## Knowledge docs

- A `living` doc is updated in the same change as the code it describes, with a dated line in its revision log if it has one.
- A procedure is a skill, not a knowledge doc: `.agents/skills/<name>/SKILL.md`, its `description` saying what it does and when to use it, its body the steps. Keep it short; every agent sees every skill's description each session. When a knowledge doc is added, removed or renamed, update the `combatforge-knowledge` skill index in the same change.
- Prefer several focused docs to one large one; past about 35 KB, split along `## ` sections while keeping an index doc mapping section numbers to topic docs.

## Private agent memory

Some tools keep a private memory (Claude Code's auto-memory, Cursor's memories). Other agents never see it. Anything the project needs - rules, decisions, procedures, plan state - goes in `AGENTS.md` or `.agents/`, never only in a tool's memory. A tool's memory holds only notes about that tool itself, such as its shell or permission quirks.

## Writing

- One line per paragraph; never hard-wrap prose. Tables, code and front matter keep their lines.
- Absolute dates (`2026-12-21`), never "yesterday" or "last week".
- Name a doc by its bare file name in text; use a full path only where a reader needs to open it from outside `.agents` (such as code comments).
