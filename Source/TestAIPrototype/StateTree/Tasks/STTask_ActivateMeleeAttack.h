#pragma once

#include "CoreMinimal.h"
#include "StateTreeTaskBase.h"
#include "STTask_ActivateMeleeAttack.generated.h"

class AAIController;
class AActor;
class UGameplayAbility;

USTRUCT()
struct FSTTask_ActivateMeleeAttackInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> AIController = nullptr;

	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<AActor> TargetActor = nullptr;

	// Основной список способностей для случайного выбора (правая/левая рука и т.д.)
	UPROPERTY(EditAnywhere, Category = "Parameter")
	TArray<TSubclassOf<UGameplayAbility>> AbilityClasses;

	// Фоллбэк для старых пресетов в StateTree, если AbilityClasses пуст
	UPROPERTY(EditAnywhere, Category = "Parameter")
	TSubclassOf<UGameplayAbility> AbilityClass;

	UPROPERTY(EditAnywhere, Category = "Parameter")
	bool bClearFocusOnExit = true;
};

USTRUCT(meta = (DisplayName = "Activate Melee Attack (GAS)"))
struct TESTAIPROTOTYPE_API FSTTask_ActivateMeleeAttack : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FSTTask_ActivateMeleeAttackInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};