#include "Combat/CombatAttributeSet.h"
#include "GameplayEffectExtension.h"
#include "AbilitySystemComponent.h"
#include "Squad/SquadMemberInterface.h"

UCombatAttributeSet::UCombatAttributeSet()
{
	InitMaxHealth(100.0f);
	InitHealth(100.0f);
}

void UCombatAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute != GetHealthAttribute())
	{
		return;
	}

	const float ClampedHealth = FMath::Clamp(GetHealth(), 0.0f, GetMaxHealth());
	SetHealth(ClampedHealth);

	if (ClampedHealth > 0.0f)
	{
		return;
	}

	UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
	AActor* Avatar = ASC ? ASC->GetAvatarActor() : nullptr;
	if (Avatar && Avatar->Implements<USquadMemberInterface>())
	{
		ISquadMemberInterface::Execute_OnSquadMemberDied(Avatar);
	}
}
