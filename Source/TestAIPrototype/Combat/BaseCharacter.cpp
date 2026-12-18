#include "Combat/BaseCharacter.h"
#include "AbilitySystemComponent.h"
#include "Combat/CombatAttributeSet.h"
#include "Squad/SquadManagerSubsystem.h"

ABaseCharacter::ABaseCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AttributeSet = CreateDefaultSubobject<UCombatAttributeSet>(TEXT("AttributeSet"));
}

UAbilitySystemComponent* ABaseCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ABaseCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
	}

	if (bAutoRegisterInSquad)
	{
		if (USquadManagerSubsystem* SquadManager = GetWorld()->GetSubsystem<USquadManagerSubsystem>())
		{
			SquadManager->RegisterMember(this);
		}
	}
}

void ABaseCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bAutoRegisterInSquad)
	{
		if (USquadManagerSubsystem* SquadManager = GetWorld()->GetSubsystem<USquadManagerSubsystem>())
		{
			SquadManager->UnregisterMember(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void ABaseCharacter::OnSquadAssignmentUpdated_Implementation(ESquadRole NewRole, FVector SlotLocation, AActor* TargetActor)
{
	CurrentSquadRole = NewRole;
	CurrentSlotLocation = SlotLocation;
	CurrentSquadTarget = TargetActor;
}

void ABaseCharacter::OnSquadAlertEntered_Implementation(AActor* TargetActor)
{
	CurrentSquadTarget = TargetActor;
}

void ABaseCharacter::OnSquadMemberDied_Implementation()
{
	CurrentSquadRole = ESquadRole::None;
	CurrentSquadTarget = nullptr;
}