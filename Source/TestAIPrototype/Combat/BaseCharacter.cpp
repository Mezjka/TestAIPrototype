#include "Combat/BaseCharacter.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "Animation/AnimInstance.h"
#include "Combat/CombatAttributeSet.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayTagContainer.h"
#include "Squad/SquadManagerSubsystem.h"
#include "TimerManager.h"

ABaseCharacter::ABaseCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AttributeSet = CreateDefaultSubobject<UCombatAttributeSet>(TEXT("AttributeSet"));
}

UAbilitySystemComponent* ABaseCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ABaseCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
		GrantStartupAbilities();
	}

	if (bAutoRegisterInSquad)
	{
		if (USquadManagerSubsystem* SquadManager = GetWorld()->GetSubsystem<USquadManagerSubsystem>())
		{
			SquadManager->RegisterMember(this);
		}
	}
}

void ABaseCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DeathCleanupTimerHandle);

		if (bAutoRegisterInSquad && !bIsDead)
		{
			if (USquadManagerSubsystem* SquadManager = World->GetSubsystem<USquadManagerSubsystem>())
			{
				SquadManager->UnregisterMember(this);
			}
		}
	}

	Super::EndPlay(EndPlayReason);
}

void ABaseCharacter::GrantStartupAbilities()
{
	if (!AbilitySystemComponent || !HasAuthority())
	{
		return;
	}

	for (const TSubclassOf<UGameplayAbility>& AbilityClass : StartupAbilities)
	{
		if (AbilityClass)
		{
			AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(AbilityClass, 1, INDEX_NONE, this));
		}
	}
}

void ABaseCharacter::OnSquadAssignmentUpdated_Implementation(ESquadRole NewRole, FVector SlotLocation, AActor* TargetActor)
{
	if (bIsDead)
	{
		return;
	}

	CurrentSquadRole = NewRole;
	CurrentSlotLocation = SlotLocation;
	CurrentSquadTarget = TargetActor;
}

void ABaseCharacter::OnSquadAlertEntered_Implementation(AActor* TargetActor)
{
	if (bIsDead)
	{
		return;
	}

	CurrentSquadTarget = TargetActor;
}

void ABaseCharacter::OnSquadMemberDied_Implementation()
{
	HandleDeath();
}

void ABaseCharacter::HandleDeath()
{
	if (bIsDead)
	{
		return;
	}

	bIsDead = true;
	CurrentSquadRole = ESquadRole::None;
	CurrentSquadTarget = nullptr;

	if (UWorld* World = GetWorld())
	{
		if (USquadManagerSubsystem* SquadManager = World->GetSubsystem<USquadManagerSubsystem>())
		{
			SquadManager->UnregisterMember(this);
		}
	}

	if (AbilitySystemComponent)
	{
		const FGameplayTag DeadTag = FGameplayTag::RequestGameplayTag(FName("State.Dead"), false);
		if (DeadTag.IsValid())
		{
			AbilitySystemComponent->AddLooseGameplayTag(DeadTag);
		}
		AbilitySystemComponent->CancelAllAbilities();
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->DisableMovement();
	}

	if (UCapsuleComponent* Capsule = GetCapsuleComponent())
	{
		Capsule->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (DeathMontages.Num() > 0)
	{
		const int32 Index = FMath::RandRange(0, DeathMontages.Num() - 1);
		if (UAnimMontage* ChosenMontage = DeathMontages[Index])
		{
			PlayAnimMontage(ChosenMontage);
		}
	}

	if (DestroyAfterDeathDelay > 0.0f)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				DeathCleanupTimerHandle,
				this,
				&ABaseCharacter::FinishDeathCleanup,
				DestroyAfterDeathDelay,
				false
			);
		}
	}
}

void ABaseCharacter::FinishDeathCleanup()
{
	Destroy();
}
