#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Squad/SquadTypes.h"
#include "SquadManagerSubsystem.generated.h"

UCLASS()
class TESTAIPROTOTYPE_API USquadManagerSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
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
	void RecalculateAssignments();

	UFUNCTION(BlueprintPure, Category = "Squad")
	TArray<FSquadSlotAssignment> GetAssignments() const { return Assignments; }

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Squad|Formation")
	float FormationRadius = 260.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Squad|Formation")
	float MinSlotSpacing = 120.0f;

private:
	UPROPERTY()
	TArray<TObjectPtr<AActor>> Members;

	UPROPERTY()
	TObjectPtr<AActor> CurrentTarget = nullptr;

	UPROPERTY()
	TArray<FSquadSlotAssignment> Assignments;

	ESquadRole PickRoleForIndex(int32 Index) const;
	FVector ComputeSlotLocation(int32 Index, int32 TotalCount, const FVector& TargetLocation) const;
	void BroadcastAssignmentsToMembers();
};
