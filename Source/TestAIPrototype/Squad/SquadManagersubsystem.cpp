#include "Squad/SquadManagerSubsystem.h"
#include "Squad/SquadMemberInterface.h"
#include "NavigationSystem.h"

void USquadManagerSubsystem::RegisterMember(AActor* Member)
{
	if (!IsValid(Member) || Members.Contains(Member))
	{
		return;
	}

	Members.Add(Member);
	if (IsValid(CurrentTarget) && Member->Implements<USquadMemberInterface>())
	{
		ISquadMemberInterface::Execute_OnSquadAlertEntered(Member, CurrentTarget);
	}

	RecalculateAssignments();
}

void USquadManagerSubsystem::UnregisterMember(AActor* Member)
{
	if (Members.Remove(Member) > 0)
	{
		RecalculateAssignments();
	}
}

void USquadManagerSubsystem::NotifyMemberDied(AActor* Member)
{
	if (!IsValid(Member))
	{
		return;
	}

	if (Member->Implements<USquadMemberInterface>())
	{
		ISquadMemberInterface::Execute_OnSquadMemberDied(Member);
	}

	Members.Remove(Member);
	RecalculateAssignments();
}

void USquadManagerSubsystem::SetSquadTarget(AActor* NewTarget)
{
	//if (CurrentTarget == NewTarget)
	//{
	//	return;
	//}

	CurrentTarget = NewTarget;
	if (IsValid(CurrentTarget))
	{
		for (AActor* Member : Members)
		{
			if (IsValid(Member) && Member->Implements<USquadMemberInterface>())
			{
				ISquadMemberInterface::Execute_OnSquadAlertEntered(Member, CurrentTarget);
			}
		}
	}

	RecalculateAssignments();
}

void USquadManagerSubsystem::RecalculateAssignments()
{
	Members.RemoveAll([](const TObjectPtr<AActor>& Actor) { return !IsValid(Actor); });
	Assignments.Reset(Members.Num());

	if (!IsValid(CurrentTarget) || Members.Num() == 0)
	{
		OnSquadUpdated.Broadcast(Assignments);
		return;
	}

	const FVector TargetLocation = CurrentTarget->GetActorLocation();
	const int32 Total = Members.Num();

	for (int32 i = 0; i < Total; ++i)
	{
		FSquadSlotAssignment Entry;
		Entry.Member = Members[i];
		Entry.Role = PickRoleForIndex(i);
		Entry.TargetSlotLocation = ComputeSlotLocation(i, Total, TargetLocation);
		Assignments.Add(Entry);
	}

	BroadcastAssignmentsToMembers();
	OnSquadUpdated.Broadcast(Assignments);
}

ESquadRole USquadManagerSubsystem::PickRoleForIndex(int32 Index) const
{
	if (Index == 0)
	{
		return ESquadRole::Vanguard;
	}
	if (Index == 1 || Index == 2)
	{
		return ESquadRole::Flanker;
	}
	return ESquadRole::Support;
}

FVector USquadManagerSubsystem::ComputeSlotLocation(int32 Index, int32 TotalCount, const FVector& TargetLocation) const
{
	const float AngleStep = (2.0f * PI) / FMath::Max(1, TotalCount);
	const float Angle = AngleStep * Index;
	const float Radius = (TotalCount > 1 && (2.0f * PI * FormationRadius / TotalCount) < MinSlotSpacing)
		? (MinSlotSpacing * TotalCount) / (2.0f * PI)
		: FormationRadius;

	FVector Desired = TargetLocation + FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0.0f);

	if (const UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		FNavLocation Projected;
		if (NavSys->ProjectPointToNavigation(Desired, Projected, FVector(150.0f, 150.0f, 300.0f)))
		{
			Desired = Projected.Location;
		}
	}

	return Desired;
}

void USquadManagerSubsystem::BroadcastAssignmentsToMembers()
{
	for (const FSquadSlotAssignment& Entry : Assignments)
	{
		if (IsValid(Entry.Member) && Entry.Member->Implements<USquadMemberInterface>())
		{
			ISquadMemberInterface::Execute_OnSquadAssignmentUpdated(
				Entry.Member,
				Entry.Role,
				Entry.TargetSlotLocation,
				CurrentTarget);
		}
	}
}