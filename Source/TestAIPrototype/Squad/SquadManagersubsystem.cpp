#include "Squad/SquadManagerSubsystem.h"
#include "Squad/SquadMemberInterface.h"
#include "Combat/BaseCharacter.h"
#include "EnvironmentQuery/EnvQueryManager.h"
#include "NavigationSystem.h"
#include "EnvironmentQuery/EnvQuery.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY(LogSquadManager);

namespace
{
	TAutoConsoleVariable<int32> CVarSquadDebugLogs(
		TEXT("Squad.DebugLogs"),
		1,
		TEXT("Enable or disable SquadManagerSubsystem logs (0 = off, 1 = on)."),
		ECVF_Default
	);

	bool ShouldLogSquad(const USquadManagerSubsystem* Subsystem)
	{
		return Subsystem && Subsystem->GetWorld() && CVarSquadDebugLogs.GetValueOnGameThread() != 0;
	}
}

#define SQUAD_LOG(Verbosity, Format, ...) \
	do { \
		if (bEnableDebugLogs && ShouldLogSquad(this)) \
		{ \
			UE_LOG(LogSquadManager, Verbosity, Format, ##__VA_ARGS__); \
		} \
	} while (0)

bool USquadManagerSubsystem::IsMemberAlive(const AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return false;
	}

	if (const ABaseCharacter* BaseChar = Cast<ABaseCharacter>(Actor))
	{
		return !BaseChar->IsDead();
	}

	return true;
}

void USquadManagerSubsystem::RegisterMember(AActor* Member)
{
	if (!IsMemberAlive(Member) || Members.Contains(Member))
	{
		return;
	}

	Members.Add(Member);
	SQUAD_LOG(Log, TEXT("RegisterMember: %s (Total=%d, Target=%s)"), *GetNameSafe(Member), Members.Num(), *GetNameSafe(CurrentTarget));

	if (IsValid(CurrentTarget) && Member->Implements<USquadMemberInterface>())
	{
		ISquadMemberInterface::Execute_OnSquadAlertEntered(Member, CurrentTarget);
	}

	RecalculateAssignments();
}

void USquadManagerSubsystem::UnregisterMember(AActor* Member)
{
	PerceivingMembers.Remove(Member);

	if (Members.Remove(Member) <= 0)
	{
		return;
	}

	Members.RemoveAll([](const TObjectPtr<AActor>& Actor) { return !IsMemberAlive(Actor); });
	CleanupInvalidPerceivers();
	SQUAD_LOG(Log, TEXT("UnregisterMember: %s (Remaining=%d, Perceivers=%d)"), *GetNameSafe(Member), Members.Num(), PerceivingMembers.Num());

	const bool bLastSurvivorEngaged = bKeepLastSurvivorEngaged && Members.Num() == 1 && IsValid(CurrentTarget);
	if (bLastSurvivorEngaged)
	{
		CancelTargetLostTimer();
		AActor* Survivor = Members[0];
		if (!PerceivingMembers.Contains(Survivor))
		{
			PerceivingMembers.Add(Survivor);
		}
		SQUAD_LOG(Log, TEXT("Last survivor engaged: %s -> Target=%s"), *GetNameSafe(Survivor), *GetNameSafe(CurrentTarget));
		if (Survivor->Implements<USquadMemberInterface>())
		{
			ISquadMemberInterface::Execute_OnSquadAlertEntered(Survivor, CurrentTarget);
		}
	}
	else if (IsValid(CurrentTarget) && PerceivingMembers.Num() == 0)
	{
		if (TargetLostGraceTime <= 0.0f)
		{
			ClearSquadTargetAfterGrace();
		}
		else if (UWorld* World = GetWorld())
		{
			SQUAD_LOG(Log, TEXT("Target lost grace timer started (%.2fs)"), TargetLostGraceTime);
			World->GetTimerManager().SetTimer(
				TargetLostTimerHandle,
				this,
				&USquadManagerSubsystem::ClearSquadTargetAfterGrace,
				TargetLostGraceTime,
				false
			);
		}
	}

	RecalculateAssignments();
}

void USquadManagerSubsystem::NotifyMemberDied(AActor* Member)
{
	if (!IsValid(Member))
	{
		return;
	}

	SQUAD_LOG(Warning, TEXT("NotifyMemberDied: %s -> recalculating roles"), *GetNameSafe(Member));

	if (Member->Implements<USquadMemberInterface>())
	{
		ISquadMemberInterface::Execute_OnSquadMemberDied(Member);
	}

	UnregisterMember(Member);
}

void USquadManagerSubsystem::SetSquadTarget(AActor* NewTarget)
{
	const bool bTargetChanged = (CurrentTarget != NewTarget);
	const AActor* OldTarget = CurrentTarget;
	CurrentTarget = NewTarget;

	if (bTargetChanged)
	{
		SQUAD_LOG(Log, TEXT("SetSquadTarget: %s -> %s"), *GetNameSafe(OldTarget), *GetNameSafe(NewTarget));
	}

	CancelTargetLostTimer();
	if (!IsValid(CurrentTarget))
	{
		PerceivingMembers.Reset();
	}

	if (bTargetChanged || !IsValid(CurrentTarget))
	{
		NotifyMembersTargetChanged(CurrentTarget);
	}

	RecalculateAssignments();
}

