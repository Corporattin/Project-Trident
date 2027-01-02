#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "MarineEnvironment.h"
#include "Traffic.h"
#include "Watch.h"
#include "Campaign.h"
#include "Pacific.h"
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
    void DrawPacific(const class AStudyPawn* View);
    void DrawCampaign(const class AStudyPawn* View);
    void DrawRegional(const class AStudyPawn* View,float X);
    void DrawWatch(class AStudyPawn* View);
    void DrawTraffic(const class AStudyPawn* View);
    void DrawWeather(const class AStudyPawn* View);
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
    Trident::Simulation* Sim=nullptr;
    int32 Index=0;
    bool Follow=false,Trial=false,Resume=false,Probe=false,WeatherTrial=false;
    Pacific::Chart Theatre;
    UPROPERTY()
    TObjectPtr<class UProceduralMeshComponent> Island;
    UPROPERTY()
    TMap<int,TObjectPtr<class UProceduralMeshComponent>> LocalHulls;
    FVector2D LandOrigin{-999,-999};
    Trident::Sample LocalAir;
    Trident::Helm LocalHelm;
    void BuildIsland(FVector2D Origin);
    void LocalView();
    void LeaveLocal();
    void LocalStep();
    bool LocalTest=false,PortView=false;
    TArray<FVector> PortSites;
    UPROPERTY()
    TObjectPtr<class UTexture2D> Relief;
    bool PacificTest=false,PacificFilm=false;
    void PacificStep();
    void LoadPacific();
    Wake::Desk Command;
    UPROPERTY()
    TObjectPtr<class UWakeDesk> WatchMenu;
    UPROPERTY()
    TObjectPtr<class UWakeSession> Live;
    bool OnBridge=false,LargePrint=false,ShowHelp=false;
    int LivePhase=0,LiveSeed=17,WatchFrame=0,HoldFrames=0;
    FString TestRoot;
    double LastWatchFrame=0;
    FString FrameRows;
    TCHAR Confirm=0;
    void OpenWatch();
    void WatchAction(TCHAR Key);
    void WatchInput();
    void LiveStep();
    bool CampaignTrial=false;
    int LedgerPhase=0;
    void LedgerStep();
    void CampaignStep();
    bool LoadEnvironment();
    bool CheckEnvironment();
    void WeatherStep();
    FCivilTraffic Fleet;
    FWatch Watch;
    FString PackStamp;
    bool Audit=false,ScaleRun=false,Exercise=false;
    bool RunAudit(bool Restart);
    void ScaleStep();
    void ExerciseStep();
    TArray<double> GameTimes,RenderTimes;
    TArray<AActor*> StressShips;
    double ScaleStart=0,TickCost=0;
    int64 MissStart=0;
    bool WatchTrial=false,Bridge=false,Truth=false,Centered=true;
    bool DockLeft=false,WatchFilm=false;
    int PanelWidth=325,Filter=0,Ordering=0;
    TArray<int> VisibleReports() const;
    int UsedSlots(bool Air) const;
    bool FitsStores(const FWatch& Candidate) const;
    void FilmStep();
    int Desk=0,Drone=0,Page=0;
    double Turntable=32;
    TArray<FDroneCard> Drones;
    TArray<FWatchButton> Buttons;
    bool LoadDrones();
    void WatchStep();
    void Dispatch(int Code);
    void ClickWatch(double X,double Y);
    bool TrafficTrial=false, ShowTraffic=true, TrafficFilm=false;
    FString FilmTitle,FilmNote;
    int SelectedTrip=400000, MeshBudget=12;
    UPROPERTY()
    TMap<int,TObjectPtr<class UProceduralMeshComponent>> Models;
    bool LoadModel(UProceduralMeshComponent* Mesh,const FString& File);
    void SyncFleet();
    UPROPERTY()
    TMap<FString,TObjectPtr<class UInstancedStaticMeshComponent>> FleetGroups;
    TMap<FString,TArray<FTransform>> Placements;
    TMap<int,int> PreviousDetail;
    int GroupedCount=0,DetailMode=1;
    bool RevealSelection=false,RawCrowd=false,Contrast=false,Steady=false,Guide=false;
    bool InView(FVector Point,double Length) const;
    int HullLevel(double Pixels,int Previous) const;
    void GroupHull(const FString& Kind,int Level,const FTransform& Pose);
    void SubmitFleet(FLinearColor Tint,double Visibility);
    double FixedHeading=0;
    void GuideToggle();
    void Preferences(bool Save);
    bool Catalog=false;
    double Flyby=0;
    void TrafficStep();
    void FleetStep();
    bool FieldTrial=false;
    int Overlay=0, Preview=0, Arrival=-1, LastForecast=-1, ForecastMode=-1, ForecastOrder=-1;
    double ForecastFuel=0;
    Trident::GeoPoint PreviewPoint{};
    void FieldStep();
    void SelectWeather(int Mode,int Elapsed);
    Trident::Sample ProbeSample() const;
    FString Notice;
    FVector ShipLLH;
    UPROPERTY()
    TObjectPtr<class UProceduralMeshComponent> Ship;
    double SeaHeight(double T) const;
    double ThroughWater() const { return Sim->MilliKnots()*.001; }
    double DistanceM() const { return Sim->DistanceM(); }
    FVector WorldPoint(FVector LLH) const;
    void InitTrip();
    void Advance(double Dt);
    void PlaceShip();
    void TrialStep();
    UPROPERTY()
    TObjectPtr<class UProceduralMeshComponent> Ocean;
    double Hs=0, Roll=0, Pitch=0, Heave=0;
    int32 LastMode=-1, LastSpeed=-1;
    double LastOceanTime=-1;
    int64 LastUnits=-1;
    int32 LastOffset=0;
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
