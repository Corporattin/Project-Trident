#include "WorldStudy.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/GameViewportClient.h"
#include "StaticMeshAttributes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Serialization/MemoryReader.h"

// Reuse the authored geometry and paint. Collapse vertices within a subpixel
// cell instead of substituting a generic shape for an identified vessel.
namespace {
UStaticMesh* MakeHull(UObject* Owner,const FString& Kind,int Level,UMaterialInterface* Material)
{
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/(TEXT("Fleet_")+Kind+TEXT(".dat")))))return nullptr;
    FMemoryReader R(Bytes);
    int Parts=0;R<<Parts;
    if(Parts<1||Parts>64)return nullptr;
    struct FCorner {FVector3f Pos,Normal;FVector4f Paint;};
    TArray<FCorner> Corners;
    TArray<int> Faces;
    FBox3f Bound(ForceInit);
    for(int Part=0;Part<Parts;Part++){
        int N=0,M=0;
        FVector4f Color(1,1,1,1);
        R<<N<<M<<Color.X<<Color.Y<<Color.Z;
        if(N<1||N>100000||M<3||M>500000||M%3||R.TotalSize()-R.Tell()<24*N+4*M)return nullptr;
        // UE encodes vertex paint to sRGB bytes on build. Preserve the original linear shader inputs.
        Color=FVector4f(FLinearColor::FromSRGBColor(FLinearColor(Color).ToFColor(false)));
        const int Start=Corners.Num();
        for(int I=0;I<N;I++){
            float A[6];R.Serialize(A,sizeof(A));
            FCorner V{{A[0],A[1],A[2]},{A[3],A[4],A[5]},Color};
            if(V.Pos.ContainsNaN()||V.Normal.ContainsNaN())return nullptr;
            Bound+=V.Pos;Corners.Add(V);
        }
        for(int I=0;I<M;I++){
            int J=0;R<<J;
            if(J<0||J>=N)return nullptr;
            Faces.Add(Start+J);
        }
    }
    const float Pitch=FMath::Max(1.f,Bound.GetSize().X/(Level==1?180.f:76.f));
    // Shared representatives close seams even between different paint sections.
    TMap<FIntVector,FVector3f> Points;
    for(auto& C:Corners){
        const auto P=C.Pos/Pitch;
        const FIntVector K(FMath::RoundToInt(P.X),FMath::RoundToInt(P.Y),FMath::RoundToInt(P.Z));
        if(auto* V=Points.Find(K))C.Pos=*V;else Points.Add(K,C.Pos);
    }
    FMeshDescription Data;
    FStaticMeshAttributes Attr(Data);Attr.Register();
    auto Positions=Attr.GetVertexPositions();
    auto Colors=Attr.GetVertexInstanceColors();
    auto Normals=Attr.GetVertexInstanceNormals();
    auto Tangents=Attr.GetVertexInstanceTangents();
    auto Signs=Attr.GetVertexInstanceBinormalSigns();
    auto UV=Attr.GetVertexInstanceUVs();UV.SetNumChannels(1);
    const auto Group=Data.CreatePolygonGroup();
    const FName Slot(TEXT("Hull"));
    Attr.GetPolygonGroupMaterialSlotNames()[Group]=Slot;
    for(int I=0;I<Faces.Num();I+=3){
        const auto A=Corners[Faces[I]].Pos,B=Corners[Faces[I+1]].Pos,C=Corners[Faces[I+2]].Pos;
        if(((B-A)^(C-A)).SizeSquared()<.001f)continue;
        TArray<FVertexInstanceID,TInlineAllocator<3>> Triangle;
        for(int J=0;J<3;J++){
            const auto& V=Corners[Faces[I+J]];
            const auto Vertex=Data.CreateVertex();Positions[Vertex]=V.Pos;
            const auto Id=Data.CreateVertexInstance(Vertex);
            Colors[Id]=V.Paint;Normals[Id]=V.Normal;
            FVector3f U,W;V.Normal.FindBestAxisVectors(U,W);
            Tangents[Id]=U;Signs[Id]=1;UV.Set(Id,0,FVector2f::ZeroVector);
            Triangle.Add(Id);
        }
        Data.CreateTriangle(Group,Triangle);
    }
    if(!Data.Triangles().Num())return nullptr;
    auto* Result=NewObject<UStaticMesh>(Owner);
    Result->GetStaticMaterials().Add(FStaticMaterial(Material,Slot
#if WITH_EDITORONLY_DATA
        ,Slot
#endif
    ));
    UStaticMesh::FBuildMeshDescriptionsParams Options;
    Options.bBuildSimpleCollision=false;Options.bFastBuild=true;
    Options.bAllowCpuAccess=false;Options.bCommitMeshDescription=false;
    if(!Result->BuildFromMeshDescriptions({&Data},Options))return nullptr;
    UE_LOG(LogTemp,Display,TEXT("Fleet detail %s L%d %d of %d triangles"),*Kind,Level,Data.Triangles().Num(),Faces.Num()/3);
    return Result;
}
}

