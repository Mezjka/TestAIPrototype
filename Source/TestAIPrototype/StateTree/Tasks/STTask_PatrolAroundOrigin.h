#pragma once

#include "CoreMinimal.h"
#include "StateTreeTaskBase.h"
#include "STTask_PatrolAroundOrigin.generated.h"

class AAIController;

USTRUCT()
struct FSTTask_PatrolAroundOriginInstanceData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AAIController> AIController = nullptr;

	UPROPERTY(EditAnywhere, Category = "Parameter")
	float PatrolRadius = 600.0f;

	UPROPERTY(EditAnywhere, Category = "Parameter")
	float AcceptanceRadius = 80.0f;

	FVector OriginLocation = FVector::ZeroVector;
	bool bHasOrigin = false;
	FVector CurrentGoal = FVector::ZeroVector;
};

USTRUCT(meta = (DisplayName = "Patrol Around Origin"))
struct TESTAIPROTOTYPE_API FSTTask_PatrolAroundOrigin : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FSTTask_PatrolAroundOriginInstanceData;

	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};
