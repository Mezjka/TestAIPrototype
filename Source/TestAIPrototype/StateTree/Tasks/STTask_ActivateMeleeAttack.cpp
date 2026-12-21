#include "StateTree/Tasks/STTask_ActivateMeleeAttack.h"
#include "AIController.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "Abilities/GameplayAbility.h"
#include "StateTreeExecutionContext.h"

EStateTreeRunStatus FSTTask_ActivateMeleeAttack::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

	if (!InstanceData.AIController || !InstanceData.AbilityClass)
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

	InstanceData.AIController->SetFocus(InstanceData.TargetActor);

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

	const bool bActivated = ASC->TryActivateAbilityByClass(InstanceData.AbilityClass);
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