bool AStudyPawn::InView(FVector Point,double Length) const
{
    FVector2D Size(1920,1080);
    if(auto* Client=GetWorld()->GetGameViewport())Client->GetViewportSize(Size);
    const FVector P=GetActorQuat().UnrotateVector(Point-GetActorLocation());
    const double Radius=Length*75+500;
    // Camera horizontal FOV is 80 degrees. Leave a margin for swells and panning.
    const double Half=FMath::Max(P.X,0.)*.92;
    return P.X> -Radius&&fabs(P.Y)<Half+Radius&&fabs(P.Z)<Half*Size.Y/FMath::Max(1.,Size.X)+Radius;
}
int AStudyPawn::HullLevel(double Pixels,int Previous) const
{
    const double Size=Pixels*(DetailMode==0?.72:DetailMode==2?1.4:1.);
    if(Size>(Previous==0?140:170))return 0;
    return Size>(Previous==1?47:57)?1:2;
}
void AStudyPawn::GroupHull(const FString& Kind,int Level,const FTransform& Pose)
{
    const FString Key=Kind+FString::FromInt(Level);
    if(!FleetGroups.Contains(Key)){
        auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M_TridentFleet.M_TridentFleet"));
        if(!Base){Problem=TEXT("Missing fleet material");return;}
#if WITH_EDITOR
        if(Trial)Base->EnsureIsComplete();
#endif
        auto* Hull=Kind==TEXT("lamp")?LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")):MakeHull(this,Kind,Level,Base);
        if(!Hull){Problem=TEXT("Invalid fleet geometry");return;}
        auto* Group=NewObject<UInstancedStaticMeshComponent>(this);
        Group->SetMobility(EComponentMobility::Movable);
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetCanEverAffectNavigation(false);Group->SetCastShadow(false);
        Group->SetStaticMesh(Hull);
        Group->SetMaterial(0,UMaterialInstanceDynamic::Create(Base,Group));
        Group->RegisterComponent();
        FleetGroups.Add(Key,Group);
    }
    Placements.FindOrAdd(Key).Add(Pose);
}
void AStudyPawn::SubmitFleet(FLinearColor Tint,double Visibility)
{
    GroupedCount=0;
    for(auto& Pair:FleetGroups){
        auto* Group=Pair.Value.Get();
        auto& P=Placements.FindOrAdd(Pair.Key);
        const int N=P.Num();
        const bool Lamp=Pair.Key.StartsWith(TEXT("lamp"));
        if(!Lamp)GroupedCount+=N;
        if(Group->GetInstanceCount()!=N){
            Group->ClearInstances();
            if(N)Group->AddInstances(P,false,true,false);
        }else if(N)Group->BatchUpdateInstancesTransforms(0,P,true,true,true);
        if(N){
            auto* Mat=CastChecked<UMaterialInstanceDynamic>(Group->GetMaterial(0));
            const auto Light=Pair.Key==TEXT("lamp0")?FLinearColor::Red:Pair.Key==TEXT("lamp1")?FLinearColor::Green:FLinearColor::White;
            Mat->SetVectorParameterValue(TEXT("Haze"),Lamp?Light*23:Tint);
            Mat->SetVectorParameterValue(TEXT("Loss"),FLinearColor(Lamp?1.:3.912/FMath::Max(1.,Visibility),0,0));
        }
        P.Reset();
    }
}
