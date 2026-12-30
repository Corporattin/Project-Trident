#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "WorldStudy.generated.h"

class ACesiumGeoreference;
class ACesium3DTileset;

UCLASS()
class AWorldStudyMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AWorldStudyMode();
};

UCLASS()
class AStudyHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

UCLASS()
class AStudyPawn : public APawn
{
    GENERATED_BODY()
public:
    AStudyPawn();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    FVector Eye = FVector::ZeroVector;
    float Progress() const;
    int32 VisibleMeshes() const;
    FString Problem;

private:
    UPROPERTY()
    TObjectPtr<ACesiumGeoreference> Reference;

    UPROPERTY()
    TObjectPtr<ACesium3DTileset> Terrain;

    void FrameLocation();
    void ReadControls(float DeltaSeconds);
    void TestStep();
    bool bSmoke = false;
    int32 Step = 0;
    double ReadyAt = 0;
    double Deadline = 0;
};
