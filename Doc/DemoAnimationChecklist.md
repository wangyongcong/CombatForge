# CombatForge demo animation checklist

Audit date 2026-12-24. Scope is a playable third-person duel with a twin-sword player and a humanoid opponent. I recommend a mirror opponent first, then a katana opponent for weapon contrast. The remaining sets are alternatives for the demo. Charge covers both holding a heavy attack and rushing into an attack.

**Start with SimpleDualSwordAnim for the whole character.** It supplies coherent candidates for nearly every basic action. Keep CombatMaster for extra attacks and other weapons. First test the missing reactions in the duel before buying another movement pack.

## What is actually available

[Sequence inventory](DemoAnimationInventory.csv) lists 2,532 sequence packages, with project-relative files, skeletons, durations, frames, source rates, root motion flags and additive types. Counts include alternative takes, full combos, individual strikes and in-place/root variants. They count files, not unique moves.

- CombatForge has 502 sequences under Content/CombatMasterAnimBundle/Animations. All 502 match C:/projects/02-ArtAssets/CombatMasterAnimBundle/Animations byte for byte. No second import needed.
- The 2026-12-25 cleanup retained MM_Jump, MM_Fall_Loop and MM_Land from the template for Robot 3. ForgeDemo includes eight UE5 katana sequences.
- All 205 gameplay sequences from C:/projects/Reference_Animations/Content/SimpleDualSwordAnim/Animations were retargeted to SK_Mannequin under /Game/ForgeDemo/DualSword on 2026-12-25. The inventory includes both the originals and the UE5 DualSword copies. The 28 rig poses were excluded. The showcase has five blend spaces and a weapon mesh, SM_DualSword.
- ForgeDemo/Robot3 contains the current katana demo. GM_RobotPlayground uses BP_RobotPlayer and BP_RobotPlayerController. ABP_RobotKatana combines armed locomotion with the three mannequin jump phases.
- GameAnimationSample adds 1,297 movement and interaction sequences. See the movement options below for specific clips and retargeters.

This is a package metadata and asset reference audit. A candidate means a matching asset exists. Missing means no clearly identified dedicated sequence in these libraries. Pose quality, travel, contact, loop seams, retargeting and game behavior still need playback checks.

## First playable character

Names in the reference column omit AS_DS_. Local twin names omit Anim_Tb_. F/B/L/R mean forward, back, left and right. Use the same reaction set for both fighters initially.

| Required action | CombatForge today | Reference candidates and remaining work |
|---|---|---|
| Relaxed idle, walk, jog, jump without weapons | Retargeted sample locomotion and mannequin jump phases | Use local set while sheathed. Check hands and sword attachments. |
| Draw, ready idle, sheathe | Idle only in local twins | Equip, Idle, Unequip. Check both hand and sheath transfers. |
| Combat walk and jog, start and stop | Run_Front only | Walk and Jog each have F/B/L/R/BL/BR with starts and stops. Use BS_DS_Jog_Forward/Backward and their stop variants as references. Test forward diagonals by blending. |
| Sprint, brake, turn | Forward run | Run_01_Start, Run_02_Start, Run, Run_Stop, Turn-In-Place L/R 90° and 180°. Test moving reversals separately. |
| Jump, fall, land standing or moving | Jump_High plus mannequin jump phases | Jump_In-Place_Start, Loop or 02_Loop, End, Jump_In-Move F/B/L/R and six Jump_Land-To-Jog clips. Test stepping off a ledge and long falls. |
| Short evasive step | Evade | Eight Dodge clips including B and four 45° variants. Check travel relative to lock-on. |
| Long roll and recovery | No named roll | Nine Roll clips. BS_DS_Roll references F/L/R/BL/BR. Test straight back and diagonals before adding directions. |
| Light chain | Attack_Slash1–10, Attack_Stab1–3, Attack_Combo1 | Start with Attack_A_01 → 02 → 03_A → 04_A as referenced by the showcase. Check return to idle after every hit and interruption into dodge. |
| Tap heavy and alternate chains | Select a stronger slash or stab | Audition Attack_B, C and D chains, four strikes each. Select a readable single heavy and follow-up. No explicitly named twin tap-heavy. |
| Hold heavy, release, abort | No dedicated twin charge | Showcase references Charge_Attack_Start → Loop → A. Also inspect End, B_Start/Loop/End and C. Confirm release versus recovery and test cancel back to idle. |
| Running strike or gap closer | No dedicated twin running attack | Run-To-Attack_A/B. Check stopping distance at close and long range. |
| Jump strike, launcher, aerial chain, plunge | Attack_Jump1–3 | Attack-To-Air, Air_Attack_01–04, Plunge_Attack_A/B each with start, loop and end. Start with one jump strike. |
| Raise, hold and lower guard | One Block clip | Guard_Start, Guard_Loop, Guard_End. |
| Move and turn while blocking | No dedicated twin set | Guard_Walk and Guard_Jog each have six directions with starts and stops, plus Guard_Turn. |
| Block light/heavy, break posture | No dedicated twin impacts | Guard_Hit_Light, Heavy and Break. Check break recovery and vulnerability pose. |
| Timed parry and punish | No named twin parry | Parry_01–03. Preview which role each depicts. Try a short stab for the counter. Check attacker recoil separately. |
| Light hurt, heavy stagger, recovery | Hit_Small_Front/Back and Hit_Big_Back | Hurt_Light F/B/L/R, Hurt_Heavy F/B with loops and Hurt-To-Idle F/B, Hurt_Var_01–04. |
| Launch, air hit, fall, floor and rise | PowerfulSword has Standup_RM on another skeleton | Hurt_In_Air_Start/Loop/End and Hurt_Knockdown_01/02. Inspect final poses before allowing repeatable knockdowns. |
| Defeat and finishing blow | One-handed execution pair | Die_01–04. For finishers test matching Execution_A/B/C with Target_A/B/C for spacing and synchronization. |

