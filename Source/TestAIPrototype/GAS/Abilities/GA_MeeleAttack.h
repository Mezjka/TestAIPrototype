#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GA_MeeleAttack.generated.h"

class UAnimMontage;
class UAnimInstance;
class UGameplayEffect;

UCLASS()
class TESTAIPROTOTYPE_API UGA_MeleeAttack : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UGA_MeleeAttack();

	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled) override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Animation")
	TObjectPtr<UAnimMontage> AttackMontage = nullptr;

	// Имя обычного AnimNotify в монтаже (например, BeatPoint)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Animation")
	FName HitNotifyName = TEXT("BeatPoint");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Damage")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Damage")
	TArray<TEnumAsByte<EObjectTypeQuery>> TraceObjectTypes;

	// Имя кости или сокета на Mesh, откуда берётся точка сферы (как hand_r в BP)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Damage")
	FName TraceBoneName = TEXT("hand_r");

	// Радиус сферы трейса (20.0 -> диаметр 40.0, как в BP)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Damage", meta = (ClampMin = "0.1"))
	float AttackRadius = 20.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Damage")
	float BaseDamage = 20.f;

	// Множитель урона при попадании в блок (0.25f от 20.0 -> -5.0; 0.f -> без урона)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Damage", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BlockDamageMultiplier = 0.25f;

	UFUNCTION(BlueprintImplementableEvent, Category = "Combat|Reactions")
	void OnAttackBlocked(AActor* TargetActor);

	UFUNCTION(BlueprintImplementableEvent, Category = "Combat|Reactions")
	void OnAttackParried(AActor* TargetActor);

	UFUNCTION()
	void OnMontageNotifyBegin(FName NotifyName, const FBranchingPointNotifyPayload& BranchingPointPayload);

	UFUNCTION()
	void OnMontageCompleted();

	UFUNCTION()
	void OnMontageCancelled();

	void UnbindNotifyDelegate();
	void ApplyMeleeHit();

private:
	TWeakObjectPtr<UAnimInstance> BoundAnimInstance;
	bool bHitAppliedThisActivation = false;
};
