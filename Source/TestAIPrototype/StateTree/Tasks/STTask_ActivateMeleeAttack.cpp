#include "StateTree/Tasks/STTask_ActivateMeleeAttack.h"
#include "AIController.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Abilities/GameplayAbility.h"
#include "StateTreeExecutionContext.h"

EStateTreeRunStatus FSTTask_ActivateMeleeAttack::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	AAIController* Controller = InstanceData.AIController;
	APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	AActor* Target = InstanceData.TargetActor;

	if (!Controller || !Pawn || !Target || Target == Pawn || Target->ActorHasTag(TEXT("Enemy")))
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

	IAbilitySystemInterface* ASCInterface = Cast<IAbilitySystemInterface>(Pawn);
	UAbilitySystemComponent* ASC = ASCInterface ? ASCInterface->GetAbilitySystemComponent() : nullptr;
	if (!ASC)
	{
		return EStateTreeRunStatus::Failed;
	}

	const TSubclassOf<UGameplayAbility> ChosenAbility = Candidates[FMath::RandRange(0, Candidates.Num() - 1)];
	Controller->SetFocus(Target);

	return ASC->TryActivateAbilityByClass(ChosenAbility)
		? EStateTreeRunStatus::Succeeded
		: EStateTreeRunStatus::Failed;
}

void FSTTask_ActivateMeleeAttack::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.bClearFocusOnExit && InstanceData.AIController)
	{
		InstanceData.AIController->ClearFocus(EAIFocusPriority::Gameplay);
	}
}
