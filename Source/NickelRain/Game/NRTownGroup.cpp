#include "Game/NRTownGroup.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"

ANRTownGroup::ANRTownGroup()
{
	PrimaryActorTick.bCanEverTick = false;
	Copies = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("Copies"));
	SetRootComponent(Copies);
	Copies->SetMobility(EComponentMobility::Static);
	Copies->SetCollisionEnabled(ECollisionEnabled::NoCollision); // the rules know what is solid
	Copies->SetCanEverAffectNavigation(false);
}

ANRTownFacts::ANRTownFacts()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}
