#include "WorldStudy.h"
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
    bSmoke = FParse::Param(FCommandLine::Get(), TEXT("TridentSmoke")) && !GetWorld()->IsPlayInEditor();
    Deadline = FPlatformTime::Seconds() + 180.0;
    GetWorld()->GetWorldSettings()->bEnableWorldBoundsChecks = false;
    ADirectionalLight* Sun = GetWorld()->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-82, 35, 0));
    Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sun->GetLightComponent()->SetCastShadows(false);
    Sun->GetLightComponent()->SetIntensity(4.f);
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

void AStudyPawn::ReadControls(float DeltaSeconds)
{
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!PC) return;
    if (PC->WasInputKeyJustPressed(EKeys::One)) Eye = Kingston;
    if (PC->WasInputKeyJustPressed(EKeys::Two)) Eye = Colon;
    if (PC->WasInputKeyJustPressed(EKeys::Three)) Eye = Basin;
    auto Held = [PC](const FKey& Key) { return PC->IsInputKeyDown(Key) ? 1.0 : 0.0; };
    double Wheel = PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
    Eye.Z = FMath::Clamp(Eye.Z * FMath::Exp((Held(EKeys::E)-Held(EKeys::Q))*DeltaSeconds - Wheel*.18), 20000., 1450000.);
    const double Speed = Eye.Z * DeltaSeconds / 150000.;
    Eye.Y = FMath::Clamp(Eye.Y + (Held(EKeys::W)-Held(EKeys::S))*Speed, 5.1, 19.9);
    Eye.X = FMath::Clamp(Eye.X + (Held(EKeys::D)-Held(EKeys::A))*Speed / FMath::Cos(FMath::DegreesToRadians(Eye.Y)), -89.9, -65.1);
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
        if (bSmoke) TestStep();
        return;
    }
    if (bSmoke) TestStep();
    else ReadControls(DeltaSeconds);
    FrameLocation();
}

void AStudyHUD::DrawHUD()
{
    Super::DrawHUD();
    const AStudyPawn* View = Cast<AStudyPawn>(GetOwningPawn());
    if (!Canvas || !View) return;
    const FLinearColor Ink(.29f, .92f, .82f);
    const FLinearColor Panel(.004f, .018f, .035f, .92f);
    DrawRect(Panel, 18, 18, 374, 73);
    DrawText(TEXT("TRIDENT     /     CARIBBEAN SURVEY"), Ink, 33, 29, nullptr, 1.25f);
    const FVector& P = View->Eye;
    const FString Status = FString::Printf(TEXT("%.3f N    %.3f W    %.0f km    |    %.0f%%"), P.Y, -P.X, P.Z/1000, View->Progress());
    DrawText(Status, FLinearColor::White, 33, 59, nullptr, 1.1f);
    DrawRect(Panel, 18, Canvas->SizeY-72, 640, 55);
    DrawText(TEXT("1  Kingston      2  Colon      3  Basin        WASD  Pan       Q/E or wheel  Zoom"), Ink, 32, Canvas->SizeY-65, nullptr, 1.12f);
    DrawText(TEXT("NOAA ETOPO 2022    /    60 arcsec    /    Regional preview only    /    Not for navigation"), FLinearColor::White, 32, Canvas->SizeY-43);
    if (!View->Problem.IsEmpty()) DrawText(View->Problem, FLinearColor::Yellow, 28, 110, nullptr, 1.5f);
}
