#include "Common/CombatForgeGameplayTags.h"

namespace CombatForgeTags
{
	UE_DEFINE_GAMEPLAY_TAG(CombatForge, "CombatForge");

	// input tags
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Input_Move, "CombatForge.Input.Move");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Input_Look, "CombatForge.Input.Look");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Input_Walk, "CombatForge.Input.Walk");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Input_Sprint, "CombatForge.Input.Sprint");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Input_Crouch, "CombatForge.Input.Crouch");

	// source tags
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Source_AnimNotify, "CombatForge.Source.AnimNotify");

	// cooldown tags
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Cooldown_Global, "CombatForge.Cooldown.Global");

	// event tags
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Move, "CombatForge.Event.Move");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_MoveStarted, "CombatForge.Event.MoveStarted");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_MoveStopped, "CombatForge.Event.MoveStopped");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Look, "CombatForge.Event.Look");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_LookStarted, "CombatForge.Event.LookStarted");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_LookStopped, "CombatForge.Event.LookStopped");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_SprintStarted, "CombatForge.Event.SprintStarted");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_SprintStopped, "CombatForge.Event.SprintStopped");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Roll, "CombatForge.Event.Roll");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_RollStopped, "CombatForge.Event.RollStopped");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_AbilityStarted, "CombatForge.Event.AbilityStarted");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_AbilityStopped, "CombatForge.Event.AbilityStopped");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_MontageEnded, "CombatForge.Event.MontageEnded");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Jump, "CombatForge.Event.Jump");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Launched, "CombatForge.Event.Launched");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Fall, "CombatForge.Event.Fall");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Landed, "CombatForge.Event.Landed");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Crouch, "CombatForge.Event.Crouch");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_ActionStarted, "CombatForge.Event.ActionStarted");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_ActionStopped, "CombatForge.Event.ActionStopped");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_LightAttack, "CombatForge.Event.LightAttack");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_HeavyAttack, "CombatForge.Event.HeavyAttack");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_SpecialAttack, "CombatForge.Event.SpecialAttack");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Hit, "CombatForge.Event.Hit");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_EquipWeapon, "CombatForge.Event.EquipWeapon");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_UnequipWeapon, "CombatForge.Event.UnequipWeapon");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_WeaponDrawn, "CombatForge.Event.WeaponDrawn");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_WeaponHolstered, "CombatForge.Event.WeaponHolstered");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_ItemSelected, "CombatForge.Event.ItemSelected");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_StopGroundMove, "CombatForge.Event.StopGroundMove");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_TargetUpdated, "CombatForge.Event.TargetUpdated");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_TargetKilled, "CombatForge.Event.TargetKilled");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_LockOn, "CombatForge.Event.LockOn");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_ChargeStarted, "CombatForge.Event.ChargeStarted");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_ChargeStopped, "CombatForge.Event.ChargeStopped");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_GuardStarted, "CombatForge.Event.GuardStarted");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_GuardStopped, "CombatForge.Event.GuardStopped");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Guarded, "CombatForge.Event.Guarded");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_GuardBreak, "CombatForge.Event.GuardBreak");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Parry, "CombatForge.Event.Parry");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Parried, "CombatForge.Event.Parried");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_PostureBroken, "CombatForge.Event.PostureBroken");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Grab, "CombatForge.Event.Grab");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Grabbed, "CombatForge.Event.Grabbed");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_GrabHit, "CombatForge.Event.GrabHit");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_ImpactVisuals, "CombatForge.Event.ImpactVisuals");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Throw, "CombatForge.Event.Throw");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Thrown, "CombatForge.Event.Thrown");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Knockdown, "CombatForge.Event.Knockdown");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Event_Backstab, "CombatForge.Event.Backstab");

	// trace tags
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_Trace_Parryable, "CombatForge.Trace.Parryable");

	// state tags
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_Idle, "CombatForge.State.Idle");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_Walk, "CombatForge.State.Walk");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_Run, "CombatForge.State.Run");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_Sprint, "CombatForge.State.Sprint");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_Roll, "CombatForge.State.Roll");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_Jump, "CombatForge.State.Jump");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_Fall, "CombatForge.State.Fall");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_Landed, "CombatForge.State.Landed");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_Crouch, "CombatForge.State.Crouch");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_Stagger, "CombatForge.State.Stagger");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_LightAttack, "CombatForge.State.LightAttack");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_HeavyAttack, "CombatForge.State.HeavyAttack");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_JumpLightAttack, "CombatForge.State.JumpLightAttack");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_JumpHeavyAttack, "CombatForge.State.JumpHeavyAttack");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_EquipWeapon, "CombatForge.State.EquipWeapon");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_UnequipWeapon, "CombatForge.State.UnequipWeapon");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_ChargeAttack, "CombatForge.State.ChargeAttack");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_SprintAttack, "CombatForge.State.SprintAttack");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_Guard, "CombatForge.State.Guard");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_GuardBreak, "CombatForge.State.GuardBreak");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_Grabbed, "CombatForge.State.Grabbed");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_PostureBroken, "CombatForge.State.PostureBroken");

	// animation window tags
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_InputWindow, "CombatForge.State.InputWindow");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_TransitionWindow, "CombatForge.State.TransitionWindow");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_HyperArmor, "CombatForge.State.HyperArmor");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_Invulnerable, "CombatForge.State.Invulnerable");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_ParryWindow, "CombatForge.State.ParryWindow");
	UE_DEFINE_GAMEPLAY_TAG(CombatForge_State_PerfectParryWindow, "CombatForge.State.PerfectParryWindow");
}
