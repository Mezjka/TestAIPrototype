#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "Squad/SquadMemberInterface.h"
#include "BaseCharacter.generated.h"

class UAbilitySystemComponent;
class UCombatAttributeSet;

UCLASS()
class TESTAIPROTOTYPE_API ABaseCharacter : public ACharacter, public IAbilitySystemInterface, public ISquadMemberInterface
{
	GENERATED_BODY()

public:
	ABaseCharacter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Squad")
	bool bAutoRegisterInSquad = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY()
	TObjectPtr<UCombatAttributeSet> AttributeSet;
};
