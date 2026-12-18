#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Squad/SquadTypes.h"
#include "SquadMemberInterface.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class USquadMemberInterface : public UInterface
{
	GENERATED_BODY()
};

class ISquadMemberInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Squad")
	void OnSquadAssignmentUpdated(ESquadRole NewRole, FVector SlotLocation, AActor* TargetActor);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Squad")
	void OnSquadAlertEntered(AActor* TargetActor);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Squad")
	void OnSquadMemberDied();
};

