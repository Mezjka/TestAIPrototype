#include "StateTree/Tasks/STTask_ActivateMeleeAttack.h"
#include "AIController.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Abilities/GameplayAbility.h"
#include "StateTreeExecutionContext.h"

EStateTreeRunStatus FSTTask_ActivateMeleeAttack::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

	if (!InstanceData.AIController)
	{
		return EStateTreeRunStatus::Failed;
	}

	TArray<TSubclassOf<UGameplayAbility>> Candidates;
	Candidates.Reserve(InstanceData.AbilityClasses.Num() + 1);

	for (const TSubclassOf<UGameplayAbility>& AbilityClass : InstanceData.AbilityClasses)
	{
		if (AbilityClass)
		{
			Candidates.Add(AbilityClass);
		}
	}

	if (Candidates.IsEmpty() && InstanceData.AbilityClass)
	{
		Candidates.Add(InstanceData.AbilityClass);
	}

	if (Candidates.IsEmpty())
	{
		return EStateTreeRunStatus::Failed;
	}

	APawn* Pawn = InstanceData.AIController->GetPawn();
	if (!Pawn)
	{
		return EStateTreeRunStatus::Failed;
	}

	if (!InstanceData.TargetActor || InstanceData.TargetActor == Pawn)
	{
		return EStateTreeRunStatus::Failed;
	}

	if (InstanceData.TargetActor->ActorHasTag(FName(TEXT("Enemy"))))
	{
		return EStateTreeRunStatus::Failed;
	}

	IAbilitySystemInterface* ASCInterface = Cast<IAbilitySystemInterface>(Pawn);
	if (!ASCInterface)
	{
		return EStateTreeRunStatus::Failed;
	}

	UAbilitySystemComponent* ASC = ASCInterface->GetAbilitySystemComponent();
	if (!ASC)
	{
		return EStateTreeRunStatus::Failed;
	}

	const int32 RandomIndex = FMath::RandRange(0, Candidates.Num() - 1);
	const TSubclassOf<UGameplayAbility> ChosenAbility = Candidates[RandomIndex];

	InstanceData.AIController->SetFocus(InstanceData.TargetActor);

	const bool bActivated = ASC->TryActivateAbilityByClass(ChosenAbility);
	return bActivated ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Failed;
}

void FSTTask_ActivateMeleeAttack::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

	if (InstanceData.bClearFocusOnExit && InstanceData.AIController)
	{
		InstanceData.AIController->ClearFocus(EAIFocusPriority::Gameplay);
	}
}
