#include "StateTree/Tasks/STTask_PatrolAroundOrigin.h"
#include "AIController.h"
#include "NavigationSystem.h"
#include "StateTreeExecutionContext.h"
#include "Navigation/PathFollowingComponent.h"
#include "AITypes.h"

EStateTreeRunStatus FSTTask_PatrolAroundOrigin::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	AAIController* Controller = InstanceData.AIController;
	APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	if (!Controller || !Pawn)
	{
		return EStateTreeRunStatus::Failed;
	}

	if (!InstanceData.bHasOrigin)
	{
		InstanceData.OriginLocation = Pawn->GetActorLocation();
		InstanceData.bHasOrigin = true;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Pawn->GetWorld());
	if (!NavSys)
	{
		return EStateTreeRunStatus::Failed;
	}

	FNavLocation RandomPoint;
	if (!NavSys->GetRandomReachablePointInRadius(InstanceData.OriginLocation, InstanceData.PatrolRadius, RandomPoint))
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
	AAIController* Controller = InstanceData.AIController;
	APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	if (!Controller || !Pawn)
	{
		return EStateTreeRunStatus::Failed;
	}

	const EPathFollowingStatus::Type Status = Controller->GetMoveStatus();
	if (Status == EPathFollowingStatus::Idle)
	{
		const float DistSq = FVector::DistSquared(Pawn->GetActorLocation(), InstanceData.CurrentGoal);
		const float AcceptSq = FMath::Square(InstanceData.AcceptanceRadius + 40.0f);
		return (DistSq <= AcceptSq) ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Failed;
	}

	return EStateTreeRunStatus::Running;
}

void FSTTask_PatrolAroundOrigin::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.AIController)
	{
		InstanceData.AIController->StopMovement();
	}
}