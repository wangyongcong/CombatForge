---
id: combat_system_framework
title: CombatForge Gameplay Framework
domain: combat
status: baseline
owner: gameplay-engineering
last_updated: 2026-12-25
summary: Ownership and runtime flow for the UE 5.9 port of Shawarma's reusable player and AI combat systems.
---

# CombatForge Gameplay Framework

## Ownership

The CombatForge plugin supplies reusable C++ mechanics. Games supply input mappings, abilities, Choosers, animations and authored StateTrees. Game-specific rules and assets live in the game module or project content.

| Owner | Responsibility |
| --- | --- |
| Enhanced Input and `UCombatForgeInputComponent` | Interpret physical input and keep pending commands in emission order. |
| StateTree | Choose legal states and transitions for players and AI. Tasks request movement, ability activation and other gameplay actions. |
| `ACombatForgeCharacter` | Own the ability system component (ASC), attributes and shared `UCombatForgeCharacterState`. Character Movement supplies physical facts such as velocity and falling. |
| Gameplay Ability System (GAS) | Grant and execute abilities, enforce costs and cooldowns, apply effects and emit cues. |
| Animation | Read the approved state snapshot through `UpdateAnimState`. Montage notifies signal events and windows. The animation graph has no authority over legality or transitions. |

`ACombatForgeController` is the existing abstract player controller. The port also supplies `ACombatForgePlayerController` for Enhanced Input mapping contexts. `ACombatForgePlayerCharacter` owns a `UCombatForgeCharacterStateTree`. `ACombatForgeAIController` owns a `UCombatForgeCharacterAIStateTree` that its possessed `ACombatForgeAICharacter` can access. Both schemas expose the character and its shared state. The AI schema also exposes the controller.

## Player input and events

Use one input component per character. `UCombatForgeActionInput` maps action edges directly to tags. The optional `UCombatForgeCommandInput` matches authored MUGEN-style sequences. Both implementations keep a bounded list of commands with an event tag, input ID, issue frame and lifetime. Expiry uses fixed steps in the owning character's dilated time. Several matches can describe one physical press.

A running player tree receives each new command as a StateTree event with its input record as payload. Active tasks register handlers in shared state on entry and unregister them on exit. Process Event dispatches by tag to registered handlers. Resolve Input Ability tries the authored ability tags in order. Both tasks check that the command is still pending. Consumption removes every reading of that press. A rejected command stays pending until consumed, cleared, displaced or expired. The bridge does not automatically resend it when a window opens. Direct StateTree event transitions bypass these task checks.

For example, a roll press emits `CombatForge.Event.Roll`. An eligible state can map the event to a granted roll ability. If GAS accepts activation, Resolve Input Ability consumes the press and requests the configured transition. Ability lifecycle events let the tree advance. Movement and shared state provide the animation facts.

Pending input and accepted combo input have distinct lifetimes. Shawarma's buffered handler accepts a tag during the input window and places it in the shared character's FIFO. During the transition window, Attack drains accepted tags until a mapped chain ability starts or the queue empties. An ability handler can also defer activation until Fall. Reworking these rules and retrying early commands are deferred until baseline verification.

## AI flow

For an enemy tree using tasks that require `UCombatForgeEnemyState`, configure that class as the schema's character state and use a pawn with the matching shared state. Evaluate Target updates tactical facts. The tree can approach, circle or retreat, then use Try Use Ability to evaluate a Chooser against those facts. An optional activation gate can delay commitment. GAS executes the selected ability and the tree responds to its events. The imported weighted selection still uses random draws, so deterministic replay of AI choices remains open.

## Tags and integration differences

- Treat an input request or `CombatForge.Event.*` notification as a signal. Use `CombatForge.State.*` for active facts and windows. Keep ability, cooldown and effect tags distinct. The port retains counted character state tags alongside ASC tags.
- Bind each movement or look axis once. `CombatForge.Input.Move` and `CombatForge.Input.Look` use direct action input. On the reusable player, `CombatForge.Event.Move` and `CombatForge.Event.Look` route 2D values and stop events through the tree. The Robot 3 sandbox retains its own tree and input consumption.
- Hit, guard and guard break use the equipment owner's `EquippedWeapon` gameplay tag. Guard break selects the broken guard reaction through a Chooser. No Shawarma inventory or weapon montage base is required. Target tracing uses the controller viewpoint or the actor transform.
- A custom movement component and a custom animation instance remain optional extensions. GAS tag consolidation, combo changes and AI hardening belong to the subsequent refactor.

## Verification

Use the input timeline and verbose pending-input logs to distinguish recognition, expiry and eviction. Inspect the active StateTree state, handler tags, character windows and GAS activation result when a command fails. The `CombatForge.*` automation suite covers input, StateTree event consumption, ability selection and combat primitives. Verify authored transitions, montage timing and gameplay feel in PIE.
