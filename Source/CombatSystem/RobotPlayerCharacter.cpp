#include "RobotPlayerCharacter.h"
#include "AbilitySystemComponent.h"
#include "Ability/CombatForgeAttributeSet.h"
#include "RobotActionAbility.h"
#include "Camera/CameraComponent.h"
#include "Components/StateTreeComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Input/CombatForgeActionInput.h"
#include "StateTree.h"

ARobotPlayerCharacter::ARobotPlayerCharacter()
{
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->MaxWalkSpeed = 360.f;
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	GetCharacterMovement()->SetCrouchedHalfHeight(50.0f);
	GetCharacterMovement()->JumpZVelocity = 600.f;
	GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -88), FRotator(0, -90, 0));

	USpringArmComponent* Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
	Arm->SetupAttachment(GetRootComponent());
	Arm->TargetArmLength = 360.f;
	Arm->TargetOffset.Z = 65.f;
	Arm->bUsePawnControlRotation = true;
	CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"))->SetupAttachment(Arm, USpringArmComponent::SocketName);

	Katana = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Katana"));
	Katana->SetupAttachment(GetMesh(), TEXT("hand_r"));
	Katana->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ActionsInput = CreateDefaultSubobject<UCombatForgeActionInput>(TEXT("ActionInput"));
	GetAttributeSet()->InitWalkSpeed(GetCharacterMovement()->MaxWalkSpeed);
	Decisions = CreateDefaultSubobject<UStateTreeComponent>(TEXT("Decisions"));
	Decisions->SetStartLogicAutomatically(false);
}

void ARobotPlayerCharacter::NotifyControllerChanged()
{
	ActionsInput->RemoveTickPrerequisiteActor(PreviousController);
	ActionsInput->AddTickPrerequisiteActor(GetController());
	Super::NotifyControllerChanged();
}

void ARobotPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	ActionsInput->InputDirectionBindings = Axes;
	ActionsInput->InputActionBindings = Buttons;
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	bStateTreeDrivesMovementInput = ActionsInput->HasMovementAxis();
}

void ARobotPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	ActionHandle = GetAbilitySystemComponent()->GiveAbility(FGameplayAbilitySpec(URobotActionAbility::StaticClass()));
	Decisions->AddTickPrerequisiteComponent(ActionsInput);
	GetCharacterMovement()->AddTickPrerequisiteComponent(Decisions);
	Decisions->SetStateTree(PlayerTree);
	Decisions->StartLogic();
}
