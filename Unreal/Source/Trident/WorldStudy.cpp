#include "WorldStudy.h"
#include "VoyageWorld.h"
#include "Camera/CameraComponent.h"
#include "Cesium3DTileset.h"
#include "CesiumGeoreference.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Engine/DirectionalLight.h"
#include "Components/LightComponent.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace
{
const FVector Kingston(-76.82, 17.96, 260000);
const FVector Colon(-79.90, 9.34, 260000);
const FVector Basin(-78.35, 13.65, 1220000);
}

AWorldStudyMode::AWorldStudyMode()
{
    DefaultPawnClass = AStudyPawn::StaticClass();
    HUDClass = AStudyHUD::StaticClass();
}

AStudyPawn::AStudyPawn()
{
    PrimaryActorTick.bCanEverTick = true;
    UCameraComponent* Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("SurveyCamera"));
    SetRootComponent(Camera);
    Camera->FieldOfView = 80;
}

void AStudyPawn::BeginPlay()
{
    Super::BeginPlay();
    Sim=&GetWorld()->GetSubsystem<UVoyageWorld>()->State;
    bSmoke = FParse::Param(FCommandLine::Get(), TEXT("TridentSmoke")) && !GetWorld()->IsPlayInEditor();
    Deadline = FPlatformTime::Seconds() + 180.0;
    GetWorld()->GetWorldSettings()->bEnableWorldBoundsChecks = false;
    Sun = GetWorld()->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-82, 35, 0));
    Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sun->GetLightComponent()->SetCastShadows(false);
    Sun->GetLightComponent()->SetIntensity(4.f);
    ADirectionalLight* Fill = GetWorld()->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-28, 45, 0));
    Fill->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Fill->GetLightComponent()->SetCastShadows(false);
    Fill->GetLightComponent()->SetIntensity(1.65f);
    Reference = ACesiumGeoreference::GetDefaultGeoreference(this);
    if (!Reference)
    {
        Problem = TEXT("Cesium georeference unavailable");
        return;
    }
    Reference->SetOriginLongitudeLatitudeHeight(FVector(Basin.X, Basin.Y, 0));
    // Validate the engine boundary with a known WGS84 position in metres.
    const FVector P = Reference->TransformLongitudeLatitudeHeightPositionToUnreal(Colon);
    const FVector Back = Reference->TransformUnrealPositionToLongitudeLatitudeHeight(P);
    if (!Colon.Equals(Back, 0.001))
    {
        Problem = TEXT("Colón coordinate round trip failed");
        return;
    }
    FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir() / TEXT("Corridor/tileset.json"));
    FPaths::NormalizeFilename(File);
    if (!FPaths::FileExists(File))
    {
        Problem = TEXT("Missing Content/Corridor/tileset.json");
        return;
    }
    File.ReplaceInline(TEXT("%"), TEXT("%25"));
    File.ReplaceInline(TEXT(" "), TEXT("%20"));
    File.ReplaceInline(TEXT("#"), TEXT("%23"));
    const FTransform Placement = FTransform::Identity;
    Terrain = GetWorld()->SpawnActorDeferred<ACesium3DTileset>(ACesium3DTileset::StaticClass(), Placement);
    if (!Terrain)
    {
        Problem = TEXT("Could not create tileset");
        return;
    }
    Terrain->SetGeoreference(TSoftObjectPtr<ACesiumGeoreference>(Reference.Get()));
    Terrain->SetTilesetSource(ETilesetSource::FromUrl);
    Terrain->SetUrl(TEXT("file:///") + File);
    Terrain->SetCreatePhysicsMeshes(false);
    Terrain->FinishSpawning(Placement);
    Eye = bSmoke ? Kingston : Basin;
    InitTrip();
    if((!Trial||TrafficTrial)&&!bSmoke&&Problem.IsEmpty())SelectWeather(Trident::Front,0);
    FrameLocation();
    UE_LOG(LogTemp, Display, TEXT("TRIDENT WGS84 round trip passed. Local terrain %s"), *File);
}

void AStudyPawn::FrameLocation()
{
    // Cesium LLH is longitude, latitude, ellipsoid metres. Unreal positions are cm.
    const auto Project = [this](const FVector& Point)
    {
        return Reference->TransformLongitudeLatitudeHeightPositionToUnreal(Point);
    };
    if (Follow) return;
    const FVector Here = Project(Eye);
    const FVector Down = Project(FVector(Eye.X, Eye.Y, 0)) - Here;
    const FVector North = Project(Eye + FVector(0, 0.001, 0)) - Here;
    SetActorLocationAndRotation(Here, FRotationMatrix::MakeFromXZ(Down, North).Rotator());
}

