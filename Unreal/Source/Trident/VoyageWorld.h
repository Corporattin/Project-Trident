#pragma once
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "MarineEnvironment.h"
#include "VoyageWorld.generated.h"

UCLASS()
class UVoyageWorld : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    Trident::Simulation State;
};
