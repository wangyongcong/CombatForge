---
id: combat_system_framework
title: CombatForge Gameplay Framework
domain: combat
status: baseline
owner: gameplay-engineering
last_updated: 2026-12-29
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

Each handler registration owns an immutable copy of the authored struct and returns a unique handle. The task keeps its handles and unregisters them from the original character state on exit. Each dispatch snapshots the matching handles in priority order. Removing a handler before its turn skips it, and removing the current handler lets its callback finish and report consumption. New registrations are eligible from the next dispatch, including a nested event. Reset invalidates all outstanding handles.

For example, a roll press emits `CombatForge.Event.Roll`. An eligible state can map the event to a granted roll ability. If GAS accepts activation, Resolve Input Ability consumes the press and requests the configured transition. Ability lifecycle events let the tree advance. Movement and shared state provide the animation facts.

Pending input and accepted combo input have distinct lifetimes. Shawarma's buffered handler accepts a tag during the input window and places it in the shared character's FIFO. During the transition window, Attack drains accepted tags until a mapped chain ability starts or the queue empties. Event Ability requests activation immediately and clears the combo queue on success. Entering Fall does not retry earlier commands or activate abilities.

## Target sensing

The sensor lists each target once in lexical actor-name order, using the full path to break equal names across levels. An overlap ending removes a target only when UE reports no remaining body on that actor overlapping the sensor. Destruction and sensor shutdown clear the corresponding entries immediately.

## Ability spawning

`UCombatForgeMeleeAbility` and `UCombatForgeSummonAbility` inherit `UCombatForgeSpawnerAbility`. A montage gameplay event matching `SpawnGameplayEventTag` starts a fresh copy of each Melee spawner. Summon listens for `SummonGameplayEventTag` and accepts only the first event unless `bSummonOnEveryEvent` is enabled. Without a montage, Summon starts immediately.

Copies have independent timers and caps. Actors implementing `ICombatForgeSummonedEntityInterface` receive `OnSummoned` with a zero-based index shared across all copies in the activation. Ending the ability, losing its avatar or ending play on its character stops the listener and runtime copies. Timed spawners release their timers and actor destruction callbacks. Melee leaves its projectiles alive. Summon applies its configured end action once, either at hold completion or during cleanup.

`UCombatForgeGameplayAbility` keeps a weak reference to the character that started each activation so cleanup removes state tags from that character even if GAS has cleared or replaced its avatar.

The native ending callback runs only for an activation that reached the native start callback. Summon skips destroyed actors during cleanup. If an instant depleted recovery effect restores a resource above zero but below its maximum, normal recovery takes over after its configured delay.

## Animation windows

Movement Mode applies its authored end mode only while the movement component still reports the authored begin mode. A later change to a different mode takes precedence. Apply Effect removes one stack from the GAS handle returned for that mesh and notify instance. A branching point uses the montage instance ID.

## Hitstop and slow motion

Actor and global requests each return a handle scoped to the receiving component or subsystem. Cancel releases just that handle. Clear releases all requests in that scope. Higher priority wins, then the lower time scale. Overridden requests keep their original deadlines. Visual freeze overlays actor slowdown. The combined global and actor scale has a floor of 0.001 for CombatForge requests.

Slowdown, freeze and shake durations use the world's unpaused, undilated simulation time. Input windows still follow character time.

## Ground locomotion

Use `/CombatForge/StateTree/ST_GroundLocomotion` as a starting tree on `ACombatForgePlayerCharacter` with a `UCombatForgeActionInput` component. Bind 2D actions in Input Direction Bindings using `CombatForge.Event.Move` and `CombatForge.Event.Look`. These tags select the sampled axes. Remove the old Move, Move Stop, Look and Look Stop handlers when migrating a tree. Discrete actions still use pending commands and events.

Enhanced Input updates each axis on Triggered and clears it on Completed or Canceled. The input component publishes the current values to `CharacterState` before the tree ticks. Movement intent follows controller yaw even when the stick stays still. Controller loss clears both axes and held locomotion requests. `bHasMovementInput` indicates intent even while movement is disallowed, and Character Movement supplies actual velocity.

The Grounded parent runs Look. On entry the tree selects Move if `CharacterState.bHasMovementInput` is true and otherwise falls back to Idle. On Tick transitions check the same flag in both directions. Only Move runs Ground Move, which applies `AddMovementInput` with the authored input multiplier `SpeedScaled`. Returning to Grounded with a held direction requires no new press. When integrating into a larger tree, keep jump and combat transitions in the owning tree and allow only one active task to apply a given axis.

Enable Gait Settings on the character to opt into walk and sprint. With a sampled Move axis, bind held buttons in Input Action Bindings to `CombatForge.Input.Walk`, `CombatForge.Input.Sprint` and `CombatForge.Input.Crouch`. These update requests without entering the combat command queue. Walk takes precedence over sprint. Run is the default. AI tasks can supply the same `RequestedGait` and world movement intent without an input component.

