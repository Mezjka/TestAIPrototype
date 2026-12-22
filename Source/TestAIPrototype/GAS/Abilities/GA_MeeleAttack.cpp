#include "GAS/Abilities/GA_MeeleAttack.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Animation/AnimInstance.h"
#include "Combat/BaseCharacter.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Character.h"
#include "Kismet/KismetSystemLibrary.h"

UGA_MeleeAttack::UGA_MeleeAttack()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	TraceObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
}

void UGA_MeleeAttack::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	bHitAppliedThisActivation = false;

	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (!AttackMontage)
	{
		ApplyMeleeHit();
		EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
		return;
	}

	if (ACharacter* Character = Cast<ACharacter>(GetAvatarActorFromActorInfo()))
	{
		if (USkeletalMeshComponent* MeshComp = Character->GetMesh())
		{
			if (UAnimInstance* AnimInst = MeshComp->GetAnimInstance())
			{
				BoundAnimInstance = AnimInst;
				AnimInst->OnPlayMontageNotifyBegin.AddDynamic(this, &UGA_MeleeAttack::OnMontageNotifyBegin);
			}
		}
	}

	UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
		this,
		NAME_None,
		AttackMontage,
		1.0f,
		NAME_None,
		true
	);

	if (!MontageTask)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	MontageTask->OnCompleted.AddDynamic(this, &UGA_MeleeAttack::OnMontageCompleted);
	MontageTask->OnBlendOut.AddDynamic(this, &UGA_MeleeAttack::OnMontageCompleted);
	MontageTask->OnInterrupted.AddDynamic(this, &UGA_MeleeAttack::OnMontageCancelled);
	MontageTask->OnCancelled.AddDynamic(this, &UGA_MeleeAttack::OnMontageCancelled);
	MontageTask->ReadyForActivation();
}

void UGA_MeleeAttack::OnMontageNotifyBegin(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointPayload)
{
	if (HitNotifyName.IsNone() || NotifyName != HitNotifyName)
	{
		return;
	}

	if (bHitAppliedThisActivation)
	{
		return;
	}

	bHitAppliedThisActivation = true;
	ApplyMeleeHit();
}

void UGA_MeleeAttack::UnbindNotifyDelegate()
{
	if (UAnimInstance* AnimInst = BoundAnimInstance.Get())
	{
		AnimInst->OnPlayMontageNotifyBegin.RemoveDynamic(this, &UGA_MeleeAttack::OnMontageNotifyBegin);
	}
	BoundAnimInstance.Reset();
}

void UGA_MeleeAttack::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	UnbindNotifyDelegate();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UGA_MeleeAttack::OnMontageCompleted()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}

void UGA_MeleeAttack::OnMontageCancelled()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
}

void UGA_MeleeAttack::ApplyMeleeHit()
{
	AActor* Avatar = GetAvatarActorFromActorInfo();
	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	ACharacter* Character = Cast<ACharacter>(Avatar);
	USkeletalMeshComponent* MeshComp = Character ? Character->GetMesh() : nullptr;
	if (!Avatar || !SourceASC || !MeshComp)
	{
		return;
	}

	if (!TraceBoneName.IsNone() && !MeshComp->DoesSocketExist(TraceBoneName))
	{
		return;
	}

	const FVector TraceLocation = !TraceBoneName.IsNone()
		? MeshComp->GetSocketLocation(TraceBoneName)
		: MeshComp->GetComponentLocation();

	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(Avatar);

	const TArray<TEnumAsByte<EObjectTypeQuery>>& ObjectTypesToTrace = TraceObjectTypes.Num() > 0
		? TraceObjectTypes
		: TArray<TEnumAsByte<EObjectTypeQuery>>{ UEngineTypes::ConvertToObjectType(ECC_Pawn) };

	FHitResult HitResult;
	const bool bHit = UKismetSystemLibrary::SphereTraceSingleForObjects(
		this,
		TraceLocation,
		TraceLocation,
		AttackRadius,
		ObjectTypesToTrace,
		false,
		ActorsToIgnore,
		EDrawDebugTrace::ForDuration,
		HitResult,
		true
	);

	AActor* HitActor = HitResult.GetActor();
	if (!bHit || !HitActor || !DamageEffectClass)
	{
		return;
	}

	// Защита от ударов сквозь стены (LoS)
	const FVector TargetChest = HitActor->GetActorLocation() + FVector(0.f, 0.f, 30.f);
	FHitResult LoSHit;
	FCollisionQueryParams LoSParams(SCENE_QUERY_STAT(MeleeLoS), false, Avatar);
	LoSParams.AddIgnoredActor(HitActor);
	if (GetWorld()->LineTraceSingleByChannel(LoSHit, TraceLocation, TargetChest, ECC_Visibility, LoSParams))
	{
		return;
	}

	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitActor);
	if (!TargetASC)
	{
		return;
	}

	const FGameplayTag ParryTag = FGameplayTag::RequestGameplayTag(TEXT("State.Combat.ParryWindow"), false);
	const FGameplayTag BlockTag = FGameplayTag::RequestGameplayTag(TEXT("State.Combat.Blocking"), false);

	if (ParryTag.IsValid() && TargetASC->HasMatchingGameplayTag(ParryTag))
	{
		OnAttackParried(HitActor);
		return;
	}

	float FinalDamage = BaseDamage;
	const bool bIsBlocked = BlockTag.IsValid() && TargetASC->HasMatchingGameplayTag(BlockTag);
	if (bIsBlocked)
	{
		FinalDamage *= BlockDamageMultiplier;
		OnAttackBlocked(HitActor);
	}
	else if (ABaseCharacter* TargetCharacter = Cast<ABaseCharacter>(HitActor))
	{
		TargetCharacter->PlayDirectionalHitReact(Avatar->GetActorLocation());
	}

	if (FMath::IsNearlyZero(FinalDamage))
	{
		return;
	}

	FGameplayEffectContextHandle Context = SourceASC->MakeEffectContext();
	Context.AddSourceObject(this);
	Context.AddHitResult(HitResult);

	FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(DamageEffectClass, GetAbilityLevel(), Context);
	if (SpecHandle.IsValid())
	{
		SpecHandle.Data->SetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag(TEXT("Data.Damage")), -FinalDamage);
		SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
	}
}
