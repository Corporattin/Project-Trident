#include "WorldStudy.h"
#include "CesiumGeoreference.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Serialization/MemoryReader.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

static constexpr int Rates[]={1,10,60,600,3600,7200};

FVector AStudyPawn::WorldPoint(FVector P) const
{
    return Reference->TransformLongitudeLatitudeHeightPositionToUnreal(P);
}

void AStudyPawn::InitTrip()
{
    Resume=FParse::Param(FCommandLine::Get(),TEXT("TripResume"));
    Trial=Resume||FParse::Param(FCommandLine::Get(),TEXT("TripTest"));
    Problem=TEXT("Invalid voyage assets");
    TArray<FString> Lines;
    if(!FFileHelper::LoadFileToStringArray(Lines,*(FPaths::ProjectContentDir()/TEXT("Passage.csv"))) || Lines.Num()!=5054) return;
    for(const FString& Line:Lines)
    {
        TArray<FString> V;
        if(Line.ParseIntoArray(V,TEXT(","))!=5) return;
        FVector P(FCString::Atod(*V[1]),FCString::Atod(*V[2]),FCString::Atod(*V[0]));
        if(P.ContainsNaN() || (Track.Num() && P.Z<=Track.Last().Z)) return;
        Track.Add(P);
        Bearings.Add(FCString::Atod(*V[3]));
        Legs.Add(FCString::Atoi(*V[4]));
    }
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Merchant.dat")))) return;
    FMemoryReader R(Bytes);
    int32 Count=0;
    R<<Count;
    if(Count<1||Count>64)return;
    Ship=NewObject<UProceduralMeshComponent>(this);
    Ship->SetAbsolute(true,true,true);
    Ship->RegisterComponent();
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if(!Base)return;
    for(int32 Part=0;Part<Count;Part++)
    {
        int32 N=0,M=0;
        FLinearColor Color=FLinearColor::White;
        R<<N<<M<<Color.R<<Color.G<<Color.B;
        if(N<1||N>100000||M<3||M>500000||M%3||R.TotalSize()-R.Tell()<24*N+4*M)return;
        TArray<FVector> Pos,Normals;
        TArray<int32> Indices;
        for(int32 J=0;J<N;J++)
        {
            float A[6];
            R.Serialize(A,sizeof(A));
            Pos.Emplace(A[0],A[1],A[2]);
            Normals.Emplace(A[3],A[4],A[5]);
        }
        for(int32 J=0;J<M;J++)
        {
            int32 I=0; R<<I;
            if(I<0||I>=N)return;
            Indices.Add(I);
        }
        Ship->CreateMeshSection(Part,Pos,Indices,Normals,{},{},{},false);
        auto* Mat=UMaterialInstanceDynamic::Create(Base,this);
        Mat->SetVectorParameterValue(TEXT("Color"),Color);
        Ship->SetMaterial(Part,Mat);
    }
    Problem.Empty();
    Notice=TEXT("Space to depart");
    if(Resume && (!Restore(FPaths::ProjectSavedDir()/TEXT("Trial.u1"))||Seconds!=57600||Units!=1036800))
        Problem=TEXT("Checkpoint restart failed");
}

void AStudyPawn::Advance(double Dt)
{
    if(!Running)return;
    Fraction+=Dt*Rates[Rate];
    // One unit is one knot-second. Only whole simulation seconds affect position.
    while(Fraction>=1 && DistanceM()<Track.Last().Z)
    {
        Units+=Speed;
        ++Seconds;
        Fraction-=1;
    }
    if(DistanceM()>=Track.Last().Z)
    {
        Running=false;
        Fraction=0;
        Notice=TEXT("ARRIVED  /  Colon offshore");
    }
}

void AStudyPawn::PlaceShip()
{
    if(!Ship||!Problem.IsEmpty())return;
    while(Index+2<Track.Num() && Track[Index+1].Z<=DistanceM())++Index;
    const FVector A=Track[Index], B=Track[Index+1];
    ShipLLH=FMath::Lerp(A,B,FMath::Clamp((DistanceM()-A.Z)/(B.Z-A.Z),0.,1.));
    ShipLLH.Z=0;
    const FVector P=WorldPoint(ShipLLH);
    const FVector Up=(WorldPoint(ShipLLH+FVector(0,0,10))-P).GetSafeNormal();
    const FVector F=(WorldPoint(FVector(B.X,B.Y,0))-WorldPoint(FVector(A.X,A.Y,0))).GetSafeNormal();
    Ship->SetWorldLocationAndRotation(P,FRotationMatrix::MakeFromXZ(F,Up).Rotator());
    if(Follow)
    {
        const FVector Offset=(-F*210+FVector::CrossProduct(Up,F)*320+Up*255)*100;
        SetActorLocationAndRotation(P+Offset,FRotationMatrix::MakeFromXZ(-Offset,Up).Rotator());
    }
}