Ground Move checks the forward input threshold against controller yaw and applies the accepted gait. Only approved sprint normalizes the applied vector. The sampled vector retains its magnitude. No movement, strafe, crouch and a pending crouch prevent sprint. GAS Walk Speed supplies the run speed in cm/s. Its current-to-base ratio scales walk and sprint, and slows reduce the strafe and crouch caps. Unconfigured characters retain the original Walk Speed and strafe rules.

Enable crouching on Character Movement and set its crouched half-height. The owning tree handles the held request or runs Crouch for a stance state. Both request a capsule change. If a ceiling blocks standing, Character Movement retries and the snapshot retains the actual stance. After movement, `UpdateAnimState` copies world velocity and acceleration, local forward/right velocity, facing yaw, ground state, approved gait and actual crouch. `HorizontalSpeed` remains normalized, while `PlanarSpeedCmPerSecond` preserves physical speed.

## Jump and air steering

The owning StateTree selects Jump, Fall and landing transitions. Jump and Fall each read the current movement intent on every active tick. Run only one steering task at a time. A regular Jump calls `ACharacter::Jump()` and leaves movement mode changes to Character Movement.

For a root-motion jump, Jump saves the current movement mode and switches to Flying so the animation can move vertically. Give the tree an exit such as `CombatForge.Event.MontageEnded`. Flying counts as airborne, so waiting only for Landed can leave Jump active indefinitely.

If the character is still Flying on exit, Jump restores the saved mode and custom submode. For a jump from standard walking, Character Movement checks for ground and falls with the current vertical speed if there is no floor. If a notify or another system has already changed the mode, Jump leaves that mode intact.

## AI flow

For an enemy tree using tasks that require `UCombatForgeEnemyState`, configure that class as the schema's character state and use a pawn with the matching shared state. Evaluate Target updates tactical facts. The tree can approach, circle or retreat, then use Try Use Ability to evaluate a Chooser against those facts. An optional activation gate can delay commitment. GAS executes the selected ability and the tree responds to its events. The imported weighted selection still uses random draws, so deterministic replay of AI choices remains open.

Maintain Target Range uses the horizontal distance to the locked target. It retreats toward the near edge using the backward settings, approaches the far edge using the forward settings and stops inside the band, including both edges. Zero acceleration applies the configured input scale immediately, subject to the speed cap. Navigation projection and path acceptance still affect the final position.

Hysteresis Float Range enters at `[EnterMin, EnterMax]`. Once inside, it stays inside until the value goes beyond either bound by more than `HysteresisWidth`. Each condition remembers its own last result for the current tree execution. Inversion applies only to the returned result. Separate conditions on different transitions have independent histories.

AI Patrol starts the controller's spline mover on entry. The controller ticks the mover. Patrol releases it on exit if the controller is still valid.

## Tags and integration differences

- Treat an input request or `CombatForge.Event.*` notification as a signal. Use `CombatForge.State.*` for active facts and windows. Keep ability, cooldown and effect tags distinct. The port retains counted character state tags alongside ASC tags.
- Bind each axis once. Robot 3 uses `ST_RobotPlayer` with sampled Move and Look. Its action task applies Look and shared Ground Move once before Character Movement, including held steering through Jump and attacks. Keep direct axis bindings off.
- Hit, guard and guard break use the equipment owner's `EquippedWeapon` gameplay tag. Guard break selects the broken guard reaction through a Chooser. No Shawarma inventory or weapon montage base is required. Target tracing uses the controller viewpoint or the actor transform.
- A custom movement component and a custom animation instance remain optional extensions. GAS tag consolidation, combo changes and AI hardening belong to the subsequent refactor.

## Robot 3 controls

`IMC_RobotPlayer` uses run as the default gait. Hold sprint while moving forward.

Press evade without movement to backflip away from the character's facing. Hold back to backflip toward the camera. All other directions, including diagonals, roll along the movement input. Robot 3's StateTree uses the camera-relative movement sample when it accepts the press. The rear sector extends 22.5 degrees to either side of straight back. The selected animation supplies the displacement.

| Action | Keyboard and mouse | Xbox | PlayStation |
| --- | --- | --- | --- |
| Move | WASD | Left stick | Left stick |
| Camera | Mouse or arrow keys | Right stick | Right stick |
| Walk (hold) | Left Alt | LT | L2 |
| Sprint (hold) | Left Shift | RB | R1 |
| Crouch (hold) | C | Left stick click | L3 |
| Jump | Space | A | Cross |
| Evade | Left Ctrl | B | Circle |
| Light attack | Left mouse | X | Square |
| Heavy attack | R | Y | Triangle |
| Guard (hold) | Right mouse | LB | L1 |

## Verification

Use the input timeline and verbose pending-input logs to distinguish recognition, expiry and eviction. Inspect the active StateTree state, handler tags, character windows and GAS activation result when a command fails. The `CombatForge.*` automation suite covers input, StateTree event consumption, ability selection and combat primitives. Verify authored transitions, montage timing and gameplay feel in PIE.
