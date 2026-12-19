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

	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		const float NewHealth = FMath::Clamp(GetHealth(), 0.0f, GetMaxHealth());
		SetHealth(NewHealth);

		if (NewHealth <= 0.0f)
		{
			if (UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent())
			{
				if (AActor* Avatar = ASC->GetAvatarActor(); Avatar && Avatar->Implements<USquadMemberInterface>())
				{
					ISquadMemberInterface::Execute_OnSquadMemberDied(Avatar);
				}
			}
		}
	}
}