void USquadManagerSubsystem::ReportTargetPerception(AActor* Member, AActor* Target, bool bSensed)
{
	if (!IsMemberAlive(Member) || !IsValid(Target))
	{
		return;
	}

	CleanupInvalidPerceivers();
	SQUAD_LOG(Verbose, TEXT("ReportTargetPerception: Member=%s Target=%s Sensed=%d"), *GetNameSafe(Member), *GetNameSafe(Target), bSensed ? 1 : 0);

	if (bSensed)
	{
		// Если цель сменилась на другого актора — сбрасываем старых наблюдателей
		if (IsValid(CurrentTarget) && CurrentTarget != Target)
		{
			PerceivingMembers.Reset();
		}

		PerceivingMembers.Add(Member);
		CancelTargetLostTimer();

		if (CurrentTarget != Target)
		{
			SetSquadTarget(Target);
		}
		return;
	}

	PerceivingMembers.Remove(Member);

	if (CurrentTarget != Target || PerceivingMembers.Num() > 0)
	{
		return;
	}

	if (bKeepLastSurvivorEngaged && Members.Num() == 1)
	{
		return;
	}

	if (TargetLostGraceTime <= 0.0f)
	{
		ClearSquadTargetAfterGrace();
		return;
	}

	if (UWorld* World = GetWorld())
	{
		SQUAD_LOG(Log, TEXT("Perception lost for %s, starting grace timer (%.2fs)"), *GetNameSafe(Target), TargetLostGraceTime);
		World->GetTimerManager().SetTimer(
			TargetLostTimerHandle,
			this,
			&USquadManagerSubsystem::ClearSquadTargetAfterGrace,
			TargetLostGraceTime,
			false
		);
	}
}

void USquadManagerSubsystem::ClearSquadTargetAfterGrace()
{
	CleanupInvalidPerceivers();
	if (PerceivingMembers.Num() > 0)
	{
		return;
	}

	if (bKeepLastSurvivorEngaged && Members.Num() == 1 && IsValid(CurrentTarget))
	{
		return;
	}

	SQUAD_LOG(Log, TEXT("Clearing squad target after grace period"));
	SetSquadTarget(nullptr);
}

void USquadManagerSubsystem::CancelTargetLostTimer()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TargetLostTimerHandle);
	}
}

void USquadManagerSubsystem::CleanupInvalidPerceivers()
{
	for (auto It = PerceivingMembers.CreateIterator(); It; ++It)
	{
		AActor* Actor = It->Get();
		if (!IsMemberAlive(Actor) || !Members.Contains(Actor))
		{
			It.RemoveCurrent();
		}
	}
}

void USquadManagerSubsystem::NotifyMembersTargetChanged(AActor* TargetActor)
{
	for (AActor* Member : Members)
	{
		if (IsMemberAlive(Member) && Member->Implements<USquadMemberInterface>())
		{
			ISquadMemberInterface::Execute_OnSquadAlertEntered(Member, TargetActor);
		}
	}
}

void USquadManagerSubsystem::RecalculateAssignments()
{
	Members.RemoveAll([](const TObjectPtr<AActor>& Actor) { return !IsMemberAlive(Actor); });
	CleanupInvalidPerceivers();
	Assignments.Reset(Members.Num());
	++AssignmentGeneration;

	if (!IsValid(CurrentTarget) || Members.Num() == 0)
	{
		SQUAD_LOG(Log, TEXT("RecalculateAssignments: Gen=%u cleared (Members=%d, Target=%s)"), AssignmentGeneration, Members.Num(), *GetNameSafe(CurrentTarget));
		NotifyMembersTargetChanged(nullptr);
		OnSquadUpdated.Broadcast(Assignments);
		return;
	}

	const FVector TargetLocation = CurrentTarget->GetActorLocation();
	const int32 Total = Members.Num();
	SQUAD_LOG(Log, TEXT("RecalculateAssignments: Gen=%u, Members=%d, Target=%s"), AssignmentGeneration, Total, *GetNameSafe(CurrentTarget));

	for (int32 i = 0; i < Total; ++i)
	{
		FSquadSlotAssignment Entry;
		Entry.Member = Members[i];
		Entry.Role = PickRoleForIndex(i);
		Entry.TargetSlotLocation = ComputeSlotLocation(i, Total, TargetLocation);
		Assignments.Add(Entry);

		SQUAD_LOG(Verbose, TEXT("  Slot[%d]: Member=%s Role=%d Loc=%s"), i, *GetNameSafe(Entry.Member), static_cast<int32>(Entry.Role), *Entry.TargetSlotLocation.ToCompactString());
	}

	// Сначала отдаём фолбэк-слоты, чтобы боты не ждали ответ EQS
	BroadcastAssignmentsToMembers();
	OnSquadUpdated.Broadcast(Assignments);

	const uint32 CurrentGen = AssignmentGeneration;
	for (int32 i = 0; i < Total; ++i)
	{
		RequestEQSSlotForIndex(i, CurrentGen);
	}
}

