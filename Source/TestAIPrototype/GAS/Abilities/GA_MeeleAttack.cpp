#include "GAS/Abilities/GA_MeeleAttack.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Combat/BaseCharacter.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Character.h"
#include "Kismet/KismetSystemLibrary.h"

UGA_MeleeAttack::UGA_MeleeAttack()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void UGA_MeleeAttack::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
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

	// Для прототипа бьём сразу на старте; позже можно вынести в AnimNotify / GameplayEvent
	ApplyMeleeHit();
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
	if (!Avatar || !SourceASC)
	{
		return;
	}

	const FVector Start = Avatar->GetActorLocation() + FVector(0.f, 0.f, 30.f);
	const FVector End = Start + Avatar->GetActorForwardVector() * AttackRange;

	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(Avatar);

	FHitResult HitResult;
	const bool bHit = UKismetSystemLibrary::SphereTraceSingle(
		this,
		Start,
		End,
		AttackRadius,
		UEngineTypes::ConvertToTraceType(ECC_Pawn),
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
	if (GetWorld()->LineTraceSingleByChannel(LoSHit, Start, TargetChest, ECC_Visibility, LoSParams))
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