float AStudyPawn::Progress() const
{
    return Terrain ? Terrain->GetLoadProgress() : 0.f;
}

int32 AStudyPawn::VisibleMeshes() const
{
    if (!Terrain) return 0;
    TInlineComponentArray<UStaticMeshComponent*> Meshes(Terrain.Get());
    int32 Count = 0;
    for (const UStaticMeshComponent* Mesh : Meshes)
    {
        if (Mesh->IsRegistered() && Mesh->IsVisible() && Mesh->GetStaticMesh()) ++Count;
    }
    return Count;
}

void AStudyPawn::ReadControls(float DeltaSeconds, FKey Simulated)
{
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!PC) return;
    auto Press=[PC,Simulated](FKey Key){return Simulated.IsValid()?Simulated==Key:PC->WasInputKeyJustPressed(Key);};
    const FString File=FPaths::ProjectSavedDir()/(TrafficTrial?TEXT("Civil.u1"):FieldTrial?TEXT("Regional.u1"):WeatherTrial?TEXT("Weather.u1"):Trial?TEXT("Trial.u1"):TEXT("Passage.u1"));
    if(Press(EKeys::SpaceBar)) { Sim->Running=!Sim->Running; Notice=Sim->Running?TEXT("Voyage underway"):TEXT("Space to continue"); }
    if(Press(EKeys::Tab)) Sim->Rate=(Sim->Rate+1)%6;
    if(Press(EKeys::Up)) Sim->Speed=FMath::Min(24,Sim->Speed+1);
    if(Press(EKeys::Down)) Sim->Speed=FMath::Max(1,Sim->Speed-1);
    if(Press(EKeys::F5)) Notice=Store(File)?TEXT("Checkpoint saved"):TEXT("Save failed");
    if(Press(EKeys::F9)) Notice=Restore(File)?TEXT("Restored paused"):TEXT("No valid save");
    if(Sim->SeaMode>=Trident::Front){
        auto& N=Sim->Nav;
        if(Press(EKeys::T)){N.Manual=!N.Manual; N.Order=N.Heading; LastForecast=-1; Preview=0;}
        if(N.Manual)N.Order=fmod(360+N.Order+5*(int(Press(EKeys::Period))-int(Press(EKeys::Comma))),360.);
        if(!Follow&&Press(EKeys::Y)){Preview=(Preview+3)%27;LastForecast=-1;}
    }
    if(Press(EKeys::H)){Sim->SeaMode=Sim->SeaMode>=4?0:(Sim->SeaMode+1)%4; Sim->Offset=0; Notice=TEXT("Legacy sea preset");}
    if(Press(EKeys::P)) Probe=!Probe;
    if(Press(EKeys::B))SelectWeather(Trident::Buoy,108*3600);
    if(Press(EKeys::G))SelectWeather(Trident::Squall,0);
    if(Press(EKeys::M))SelectWeather(Trident::Front,Sim->Seconds);
    if(Press(EKeys::F))SelectWeather(Trident::Fog,16*3600);
    if(Press(EKeys::J))SelectWeather(Trident::DrySwell,16*3600);
    if(Press(EKeys::C))SelectWeather(Trident::Crosswind,16*3600);
    if(Press(EKeys::L))Overlay=(Overlay+1)%4;
    if(Sim->SeaMode>=4){
        if(Press(EKeys::K))SelectWeather(Sim->SeaMode,Sim->SeaMode>=Trident::Front?16*3600:Sim->SeaMode==4?108*3600:94*360);
        const int Jump=int(Press(EKeys::Right))-int(Press(EKeys::Left));
        if(Jump)SelectWeather(Sim->SeaMode,FMath::Clamp(Sim->Seconds+Sim->Offset+Jump*3600,0,Sim->SeaMode==5?239*360:239*3600));
    }
    if(Press(EKeys::N))ShowTraffic=!ShowTraffic;
    if(Press(EKeys::U)){
        const auto* Fix=Fleet.Active.FindByPredicate([&](const auto& C){return Fleet.Trips[C.Trip].Id==SelectedTrip;});
        if(Fix){Eye={Fix->LL.X,Fix->LL.Y,80000};Follow=false;ShowTraffic=true;}
    }
    if(Press(EKeys::I)){
        ShowTraffic=true;
        TArray<int> Candidates;
        for(int I=0;I<Fleet.Active.Num();I++){
            const auto& C=Fleet.Active[I];
            if((C.LL-FVector2D(Eye.X,Eye.Y)).Size()<Eye.Z/100000.)Candidates.Add(I);
        }
        Candidates.Sort([&](int A,int B){
            const FVector2D Center(Eye.X,Eye.Y);
            return (Fleet.Active[A].LL-Center).SizeSquared()<(Fleet.Active[B].LL-Center).SizeSquared();
        });
        if(Candidates.Num()){
            int Next=0;
            for(int J=0;J<Candidates.Num();J++)if(Fleet.Trips[Fleet.Active[Candidates[J]].Trip].Id==SelectedTrip)Next=(J+1)%Candidates.Num();
            SelectedTrip=Fleet.Trips[Fleet.Active[Candidates[Next]].Trip].Id;
        }
    }
    if(Press(EKeys::V)) Follow=!Follow;
    if(Press(EKeys::One)||Press(EKeys::Two)||Press(EKeys::Three)) Follow=false;
    if (Press(EKeys::One)) Eye = Kingston;
    if (Press(EKeys::Two)) Eye = Colon;
    if (Press(EKeys::Three)) Eye = Basin;
    auto Held = [PC](const FKey& Key) { return PC->IsInputKeyDown(Key) ? 1.0 : 0.0; };
    double Wheel = PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
    if(Follow)
    {
        float X=0,Y=0;
        if(PC->IsInputKeyDown(EKeys::RightMouseButton))PC->GetInputMouseDelta(X,Y);
        auto Axis=[&](FKey K){return Simulated.IsValid()?double(Simulated==K):Held(K);};
        Orbit+=X*.24+(Axis(EKeys::D)-Axis(EKeys::A))*DeltaSeconds*42;
        Elevation=FMath::Clamp(Elevation+Y*.2+(Axis(EKeys::W)-Axis(EKeys::S))*DeltaSeconds*30,2.,86.);
        Range=FMath::Clamp(Range*exp((Axis(EKeys::E)-Axis(EKeys::Q))*DeltaSeconds-Wheel*.15),175.,1800.);
        return;
    }
    Eye.Z = FMath::Clamp(Eye.Z * FMath::Exp((Held(EKeys::E)-Held(EKeys::Q))*DeltaSeconds - Wheel*.18), 20000., 1450000.);
    const double PanSpeed = Eye.Z * DeltaSeconds / 150000.;
    Eye.Y = FMath::Clamp(Eye.Y + (Held(EKeys::W)-Held(EKeys::S))*PanSpeed, 5.1, 19.9);
    Eye.X = FMath::Clamp(Eye.X + (Held(EKeys::D)-Held(EKeys::A))*PanSpeed / FMath::Cos(FMath::DegreesToRadians(Eye.Y)), -89.9, -65.1);
}

