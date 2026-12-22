#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "Squad/SquadMemberInterface.h"
#include "BaseCharacter.generated.h"

class UAbilitySystemComponent;
class UCombatAttributeSet;
class UGameplayAbility;
class UAnimMontage;
class UPhysicalAnimationComponent;

UCLASS()
class TESTAIPROTOTYPE_API ABaseCharacter : public ACharacter, public IAbilitySystemInterface, public ISquadMemberInterface
{
	GENERATED_BODY()

public:
	ABaseCharacter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsDead() const { return bIsDead; }

	UFUNCTION(BlueprintCallable, Category = "Combat|HitReact")
	void PlayDirectionalHitReact(const FVector& HitOrigin);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	bool bIsDead = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Squad")
	ESquadRole CurrentSquadRole = ESquadRole::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Squad")
	FVector CurrentSlotLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Squad")
	TObjectPtr<AActor> CurrentSquadTarget = nullptr;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void OnSquadAssignmentUpdated_Implementation(ESquadRole NewRole, FVector SlotLocation, AActor* TargetActor) override;
	virtual void OnSquadAlertEntered_Implementation(AActor* TargetActor) override;
	virtual void OnSquadMemberDied_Implementation() override;

	void GrantStartupAbilities();
	void HandleDeath();
	void DisablePhysicalAnimationForDeath();
	void EnableRagdoll();
	void FinishDeathCleanup();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad")
	bool bAutoRegisterInSquad = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GAS|Abilities")
	TArray<TSubclassOf<UGameplayAbility>> StartupAbilities;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Death")
	TArray<TObjectPtr<UAnimMontage>> DeathMontages;

	// Для связки с Physical Animation лучше оставить false: сразу уходим в чистый рагдолл
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Death")
	bool bPlayDeathMontageBeforeRagdoll = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Death")
	float RagdollFallbackDelay = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Death")
	float DestroyAfterDeathDelay = 5.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Death")
	FName RagdollCollisionProfileName = TEXT("Ragdoll");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|HitReact")
	TObjectPtr<UAnimMontage> HitReactFwdMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|HitReact")
	TObjectPtr<UAnimMontage> HitReactBwdMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|HitReact")
	TObjectPtr<UAnimMontage> HitReactLeftMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|HitReact")
	TObjectPtr<UAnimMontage> HitReactRightMontage;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY()
	TObjectPtr<UCombatAttributeSet> AttributeSet;

	FTimerHandle RagdollTimerHandle;
	FTimerHandle DeathCleanupTimerHandle;
};
