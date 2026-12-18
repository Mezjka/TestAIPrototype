#pragma once

#include "CoreMinimal.h"
#include "SquadTypes.generated.h"

UENUM(BlueprintType)
enum class ESquadRole : uint8
{
	None     UMETA(DisplayName = "None"),
	Vanguard UMETA(DisplayName = "Vanguard"),
	Flanker  UMETA(DisplayName = "Flanker"),
	Support  UMETA(DisplayName = "Support")
};

USTRUCT(BlueprintType)
struct FSquadSlotAssignment
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<AActor> Member = nullptr;

	UPROPERTY(BlueprintReadOnly)
	ESquadRole Role = ESquadRole::None;

	UPROPERTY(BlueprintReadOnly)
	FVector TargetSlotLocation = FVector::ZeroVector;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSquadUpdated, const TArray<FSquadSlotAssignment>&, Assignments);