bool AStudyPawn::Store(const FString& File)
{
    FString Body=FString::Printf(TEXT("KCP1 %d %lld %d %d"),Seconds,Units,Speed,Rate);
    FString Temp=File+TEXT(".tmp");
    return FFileHelper::SaveStringToFile(Body+FString::Printf(TEXT(" %u"),FCrc::StrCrc32(*Body)),*Temp)
        && IFileManager::Get().Move(*File,*Temp,true);
}

bool AStudyPawn::Restore(const FString& File)
{
    FString Body;
    TArray<FString> V;
    if(!FFileHelper::LoadFileToString(Body,*File)||Body.ParseIntoArray(V,TEXT(" "))!=6||V[0]!=TEXT("KCP1"))return false;
    int32 T,S,K;
    int64 D;
    if(!LexTryParseString(T,*V[1])||!LexTryParseString(D,*V[2])||!LexTryParseString(S,*V[3])||!LexTryParseString(K,*V[4]))return false;
    const FString Payload=FString::Printf(TEXT("KCP1 %d %lld %d %d"),T,D,S,K);
    if(Body!=Payload+FString::Printf(TEXT(" %u"),FCrc::StrCrc32(*Payload)) || T<0||D<T||D>24LL*T||
        D>Track.Last().Z*3600/1852+24||S<1||S>24||K<0||K>=6)return false;
    Seconds=T; Units=D; Speed=S; Rate=K; Running=false; Fraction=0; Index=0;
    return true;
}

void AStudyPawn::TrialStep()
{
    const double Now=FPlatformTime::Seconds();
    if(Now>Deadline){Problem=TEXT("Trial timeout");return;}
    if(Progress()<99.9f||VisibleMeshes()==0)return;
    if(!ReadyAt) ReadyAt=Now;
    if(Now-ReadyAt<2)return;
    ReadyAt=0;
    const FString File=FPaths::ProjectSavedDir()/TEXT("Trial.u1");
    if(Step==0)
    {
        if(!Resume)
        {
            ReadControls(0,EKeys::Up);
            if(Speed!=19){Problem=TEXT("Speed control failed");return;}
            ReadControls(0,EKeys::Down);
            ReadControls(0,EKeys::SpaceBar);
            for(int J=0;J<57600;J++) Advance(1);
            if(Units!=1036800||Seconds!=57600){Problem=TEXT("1x clock failed");return;}
            Units=0; Seconds=0;
            ReadControls(0,EKeys::Tab);
            ReadControls(0,EKeys::Tab);
            for(int J=0;J<960;J++)Advance(1);
            ReadControls(0,EKeys::SpaceBar);
            Advance(100);
            ReadControls(0,EKeys::F5);
            if(Running||Units!=1036800||Notice!=TEXT("Checkpoint saved")){Problem=TEXT("Trial save failed");return;}
            const FString Broken=File+TEXT(".bad");
            FFileHelper::SaveStringToFile(TEXT("KCP1 0 0 1 1 1"),*Broken);
            if(Restore(Broken)||Store(Broken/TEXT("child"))||Units!=1036800){Problem=TEXT("Failure guard failed");return;}
        }
        Notice=Resume?TEXT("Checkpoint restored"):TEXT("Checkpoint saved");
        ReadControls(0,EKeys::V);
        if(!Follow){Problem=TEXT("Follow control failed");return;}
    }
    if(Step==1||Step==3)
    {
        const FString Label=Step==3?TEXT("Arrival"):(Resume?TEXT("Resume"):TEXT("Transit"));
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/(Label+TEXT(".png")),false,false);
    }
    if(Step==2&&Resume)
    {
        ReadControls(0,EKeys::Two);
        ReadControls(0,EKeys::Up);
        ReadControls(0,EKeys::F9);
        if(Speed!=18||Running||Follow){Problem=TEXT("Load control failed");return;}
        for(int J=0;J<3;J++)ReadControls(0,EKeys::Tab);
        ReadControls(0,EKeys::SpaceBar);
        for(int J=0;J<640;J++) { Advance(1./64); PlaceShip(); }
        if(Running||Seconds!=109115||DistanceM()<Track.Last().Z){Problem=TEXT("Arrival timing failed");return;}
    }
    if((Step==2&&!Resume)||Step==4)
    {
        UE_LOG(LogTemp,Display,TEXT("TRIDENT voyage passed %d seconds leg %d"),Seconds,Legs[Index]);
        FPlatformMisc::RequestExit(false);
    }
    ++Step;
}
