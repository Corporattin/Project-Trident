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
    TArray<FVector> Track;
    TArray<double> Bearings;
    TArray<int32> Legs;
    int32 Seconds=0, Speed=18, Rate=0, Index=0;
    int64 Units=0;
    bool Follow=false, Running=false, Trial=false, Resume=false;
    double Fraction=0;
    FString Notice;
    FVector ShipLLH;
    UPROPERTY()
    TObjectPtr<class UProceduralMeshComponent> Ship;
    double SeaHeight(double T) const;
    int32 MilliKnots() const;
    double ThroughWater() const { return MilliKnots()*.001; }
    double DistanceM() const { return Units*1852.0/3600000; }
    FVector WorldPoint(FVector LLH) const;
    void InitTrip();
    void Advance(double Dt);
    void PlaceShip();
    void TrialStep();
    UPROPERTY()
    TObjectPtr<class UProceduralMeshComponent> Ocean;
    double Hs=0, Roll=0, Pitch=0, Heave=0;
    int32 SeaMode=0, LastMode=-1, LastSpeed=-1;
    double LastOceanTime=-1;
    int64 LastUnits=-1;
    UPROPERTY()
    TObjectPtr<class UMaterialInstanceDynamic> Water;
    UPROPERTY()
    TObjectPtr<class UProceduralMeshComponent> Coast;
    UPROPERTY()
    TObjectPtr<class ADirectionalLight> Sun;
    double Orbit=127.215, Elevation=17.88, Range=417, ShaftMW=0, Bend=0, Impact=0;
    FVector Observer;
    FVector Route(double M) const;
    void BuildCoast();
    TSharedPtr<class FSpectralSea> Spectrum;
    double SurfaceZ=0;
    void UpdateOcean(FVector P, FVector F, FVector Up);
    TArray<FVector> Grid;
    TArray<int32> Faces;
    TArray<FVector2D> XY, Slope, State, Motion;
    bool Store(const FString& File);
    bool Restore(const FString& File);

private:
    UPROPERTY()
    TObjectPtr<ACesiumGeoreference> Reference;

    UPROPERTY()
    TObjectPtr<ACesium3DTileset> Terrain;

    void FrameLocation();
    void ReadControls(float DeltaSeconds, FKey Simulated = EKeys::Invalid);
    void TestStep();
    bool bSmoke = false;
    int32 Step = 0;
    double ReadyAt = 0;
    double Deadline = 0;
};