void AStudyPawn::TestStep()
{
    const double Now = FPlatformTime::Seconds();
    if (Now > Deadline && Problem.IsEmpty())
    {
        Problem = FString::Printf(TEXT("Timeout at step %d, progress %.1f, meshes %d"), Step, Progress(), VisibleMeshes());
    }
    if (!Problem.IsEmpty())
    {
        UE_LOG(LogTemp, Error, TEXT("TRIDENT: %s"), *Problem);
        FPlatformMisc::RequestExitWithStatus(false, 1);
        return;
    }
    if (Progress() < 99.9f || VisibleMeshes() == 0)
    {
        ReadyAt = 0;
        return;
    }
    if (ReadyAt == 0) ReadyAt = Now;
    if (Now - ReadyAt < 1.5) return;
    if (Step < 6 && Step % 2 == 0)
    {
        const FString Shot = FPaths::ProjectSavedDir() / FString::Printf(TEXT("Study%d.png"), Step/2);
        FScreenshotRequest::RequestScreenshot(Shot, false, false);
        UE_LOG(LogTemp, Display, TEXT("TRIDENT shot %d meshes=%d"), Step/2, VisibleMeshes());
    }
    else if (Step == 1) Eye = Colon;
    else if (Step == 3) Eye = Basin;
    else if (Step == 5)
    {
        UE_LOG(LogTemp, Display, TEXT("TRIDENT study passed"));
        FPlatformMisc::RequestExit(false);
    }
    ++Step;
    ReadyAt = 0;
}

void AStudyPawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Problem.IsEmpty())
    {
        if (bSmoke || Trial) TestStep();
        return;
    }
    if (bSmoke) TestStep();
    else if(Trial) TrialStep();
    else { ReadControls(DeltaSeconds); Advance(DeltaSeconds); }
    Fleet.Sample(Sim->Seconds+Sim->Fraction);
    PlaceShip();
    SyncFleet();
    FrameLocation();
}

void AStudyHUD::DrawHUD()
{
    Super::DrawHUD();
    const AStudyPawn* View = Cast<AStudyPawn>(GetOwningPawn());
    if (!Canvas || !View) return;
    if(View->Trial && FParse::Param(FCommandLine::Get(),TEXT("OceanClip")))return;
    const FLinearColor Ink(.29f, .92f, .82f);
    const FLinearColor Panel(.004f, .018f, .035f, .92f);
    if(!View->Problem.IsEmpty()){ DrawText(View->Problem,FLinearColor::Yellow,32,110);return; }
    if(!View->TrafficFilm)DrawWeather(View);
    const auto& T=View->Track;
    const FLinearColor Gold(1,.65,.18);
    if(!View->Follow)
    {
        auto Point=[&](FVector P){P.Z=0;return Project(View->WorldPoint(P));};
        FVector Prev=Point(T[0]);
        for(int i=1;i<T.Num();i++)
        {
            if(i%20 && i!=T.Num()-1 && View->Legs[i]==View->Legs[i-1])continue;
            FVector Next=Point(T[i]);
            DrawLine(Prev.X,Prev.Y,Next.X,Next.Y,i<=View->Index?Ink:Gold,2);
            if(View->Legs[i]!=View->Legs[i-1])DrawRect(Gold,Next.X-4,Next.Y-4,8,8);
            Prev=Next;
        }
        for(int i:{0,T.Num()-1})
        {
            FVector P=Point(T[i]);
            DrawRect(Panel,P.X+8,P.Y-12,98,24);
            DrawText(i?TEXT("COLON"):TEXT("KINGSTON"),Ink,P.X+16,P.Y-8);
        }
        FVector P=Point(View->ShipLLH);
        DrawRect(Panel,P.X-8,P.Y-8,16,16);
        DrawRect(Ink,P.X-5,P.Y-5,10,10);
        if(View->Sim->SeaMode>=Trident::Front){
            const auto& H=View->Sim->Nav;
            auto Arrow=[&](double Degrees,double Size,FLinearColor Tint){
                auto Fix=Trident::Move(H.Fix,Trident::AxisOf(Degrees)*1000);
                const auto D=(Point({Fix.Longitude,Fix.Latitude,0})-P).GetSafeNormal2D();
                const auto Tip=P+D*Size;
                DrawLine(P.X,P.Y,Tip.X,Tip.Y,Tint,2);
                for(int Sign:{-1,1})DrawLine(Tip.X,Tip.Y,Tip.X-7*D.X+Sign*4*D.Y,Tip.Y-7*D.Y-Sign*4*D.X,Tint,2);
            };
            Arrow(Trident::BearingOf(H.Ground),70,Gold);
            Arrow(H.Heading,45,Ink);
            if(View->Preview){
                const auto Pt=Point({View->PreviewPoint.Longitude,View->PreviewPoint.Latitude,0});
                DrawRect(Gold,Pt.X-5,Pt.Y-5,10,10);
            }
        }
    }
    if(View->ShowTraffic&&View->Sim->SeaMode>=Trident::Front)DrawTraffic(View);
    if(View->TrafficFilm)return;
    const int32 I=View->Index;
    const double Left=FMath::Max(0.,T.Last().Z-View->DistanceM())/1852.;

    DrawRect(Panel,18,18,395,157);
    DrawText(TEXT("TRIDENT    /    KINGSTON   >   COLON"),Ink,34,30,nullptr,1.25);
    DrawText(FString::Printf(TEXT("MV Meridian     %s   %dx    |    Leg %d / 4"),Left<=0?TEXT("ARRIVED"):View->Sim->Running?TEXT("UNDERWAY"):TEXT("PAUSED"),Trident::Rates[View->Sim->Rate],View->Legs[I]),Gold,34,58);
    if(View->Sim->SeaMode>=Trident::Front){
        using namespace Trident;
        const auto& H=View->Sim->Nav;
        const bool Valid=View->Arrival>0 && Left>0;
        const FString Eta=Valid?FString::Printf(TEXT("ETA  %.2f h"),FMath::Max(0,View->Arrival-View->Sim->Seconds)/3600.):FString(TEXT("ETA  --"));
        DrawText(FString::Printf(TEXT("%.1f NM left    %d kn ordered    %s"),Left,View->Sim->Speed,*Eta),Ink,34,81);
        DrawRect(Panel,18,View->Follow?248:218,395,216);
        const float Y0=View->Follow?256:226;
        auto Row=[&](int J,FString Text,FLinearColor Color){DrawText(Text,Color,34,Y0+J*22);};
        Row(0,H.Manual?FString::Printf(TEXT("HOLD HEADING   %05.1f T    , / .   Adjust"),H.Order):H.Blocked?FString(TEXT("TRACK INFEASIBLE")):FString(TEXT("HOLD TRACK    T   Switch steering")),Gold);
        Row(1,FString::Printf(TEXT("HDG  %05.1f T      STW  %.2f kn"),H.Heading,H.Speed/Knot),Ink);
        Row(2,FString::Printf(TEXT("COG  %05.1f T      SOG  %.2f kn    XTE  %+.0f m"),BearingOf(H.Ground),Length(H.Ground)/Knot,H.Cross),Gold);
        Row(3,FString::Printf(TEXT("Set %03.0f T   %.2f kn    Along track  %+.2f kn"),BearingOf(H.Set),Length(H.Set)/Knot,H.Along/Knot),Ink);
        Row(4,FString::Printf(TEXT("Apparent wind   %.1f kn   from %03.0f relative"),Length(H.Apparent)/Knot,fmod(720+BearingOf(H.Apparent*(-1))-H.Heading,360.)),Ink);
        Row(5,FString::Printf(TEXT("Drag    Waves %.0f kN     Air %+.0f kN"),H.WaveKN,H.AirKN),FLinearColor::White);
        Row(6,FString::Printf(TEXT("Fuel   %.0f kg/h    Used   %.2f t"),H.KgHour,H.Fuel*.001),FLinearColor::White);
        Row(7,Valid?FString::Printf(TEXT("Forecast total %.2f t    Age %d min"),View->ForecastFuel*.001,(View->Sim->Seconds-View->LastForecast)/60):FString(TEXT("Voyage forecast unavailable")),Gold);
        Row(8,View->Follow?TEXT("V   View route forecast"):TEXT("Y   Preview route +3 h steps    /    T   Helm"),Ink);
    }else DrawText(FString::Printf(TEXT("%.1f / %d kn    %03.0f deg    %.1f NM    ETA %.1f h"),Left>0?View->ThroughWater():0.,View->Sim->Speed,View->Bearings[I],Left,Left/View->ThroughWater()),FLinearColor::White,34,81);
    DrawText(FString::Printf(TEXT("%s    %.4f N   %.4f W"),*FTimespan::FromSeconds(View->Sim->Seconds).ToString(),View->ShipLLH.Y,-View->ShipLLH.X),Ink,34,103);
    DrawRect(FLinearColor(.1,.2,.25),34,128,352,4);
    DrawRect(Ink,34,128,352*(1-Left*1852/T.Last().Z),4);
    DrawText(Left<=0?FString(TEXT("Arrived offshore")):View->Notice,FLinearColor::White,34,143);
    DrawRect(Panel,18,175,395,43);
    const TCHAR* Names[]={TEXT("Auto"),TEXT("Calm"),TEXT("Swell"),TEXT("Storm"),TEXT("Buoy"),TEXT("Squall"),TEXT("Test"),TEXT("Front"),TEXT("Fog"),TEXT("Swell"),TEXT("Wind")};
    DrawText(FString::Printf(TEXT("H   %s    |    Hs %.2f m     Roll %+.1f    Pitch %+.1f"),Names[View->Sim->SeaMode],View->Hs,View->Roll,View->Pitch),Ink,34,185);
    if(View->Follow){
        DrawRect(Panel,18,218,395,30);
        DrawText(FString::Printf(TEXT("Estimated shaft power   %.1f MW"),View->ShaftMW),Ink,34,222);
    }

    float Y=Canvas->SizeY-72;
    DrawRect(Panel,18,Y,735,56);
    DrawText(TEXT("Space  Run / pause     Tab  Time rate     Up / Down  Knots     V  Follow / chart     F5  Save     F9  Load"),Ink,32,Y+8);
    DrawText(View->Follow?TEXT("RMB drag / WASD orbit     Wheel / Q E zoom     |    NOAA ETOPO 2022    Simulation only"):TEXT("1 Kingston   2 Colon   3 Basin    WASD pan    Q/E zoom     |    NOAA ETOPO 2022    Simulation only"),FLinearColor::White,32,Y+31);
}
