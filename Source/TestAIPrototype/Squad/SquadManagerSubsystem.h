#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "EnvironmentQuery/EnvQueryTypes.h"
#include "TimerManager.h"
#include "Squad/SquadTypes.h"
#include "SquadManagerSubsystem.generated.h"

class UEnvQuery;

DECLARE_LOG_CATEGORY_EXTERN(LogSquadManager, Log, All);

UCLASS()
class TESTAIPROTOTYPE_API USquadManagerSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	USquadManagerSubsystem();

	UPROPERTY(BlueprintAssignable, Category = "Squad")
	FOnSquadUpdated OnSquadUpdated;

	UFUNCTION(BlueprintCallable, Category = "Squad")
	void RegisterMember(AActor* Member);

	UFUNCTION(BlueprintCallable, Category = "Squad")
	void UnregisterMember(AActor* Member);

	UFUNCTION(BlueprintCallable, Category = "Squad")
	void NotifyMemberDied(AActor* Member);

	UFUNCTION(BlueprintCallable, Category = "Squad")
	void SetSquadTarget(AActor* NewTarget);

	UFUNCTION(BlueprintCallable, Category = "Squad")
	void ReportTargetPerception(AActor* Member, AActor* Target, bool bSensed);

	UFUNCTION(BlueprintCallable, Category = "Squad")
	void RecalculateAssignments();

	UFUNCTION(BlueprintPure, Category = "Squad")
	TArray<FSquadSlotAssignment> GetAssignments() const { return Assignments; }

	UFUNCTION(BlueprintPure, Category = "Squad")
	AActor* GetCurrentTarget() const { return CurrentTarget; }

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Squad|Perception", meta = (ClampMin = "0.0"))
	float TargetLostGraceTime = 3.0f;

	// Если остался один боец и цель жива — не сбрасывать в Patrol по таймеру
	UPROPERTY(EditDefaultsOnly, Category = "Squad|Perception")
	bool bKeepLastSurvivorEngaged = true;

	UPROPERTY(EditDefaultsOnly, Category = "Squad|Formation")
	float FormationRadius = 260.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Squad|Formation")
	float MinSlotSpacing = 120.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Squad|EQS")
	TObjectPtr<UEnvQuery> VanguardQuery = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Squad|EQS")
	TObjectPtr<UEnvQuery> FlankerQuery = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Squad|EQS")
	TEnumAsByte<EEnvQueryRunMode::Type> EQSRunMode = EEnvQueryRunMode::RandomBest25Pct;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Squad|Debug")
	bool bEnableDebugLogs = true;

private:
	UPROPERTY()
	TArray<TObjectPtr<AActor>> Members;

	UPROPERTY()
	TObjectPtr<AActor> CurrentTarget = nullptr;

	UPROPERTY()
	TArray<FSquadSlotAssignment> Assignments;

	TSet<TWeakObjectPtr<AActor>> PerceivingMembers;
	FTimerHandle TargetLostTimerHandle;
	uint32 AssignmentGeneration = 0;

	static bool IsMemberAlive(const AActor* Actor);
	void ClearSquadTargetAfterGrace();
	void CancelTargetLostTimer();
	void CleanupInvalidPerceivers();
	void NotifyMembersTargetChanged(AActor* TargetActor);

	ESquadRole PickRoleForIndex(int32 Index) const;
	UEnvQuery* PickQueryForRole(ESquadRole Role) const;
	FVector ComputeSlotLocation(int32 Index, int32 TotalCount, const FVector& TargetLocation) const;
	FVector PickNonOverlappingLocation(const FEnvQueryResult& Result, const TArray<FVector>& ReservedLocations, const FVector& Fallback) const;
	void RequestEQSSlotForIndex(int32 MemberIndex, uint32 Generation);
	void OnEQSQueryFinished(TSharedPtr<FEnvQueryResult> Result, TWeakObjectPtr<AActor> MemberWeak, uint32 Generation);
	void BroadcastAssignmentsToMembers();
};
