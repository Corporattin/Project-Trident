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
    if(Resume && (!Restore(FPaths::ProjectSavedDir()/TEXT("Trial.u1"))||Seconds!=57600||Units!=1015384699LL))
        Problem=TEXT("Checkpoint restart failed");
}

double AStudyPawn::SeaHeight(double T) const
{
    const double Heights[]={1.25+4.65*exp(-FMath::Square((T/3600.-16.)/4.5)),.38,2.7,6.4};
    return Heights[SeaMode];
}

int32 AStudyPawn::MilliKnots() const
{
    // Equilibrium with limited reserve. The engine recovers some added wave drag.
    const double H=SeaHeight(Seconds);
    const double Excess=FMath::Max(0.,H*H-.38*.38);
    const double Drag=1+.0105*Excess;
    return FMath::RoundToInt(1000.*Speed*pow((1+.0017*Excess)/Drag,1./3.));
}

void AStudyPawn::Advance(double Dt)
{
    if(!Running)return;
    Fraction+=Dt*Rates[Rate];
    // One unit is one thousandth of a knot-second. Only whole simulation seconds affect position.
    while(Fraction>=1 && DistanceM()<Track.Last().Z)
    {
        Units+=MilliKnots();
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

FVector AStudyPawn::Route(double M) const
{
    int I=Index;
    while(I>0 && Track[I].Z>M)--I;
    while(I+2<Track.Num() && Track[I+1].Z<=M)++I;
    const FVector A=Track[I],B=Track[I+1];
    FVector L=FMath::Lerp(A,B,FMath::Clamp((M-A.Z)/(B.Z-A.Z),0.,1.));
    L.Z=0;
    return L;
}

void AStudyPawn::PlaceShip()
{
    if(!Ship||!Problem.IsEmpty())return;
    const double M=DistanceM()+Fraction*ThroughWater()*1852/3600;
    while(Index+2<Track.Num() && Track[Index+1].Z<=M)++Index;
    ShipLLH=Route(M);
    const FVector P=WorldPoint(ShipLLH);
    const FVector Up=(WorldPoint(ShipLLH+FVector(0,0,10))-P).GetSafeNormal();
    const FVector F=FVector::VectorPlaneProject(WorldPoint(Route(M+240))-WorldPoint(Route(M-240)),Up).GetSafeNormal();
    Observer=FRotator(Elevation,Orbit,0).Vector()*Range;
    UpdateOcean(P,F,Up);
    if(Follow)
    {
        const FVector Offset=(F*Observer.X+FVector::CrossProduct(Up,F)*Observer.Y+Up*Observer.Z)*100;
        SetActorLocationAndRotation(P+Offset,FRotationMatrix::MakeFromXZ(-Offset,Up).Rotator());
    }
}

bool AStudyPawn::Store(const FString& File)
{
    FString Body=FString::Printf(TEXT("KCP3 %d %lld %d %d %d"),Seconds,Units,Speed,Rate,SeaMode);
    FString Temp=File+TEXT(".tmp");
    return FFileHelper::SaveStringToFile(Body+FString::Printf(TEXT(" %u"),FCrc::StrCrc32(*Body)),*Temp)
        && IFileManager::Get().Move(*File,*Temp,true);
}

bool AStudyPawn::Restore(const FString& File)
{
    FString Body;
    TArray<FString> V;
    if(!FFileHelper::LoadFileToString(Body,*File))return false;
    const int32 Fields=Body.ParseIntoArray(V,TEXT(" "));
    const bool Old=Fields==6 && V[0]==TEXT("KCP1");
    int32 Mode=0;
    const bool Current=Fields==7 && V[0]==TEXT("KCP3");
    if(!Old && (Fields!=7||(!Current && V[0]!=TEXT("KCP2"))||!LexTryParseString(Mode,*V[5])||Mode<0||Mode>3))return false;
    int32 T,S,K;
    int64 D;
    if(!LexTryParseString(T,*V[1])||!LexTryParseString(D,*V[2])||!LexTryParseString(S,*V[3])||!LexTryParseString(K,*V[4]))return false;
    const FString Payload=Old ? FString::Printf(TEXT("KCP1 %d %lld %d %d"),T,D,S,K)
        : FString::Printf(TEXT("%s %d %lld %d %d %d"),*V[0],T,D,S,K,Mode);
    if(Body!=Payload+FString::Printf(TEXT(" %u"),FCrc::StrCrc32(*Payload)) || T<0||D<(Current?800LL:1LL)*T||D>(Current?24000LL:24LL)*T||
        D>(Track.Last().Z*3600/1852+24)*(Current?1000:1)||S<1||S>24||K<0||K>=6)return false;
    SeaMode=Mode; Seconds=T; Units=Current?D:D*1000; Speed=S; Rate=K; Running=false; Fraction=0; Index=0;
    return true;
}

void AStudyPawn::TrialStep()
{
    const double Now=FPlatformTime::Seconds();
    if(Now>Deadline){Problem=TEXT("Trial timeout");return;}
    if(!Follow && (Progress()<99.9f||VisibleMeshes()==0))return;
    if(FParse::Param(FCommandLine::Get(),TEXT("OceanClip")))
    {
        if(Step==0)
        {
            Follow=true; Seconds=120; Units=Seconds*18000LL;
            Running=true; Rate=0; Notice=TEXT("Caribbean passage    /    Heavy swell");
            ReadyAt=Now; ++Step; return;
        }
        if(Now-ReadyAt<3||FScreenshotRequest::IsScreenshotRequested())return;
        if(Step>720)
        {
            FPlatformMisc::RequestExit(false);return;
        }
        const int Scene=(Step-1)/120;
        const double T=((Step-1)%120)/120.;
        if((Step-1)%120==0){
            const int Times[]={120,100181,57600,57607,20200,57619};
            Index=0; Fraction=0; Seconds=Times[Scene]; Units=Seconds*18000LL;
            SeaMode=Scene<2?0:Scene==4?2:3;
            // Find a naturally occurring impact in the first storm minute.
            if(Scene==2){
                Follow=false;
                double Peak=0;
                int Best=57600;
                for(int J=57600;J<57660;J++){
                    Seconds=J; Units=J*18000LL;
                    PlaceShip();
                    if(Impact>Peak){Best=J; Peak=Impact;}
                }
                Follow=true; Index=0;
                Seconds=Best-2; Units=Seconds*18000LL;
            }
        }
        if(Scene==0){Orbit=4+32*T;Elevation=5;Range=344-76*T;}
        if(Scene==1){Orbit=22-22*T;Elevation=38-12*T;Range=540;}
        if(Scene==2){Orbit=54+44*T;Elevation=6;Range=232;}
        if(Scene==3){Orbit=125+37*T;Elevation=16+8*T;Range=360+80*T;}
        if(Scene==4){Orbit=146-29*T;Elevation=9+4*T;Range=204+45*T;}
        if(Scene==5){Orbit=108+14*T;Elevation=2.5+1.1*T;Range=355;}
        if(Scene==2 && Step%12==0)UE_LOG(LogTemp,Display,TEXT("Bow impact %.2f"),Impact);
        Notice=Scene==4?TEXT("Trade wind swell"):Scene==0?TEXT("Kingston departure"):Scene==1?TEXT("Turn toward Colon"):TEXT("Caribbean storm");
        Advance(1./24);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Spectrum%03d.png"),Step),false,false);
        ++Step;
        return;
    }
    if(!ReadyAt) ReadyAt=Now;
    if(Now-ReadyAt<2)return;
    ReadyAt=0;
    const FString File=FPaths::ProjectSavedDir()/TEXT("Trial.u1");
    if(Step==0)
    {
        if(!Resume)
        {
            const FString Legacy=File+TEXT(".legacy");
            for(const FString& Body : {FString(TEXT("KCP1 100 1800 18 0")),FString(TEXT("KCP2 100 1800 18 0 0"))}){
                FFileHelper::SaveStringToFile(Body+FString::Printf(TEXT(" %u"),FCrc::StrCrc32(*Body)),*Legacy);
                if(!Restore(Legacy)||Units!=1800000||Seconds!=100){Problem=TEXT("Legacy voyage migration failed");return;}
            }
            Units=0; Seconds=0;
            ReadControls(0,EKeys::Up);
            if(Speed!=19){Problem=TEXT("Speed control failed");return;}
            ReadControls(0,EKeys::Down);
            ReadControls(0,EKeys::SpaceBar);
            for(int J=0;J<57600;J++) Advance(1);
            if(Units!=1015384699LL||Seconds!=57600){Problem=TEXT("1x clock failed");return;}
            Units=0; Seconds=0;
            ReadControls(0,EKeys::Tab);
            ReadControls(0,EKeys::Tab);
            for(int J=0;J<960;J++)Advance(1);
            ReadControls(0,EKeys::SpaceBar);
            Advance(100);
            ReadControls(0,EKeys::F5);
            if(Running||Units!=1015384699LL||Notice!=TEXT("Checkpoint saved")){Problem=TEXT("Trial save failed");return;}
            const FString Broken=File+TEXT(".bad");
            FFileHelper::SaveStringToFile(TEXT("KCP1 0 0 1 1 1"),*Broken);
            if(Restore(Broken)||Store(Broken/TEXT("child"))||Units!=1015384699LL){Problem=TEXT("Failure guard failed");return;}
        }
        Notice=Resume?TEXT("Checkpoint restored"):TEXT("Checkpoint saved");
        ReadControls(0,EKeys::V);
        if(!Follow){Problem=TEXT("Follow control failed");return;}
    }
    if(!Resume && Step>=2 && Step<=7)
    {
        if(Step==2) ReadControls(0,EKeys::H);
        if(Step==3||Step==5||Step==7)
        {
            const TCHAR* Name=Step==3?TEXT("Calm"):Step==5?TEXT("Storm"):TEXT("Slow");
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString(Name).Append(TEXT(".png")),false,false);
        }
        if(Step==4){ReadControls(0,EKeys::H); ReadControls(0,EKeys::H);}
        if(Step==6)Speed=4;
        ++Step; return;
    }
    if(!Resume && Step==8)
    {
        const double LowPower=ShaftMW;
        ReadControls(1,EKeys::D);
        ReadControls(5,EKeys::Q);
        ReadControls(5,EKeys::W);
        if(Orbit<160||Range!=175||Elevation!=86){Problem=TEXT("Orbit or zoom limit failed");return;}
        ReadControls(5,EKeys::E);
        ReadControls(5,EKeys::S);
        if(Range!=1800||Elevation!=2){Problem=TEXT("Reverse camera limit failed");return;}
        Speed=18;
        PlaceShip();
        const double StormPower=ShaftMW;
        const double Rough=ThroughWater();
        UE_LOG(LogTemp,Display,TEXT("Storm speed %.3f at 18 ordered"),Rough);
        if(Rough>=17||Rough<=14){Problem=TEXT("Wave resistance speed failed");return;}
        SeaMode=1;
        PlaceShip();
        if(ThroughWater()!=18||StormPower<=ShaftMW||ShaftMW<=LowPower||!Coast||!Coast->GetNumSections())
        {Problem=TEXT("Resistance or terrain failed");return;}
        Seconds=100181; Units=Seconds*18000LL;
        PlaceShip();
        if(Bend<100){Problem=TEXT("Wake lost previous course");return;}
        UE_LOG(LogTemp,Display,TEXT("U2b orbit, coast, wake, resistance passed %.2f MW storm"),StormPower);
        Index=0;
        Follow=false;
        double CalmRoll=0, PeakImpact=0;
        for(int Mode : {1,3})
        {
            SeaMode=Mode;
            double Sum=0, Squares=0, Rolls=0, Pitches=0, Heaves=0;
            for(int J=0;J<3600;J++)
            {
                Seconds=57600+J;
                if(!J){Index=0;Units=1015384699LL;}
                else Units+=MilliKnots();
                PlaceShip();
                PeakImpact=FMath::Max(PeakImpact,Impact);
                Sum+=SurfaceZ;
                Squares+=SurfaceZ*SurfaceZ;
                Rolls+=Roll*Roll; Pitches+=Pitch*Pitch; Heaves+=Heave*Heave;
            }
            double Measured=4*sqrt(Squares/3600-FMath::Square(Sum/3600));
            UE_LOG(LogTemp,Display,TEXT("SEA Hs=%.2f measured=%.3f RMS roll=%.3f pitch=%.3f heave=%.3f"),Hs,Measured,sqrt(Rolls/3600),sqrt(Pitches/3600),sqrt(Heaves/3600));
            if(!FMath::IsFinite(Measured+Rolls+Pitches+Heaves)||FMath::Abs(Measured-Hs)>.15*Hs||Pitches<=0||Heaves<=0||Rolls<=CalmRoll*4)
            {Problem=TEXT("Sea response failed");return;}
            CalmRoll=Rolls;
        }
        if(PeakImpact<.9){Problem=TEXT("No substantial bow impact");return;}
        if(!Restore(File)||SeaMode!=0){Problem=TEXT("Sea mode restore failed");return;}
        PlaceShip();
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
        if(Running||Seconds!=111480||DistanceM()<Track.Last().Z){Problem=TEXT("Arrival timing failed");return;}
    }
    if((Step==8&&!Resume)||Step==4)
    {
        UE_LOG(LogTemp,Display,TEXT("TRIDENT voyage passed %d seconds leg %d"),Seconds,Legs[Index]);
        FPlatformMisc::RequestExit(false);
    }
    ++Step;
}