Optional showcase extras include five double jumps, Buff, Heal_01/02, PickUp_01/02 and Sit_Start/Loop/End. These can wait until the duel works.

## GameAnimationSample movement options

CombatForge now includes 312 retargeted sequences under Content/Characters/Mannequins/Anims/Locomotion. These UE5 copies retain the source names and root motion settings. The inventory counts both the originals and the copies. Sample notify tracks were removed, so gameplay and sound events need local authoring.

The local UE 5.7 sample at C:/projects/GameAnimationSample contains 1,503 AnimSequence packages. The inventory adds 1,297 movement and interaction clips on SK_UEFN_Mannequin. Excluded 129 sequences on other skeletons, 42 aim offsets, 34 pose assets stored as sequences and one curve container. Of the included clips, 1,283 have root motion enabled.

I found 154 Pose Search databases and 75 montages separately. The last CSV column counts databases containing the clip's exact package path. There are 1,080 clips with at least one such reference. Zero means no direct path found, and blank means outside this sample. These are individual animation sequences, so we can test them in a blend space, state or montage without adopting the sample's motion matching system.

| Sample folders | Clips | Demo use |
|---|---:|---|
| Walk / Run / Sprint | 348 / 346 / 58 | Free locomotion, direction changes, gait transitions and braking |
| Idle / Crouch | 44 / 215 | Relaxed idles, turns, stance changes and low movement |
| Jump | 142 | Light and heavy landings into stand, walk or run, plus forward landing rolls and stumbles |
| Slide / Avoidance | 40 / 12 | Optional slides and avoidance steps. Check posture before using as evasion. |
| Cliff / Hurdle / Mantle / Vault / Climb | 2 / 32 / 20 / 12 / 12 | Optional traversal for the demo arena |
| Bench | 14 | Optional interactions outside combat |

**First clips to preview** (all names below omit M_Neutral_). Test the matching right-foot takes as well. Keep SimpleDualSwordAnim for armed upper-body poses. Use the sample for unarmed movement first, then test lower-body blending under guard.

| Need | Sample sequences | Decision |
|---|---|---|
| Forward diagonals | Walk_Loop_FL, Walk_Loop_FR, Run_Loop_FL, Run_Loop_FR | Available for free movement. Check stride and grip when armed. |
| Pivot and sprint reversal | Run_Pivot_F_B_Lfoot, Sprint_Turn_L_180_Lfoot, Sprint_Turn_R_180_Lfoot | Test both left and right turns at speed. |
| Sprint braking | Sprint_Stop_F_Lfoot, Sprint_Stop_FL_Lfoot | Check stopping distance before requesting a dedicated skid. |
| Hard landing | Jump_F_Land_Stand_Heavy_Lfoot, Jump_F_Land_Run_Heavy_Lfoot | Test a stationary recovery and a continued run after impact. |
| Landing recovery | Jump_F_Land_Roll_Lfoot, Jump_F_Land_Stumble_Lfoot | Forward landing options only. Keep the twin-sword roll for grounded evasions. |

The sample includes RTG_UEFN_to_UE4_Mannequin and RTG_UEFN_to_UE5_Mannequin. Check the target mesh and chain mappings against the actual CombatForge skeleton. Preview root travel, planted feet and sword clearance before migrating a full set. For direct playback, start with loops, starts, stops and turns. Inspect longer Box, Diamond and Hourglass recordings for usable segments before treating them as single actions.

