#include "Combat/BaseCharacter.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "Animation/AnimInstance.h"
#include "Combat/CombatAttributeSet.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameplayTagContainer.h"
#include "PhysicsEngine/PhysicalAnimationComponent.h"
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
		World->GetTimerManager().ClearTimer(RagdollTimerHandle);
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

void ABaseCharacter::DisablePhysicalAnimationForDeath()
{
	if (UPhysicalAnimationComponent* PhysAnimComp = FindComponentByClass<UPhysicalAnimationComponent>())
	{
		// Обнуляем привязку к мешу, чтобы компонент больше не тянул кости обратно к анимации
		PhysAnimComp->SetSkeletalMeshComponent(nullptr);
		PhysAnimComp->Deactivate();
	}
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
		World->GetTimerManager().ClearTimer(RagdollTimerHandle);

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

	DisablePhysicalAnimationForDeath();

	float RagdollDelay = RagdollFallbackDelay;

	if (bPlayDeathMontageBeforeRagdoll && DeathMontages.Num() > 0)
	{
		const int32 Index = FMath::RandRange(0, DeathMontages.Num() - 1);
		if (UAnimMontage* ChosenMontage = DeathMontages[Index])
		{
			const float PlayLength = PlayAnimMontage(ChosenMontage);
			if (PlayLength > 0.0f)
			{
				RagdollDelay = FMath::Max(0.05f, PlayLength - 0.05f);
			}
		}
	}
	else if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		if (UAnimInstance* AnimInst = MeshComp->GetAnimInstance())
		{
			AnimInst->Montage_Stop(0.05f);
		}
	}

	if (UWorld* World = GetWorld())
	{
		if (RagdollDelay > 0.0f)
		{
			World->GetTimerManager().SetTimer(
				RagdollTimerHandle,
				this,
				&ABaseCharacter::EnableRagdoll,
				RagdollDelay,
				false
			);
		}
		else
		{
			EnableRagdoll();
		}

		if (DestroyAfterDeathDelay > 0.0f)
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

void ABaseCharacter::EnableRagdoll()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp)
	{
		return;
	}

	DisablePhysicalAnimationForDeath();

	if (UAnimInstance* AnimInst = MeshComp->GetAnimInstance())
	{
		AnimInst->StopAllMontages(0.0f);
	}

	// Отвязываем меш от капсулы до включения физики, чтобы он не «тянулся» за старым оффсетом
	MeshComp->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
	MeshComp->SetCollisionProfileName(RagdollCollisionProfileName);
	MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	MeshComp->SetAllBodiesSimulatePhysics(true);
	MeshComp->SetSimulatePhysics(true);
	MeshComp->WakeAllRigidBodies();
}

void ABaseCharacter::FinishDeathCleanup()
{
	Destroy();
}

void ABaseCharacter::PlayDirectionalHitReact(const FVector& HitOrigin)
{
	if (bIsDead)
	{
		return;
	}

	const FVector ToAttacker = (HitOrigin - GetActorLocation()).GetSafeNormal2D();
	if (ToAttacker.IsNearlyZero())
	{
		if (HitReactFwdMontage)
		{
			PlayAnimMontage(HitReactFwdMontage);
		}
		return;
	}

	const float ForwardDot = FVector::DotProduct(GetActorForwardVector().GetSafeNormal2D(), ToAttacker);
	const float RightDot = FVector::DotProduct(GetActorRightVector().GetSafeNormal2D(), ToAttacker);

	UAnimMontage* ChosenMontage = nullptr;

	if (FMath::Abs(ForwardDot) >= FMath::Abs(RightDot))
	{
		ChosenMontage = (ForwardDot >= 0.0f) ? HitReactFwdMontage : HitReactBwdMontage;
	}
	else
	{
		ChosenMontage = (RightDot >= 0.0f) ? HitReactRightMontage : HitReactLeftMontage;
	}

	if (ChosenMontage)
	{
		PlayAnimMontage(ChosenMontage);
	}
}
