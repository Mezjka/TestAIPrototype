#include "StateTree/Tasks/STTask_PatrolAroundOrigin.h"
#include "AIController.h"
#include "NavigationSystem.h"
#include "StateTreeExecutionContext.h"
#include "Navigation/PathFollowingComponent.h"
#include "AITypes.h"

namespace
{
	bool ResolveControllerAndPawn(FSTTask_PatrolAroundOriginInstanceData& Data, AAIController*& OutController, APawn*& OutPawn)
	{
		OutController = Data.AIController;
		OutPawn = OutController ? OutController->GetPawn() : nullptr;
		return OutController != nullptr && OutPawn != nullptr;
	}
}

EStateTreeRunStatus FSTTask_PatrolAroundOrigin::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	AAIController* Controller = nullptr;
	APawn* Pawn = nullptr;
	if (!ResolveControllerAndPawn(InstanceData, Controller, Pawn))
	{
		return EStateTreeRunStatus::Failed;
	}

	if (!InstanceData.bHasOrigin)
	{
		InstanceData.OriginLocation = Pawn->GetActorLocation();
		InstanceData.bHasOrigin = true;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Pawn->GetWorld());
	FNavLocation RandomPoint;
	if (!NavSys || !NavSys->GetRandomReachablePointInRadius(InstanceData.OriginLocation, InstanceData.PatrolRadius, RandomPoint))
	{
		return EStateTreeRunStatus::Failed;
	}

	InstanceData.CurrentGoal = RandomPoint.Location;
	const EPathFollowingRequestResult::Type MoveResult = Controller->MoveToLocation(
		InstanceData.CurrentGoal,
		InstanceData.AcceptanceRadius,
		/*bStopOnOverlap=*/true,
		/*bUsePathfinding=*/true,
		/*bProjectDestinationToNavigation=*/true,
		/*bCanStrafe=*/false
	);

	if (MoveResult == EPathFollowingRequestResult::Failed)
	{
		return EStateTreeRunStatus::Failed;
	}

	return (MoveResult == EPathFollowingRequestResult::AlreadyAtGoal)
		? EStateTreeRunStatus::Succeeded
		: EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FSTTask_PatrolAroundOrigin::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	AAIController* Controller = nullptr;
	APawn* Pawn = nullptr;
	if (!ResolveControllerAndPawn(InstanceData, Controller, Pawn))
	{
		return EStateTreeRunStatus::Failed;
	}

	if (Controller->GetMoveStatus() != EPathFollowingStatus::Idle)
	{
		return EStateTreeRunStatus::Running;
	}

	const float DistSq = FVector::DistSquared(Pawn->GetActorLocation(), InstanceData.CurrentGoal);
	const float AcceptSq = FMath::Square(InstanceData.AcceptanceRadius + 40.0f);
	return (DistSq <= AcceptSq) ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Failed;
}

void FSTTask_PatrolAroundOrigin::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.AIController)
	{
		InstanceData.AIController->StopMovement();
	}
}