## Gaps after reviewing all libraries

| Priority | Missing or uncertain animation | How to decide whether to add it |
|---|---|---|
| First duel | Attacker bounce on block and left/right deflection on successful parry | Test the three parries and hurt variants from both roles. Add short weapon recoils where the attacking blade would continue through the defender. |
| First duel | Dedicated tap-heavy, charge abort and parry counter | Try a B-chain opener, a blend out of the hold and a fast stab. Add only transitions that visibly snap or lack a distinct silhouette. |
| First duel | Straight-back roll and weapon-specific forward diagonals under guard | Test the blend spaces at 180° and ±45° while locked on. Dodge_B covers a backstep. Try the sample diagonal loops under guard before commissioning new clips. |
| Before enabling knockdown | Prone/supine floor idle and matching get-ups | Knockdown clips last 0.40 and 1.25 seconds. Hurt-To-Idle imports are heavy-hit endings. Check if either knockdown already rises, then adapt the PowerfulSword stand-up or author matching rises. |
| Expanded movement | Dedicated skid, roll-to-attack and side-heavy hurt | Test sample sprint stops, combo openers and hurt variants first. Add only for supported actions. |
| Blade contact showcase | Paired clash entry, sustained bind, win/lose separation, directional recoil and posture-broken vulnerable loop | Verify both blade paths at contact. Execution pairs cover finishers only. Add matched poses for sustained contact. |
| Hand-to-hand showcase | Grab/escape, throw and victim, limb parry and counters | Add paired actions only if grappling is in scope. The hand-to-hand pack concentrates on strikes. |

## Weapon movesets in CombatForge

Each additional playable weapon needs the movement, evasion, defense, attack and reaction rows above. Reuse compatible lower-body motion and generic reactions after checking grip and stance. For an AI opponent, start with ready idle, closing and circling, a readable opener, short chain, committed heavy, block, recoil, stagger and death. Disable unsupported moves until their presentation is ready.

| Family and local sequence counts | Moves to assemble | Main weapon-specific gaps |
|---|---|---|
| TwinSwordAnims 25 | 17 attacks including 10 slashes, 3 stabs, 3 jump attacks and 1 combo. Supplement the reference set selectively. | Local movement and defense are sparse. Use the first-duel checks above. |
| KatanaAnims 30, DynamicKatanaAnims 53, V2 63, V3 36 | Start with V3 intro, idle, eight-way walk/run, five chains and hits. V2 adds death and in-place options. Original Katana supplies block, dodge, evade, kicks, thrust and jump attacks. Dynamic V1 adds four chains. | Moving guard, block impacts, parry pair, staged charge, roll, draw/sheathe and rise. Verify stance across versions. |
| DynamicSwordAndShield 74, V2 72, V3 38 | V1 combat idle, block, lower shield, kicks, stabs and six combos. V2 guarded movement, turns, block hit and combos. V3 walk/run, evasions, dodge attack, buff and death. | Guard break, shield bash candidate, perfect-block response, charge, roll and jump. Check shield orientation between versions. |
| HandsomeSwordCombatAnims 25, HandsomeSwordAnimsV2 26 | V1 ready poses, walks, slashes, thrusts and jumping strikes. V2 forward run, four combos, HeavyAttack, back evade and execution/victim pair. | Guard suite, lateral evasion, roll, staged charge, full directional run and death. |
| PowerfulSwordAnims 35 | Idle, eight-way walks/runs, normal attack, three chains, three frontal hit strengths and stand-up. | Guard, parry, dodge, roll, charge, jump, rear/side hurt and death. Confirm grip before assigning a weapon class. |
| DynamicHandtoHandAnims 25 | Idle, three common attacks and five chains. Try the retargeted neutral movement set. | Fighting footwork, high/low defense, slips, recoil, throws and victim reactions. |

## Integration checks

1. Choose one target skeleton for both fighters. Robot 3 shares UE5 mannequin animations through skeleton compatibility. The reference and local mannequin use different SK_Mannequin package paths. The bundle has 12 skeleton assets. Check compatibility or retarget a small sample before bulk migration.
2. Preview idle, walk, a roll, charge release, guard impact and parry on the target with both weapons attached. Check feet, wrist alignment, blade clearance and root displacement.
3. All 502 bundle sequences have bEnableRootMotion false, including RM-labelled files. In the reference set 29 of 205 have it enabled, including all rolls and dodges. Inspect actual root tracks and choose one movement driver per action to avoid double displacement.
4. Test both roles at close and maximum reach. Verify attack contact, chain and cancel frames, dodge invulnerability, guard timing, hit recovery and death. Keep gameplay timing in CombatForge and use the showcase Blueprint as a playback reference.