void USquadManagerSubsystem::RequestEQSSlotForIndex(int32 MemberIndex, uint32 Generation)
{
	if (!Assignments.IsValidIndex(MemberIndex))
	{
		return;
	}

	AActor* Member = Assignments[MemberIndex].Member;
	UEnvQuery* Query = PickQueryForRole(Assignments[MemberIndex].Role);
	if (!IsMemberAlive(Member) || !Query)
	{
		return;
	}

	FEnvQueryRequest QueryRequest(Query, Member);
	QueryRequest.Execute(
		EQSRunMode,
		FQueryFinishedSignature::CreateUObject(
			this,
			&USquadManagerSubsystem::OnEQSQueryFinished,
			TWeakObjectPtr<AActor>(Member),
			Generation
		)
	);
}

void USquadManagerSubsystem::OnEQSQueryFinished(
	TSharedPtr<FEnvQueryResult> Result,
	TWeakObjectPtr<AActor> MemberWeak,
	uint32 Generation)
{
	if (Generation != AssignmentGeneration || !IsValid(CurrentTarget))
	{
		return;
	}

	AActor* Member = MemberWeak.Get();
	if (!IsMemberAlive(Member))
	{
		return;
	}

	const int32 EntryIndex = Assignments.IndexOfByPredicate(
		[Member](const FSquadSlotAssignment& Item) { return Item.Member == Member; });
	if (EntryIndex == INDEX_NONE)
	{
		return;
	}

	const FVector Fallback = Assignments[EntryIndex].TargetSlotLocation;
	if (!Result.IsValid() || !Result->IsSuccessful())
	{
		SQUAD_LOG(Warning, TEXT("EQS failed/empty for %s (Gen=%u), keeping fallback"), *GetNameSafe(Member), Generation);
		return;
	}

	TArray<FVector> Reserved;
	Reserved.Reserve(Assignments.Num());
	for (int32 i = 0; i < Assignments.Num(); ++i)
	{
		if (i != EntryIndex)
		{
			Reserved.Add(Assignments[i].TargetSlotLocation);
		}
	}

	const FVector ChosenLocation = PickNonOverlappingLocation(*Result, Reserved, Fallback);
	Assignments[EntryIndex].TargetSlotLocation = ChosenLocation;
	SQUAD_LOG(Verbose, TEXT("EQS slot updated: %s Role=%d Gen=%u Loc=%s"), *GetNameSafe(Member), static_cast<int32>(Assignments[EntryIndex].Role), Generation, *ChosenLocation.ToCompactString());

	if (Member->Implements<USquadMemberInterface>())
	{
		ISquadMemberInterface::Execute_OnSquadAssignmentUpdated(
			Member,
			Assignments[EntryIndex].Role,
			ChosenLocation,
			CurrentTarget);
	}

	OnSquadUpdated.Broadcast(Assignments);
}

FVector USquadManagerSubsystem::PickNonOverlappingLocation(
	const FEnvQueryResult& Result,
	const TArray<FVector>& ReservedLocations,
	const FVector& Fallback) const
{
	const float MinSpacingSq = FMath::Square(MinSlotSpacing);
	const int32 NumItems = Result.Items.Num();

	for (int32 i = 0; i < NumItems; ++i)
	{
		const FVector Candidate = Result.GetItemAsLocation(i);
		bool bTooClose = false;

		for (const FVector& Taken : ReservedLocations)
		{
			if (FVector::DistSquared(Candidate, Taken) < MinSpacingSq)
			{
				bTooClose = true;
				break;
			}
		}

		if (!bTooClose)
		{
			return Candidate;
		}
	}

	return NumItems > 0 ? Result.GetItemAsLocation(0) : Fallback;
}

UEnvQuery* USquadManagerSubsystem::PickQueryForRole(ESquadRole Role) const
{
	switch (Role)
	{
	case ESquadRole::Vanguard:
		return VanguardQuery;
	case ESquadRole::Flanker:
	case ESquadRole::Support:
	default:
		return FlankerQuery ? FlankerQuery : VanguardQuery;
	}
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
		if (IsMemberAlive(Entry.Member) && Entry.Member->Implements<USquadMemberInterface>())
		{
			ISquadMemberInterface::Execute_OnSquadAssignmentUpdated(
				Entry.Member,
				Entry.Role,
				Entry.TargetSlotLocation,
				CurrentTarget);
		}
	}
}

USquadManagerSubsystem::USquadManagerSubsystem()
{
	static ConstructorHelpers::FObjectFinder<UEnvQuery> VanguardFinder(
		TEXT("/Game/MyTestPrototype/EQS/EQS_Vanguard.EQS_Vanguard"));
	if (VanguardFinder.Succeeded())
	{
		VanguardQuery = VanguardFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UEnvQuery> FlankerFinder(
		TEXT("/Game/MyTestPrototype/EQS/EQS_Flanker.EQS_Flanker"));
	if (FlankerFinder.Succeeded())
	{
		FlankerQuery = FlankerFinder.Object;
	}
}
