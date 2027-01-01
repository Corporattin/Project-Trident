#include "WorldStudy.h"
#include "CesiumGeoreference.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Serialization/MemoryReader.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "Misc/SecureHash.h"

namespace {
FString ScenarioStamp()
{
    TArray<FString> Paths={TEXT("Traffic34.csv"),TEXT("Buoy42058.csv"),TEXT("Passage.csv"),TEXT("Caribbean.mask"),
        TEXT("Coasts.dat"),TEXT("Merchant.dat"),TEXT("Corridor/tileset.json"),TEXT("M_TridentSea.uasset"),TEXT("M_TridentHull.uasset")};
    for(int Y=10;Y<=20;Y+=5)for(int X=70;X<=90;X+=5)Paths.Add(FString::Printf(TEXT("Corridor/N%dW%d.glb"),Y,X));
    for(const TCHAR* Kind:{TEXT("bulk"),TEXT("coaster"),TEXT("container"),TEXT("feeder"),TEXT("fishing"),TEXT("lng"),
        TEXT("lpg"),TEXT("passenger"),TEXT("roro"),TEXT("tanker"),TEXT("tug")})Paths.Add(FString::Printf(TEXT("Fleet_%s.dat"),Kind));
    TArray<FString> Rows;
    if(!FFileHelper::LoadFileToStringArray(Rows,*(FPaths::ProjectContentDir()/TEXT("Drones.csv")))||Rows.Num()!=24)return {};
    Rows.Sort();
    FString Stamp=FString::Join(Rows,TEXT("|"));
    for(const auto& Path:Paths){
#if !WITH_EDITOR
        // Cooked materials use the asset registry. Keep packaged patrols in their own save domain.
        if(Path.EndsWith(TEXT(".uasset"))){
            const FString Asset=FPaths::GetBaseFilename(Path);
            if(!LoadObject<UMaterialInterface>(nullptr,*(TEXT("/Game/")+Asset+TEXT(".")+Asset)))return {};
            Stamp+=Path+TEXT(".cooked.1");
            continue;
        }
#endif
        TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/Path))||Bytes.IsEmpty())return {};
        Stamp+=Path+FSHA1::HashBuffer(Bytes.GetData(),Bytes.Num()).ToString();
    }
    return FSHA1::HashBuffer(*Stamp,Stamp.Len()*sizeof(TCHAR)).ToString();
}
}
FString FCivilTraffic::Ledger(double Time) const
{
    // The immutable pack owns future departures. Bind its derived queue and next transition.
    FString Waiting;
    double Next=1.e12;int NextId=-1;
    for(const auto& Trip:Trips){
        if(Trip.Arrive<=Time&&Time<Trip.Release)
            Waiting+=FString::Printf(TEXT("%d,%d,%.17g;"),Trip.Id,Trip.Hull,Trip.Release);
        for(double Event:{Trip.Legs[0].Begin,Trip.Arrive,Trip.Release,Trip.Legs.Last().End})
            if(Event>Time&&Event<Next){Next=Event;NextId=Trip.Id;}
    }
    return FString::Printf(TEXT("%d,%.17g,"),NextId,Next)+Waiting;
}


FVector AStudyPawn::WorldPoint(FVector P) const
{
    return Reference->TransformLongitudeLatitudeHeightPositionToUnreal(P);
}

void AStudyPawn::InitTrip()
{
    Resume=FParse::Param(FCommandLine::Get(),TEXT("TripResume"));
    Trial=Resume||FParse::Param(FCommandLine::Get(),TEXT("TripTest"));
    WeatherTrial=FParse::Param(FCommandLine::Get(),TEXT("WeatherTest"))||FParse::Param(FCommandLine::Get(),TEXT("WeatherResume"));
    FieldTrial=FParse::Param(FCommandLine::Get(),TEXT("FieldTest"))||FParse::Param(FCommandLine::Get(),TEXT("FieldResume"))||FParse::Param(FCommandLine::Get(),TEXT("FieldClip"));
    TrafficTrial=FParse::Param(FCommandLine::Get(),TEXT("TrafficTest"))||FParse::Param(FCommandLine::Get(),TEXT("TrafficResume"))||FParse::Param(FCommandLine::Get(),TEXT("TrafficCold"))||FParse::Param(FCommandLine::Get(),TEXT("TrafficClip"));
    Catalog=FParse::Param(FCommandLine::Get(),TEXT("FleetClip"));
    TrafficTrial|=Catalog;
    TrafficFilm=Catalog||FParse::Param(FCommandLine::Get(),TEXT("TrafficClip"));
    Trial|=WeatherTrial||FieldTrial||TrafficTrial;
    WatchFilm=FParse::Param(FCommandLine::Get(),TEXT("WatchFilm"));
    Audit=FParse::Param(FCommandLine::Get(),TEXT("U36Audit"))||FParse::Param(FCommandLine::Get(),TEXT("U36Restart"));
    ScaleRun=FParse::Param(FCommandLine::Get(),TEXT("U36Scale"));
    Exercise=FParse::Param(FCommandLine::Get(),TEXT("U36Exercise"));
    WatchTrial=Audit||ScaleRun||Exercise||WatchFilm||FParse::Param(FCommandLine::Get(),TEXT("WatchTest"))||FParse::Param(FCommandLine::Get(),TEXT("WatchResume"));
    Trial|=WatchTrial;
    Bridge=(!Trial||WatchTrial)&&!bSmoke;
    ShowTraffic=TrafficTrial;
    if(Bridge){
        PackStamp=ScenarioStamp();
        if(PackStamp.IsEmpty()){Problem=TEXT("Missing regional pack asset");return;}
    }
    if(!LoadDrones()){Problem=TEXT("Invalid uncrewed catalog");return;}
    Sim->Route.clear();
    if(!LoadEnvironment())return;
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
        Sim->Route.push_back({{P.X,P.Y},P.Z});
        Bearings.Add(FCString::Atod(*V[3]));
        Legs.Add(FCString::Atoi(*V[4]));
    }
    Ship=NewObject<UProceduralMeshComponent>(this);
    if(!LoadModel(Ship,TEXT("Merchant.dat")))return;
    if(!Fleet.Build(Sim->Weather)){Problem=TEXT("Invalid traffic schedule");return;}
    Problem.Empty();
    Notice=TEXT("Space to depart");
    if(Resume && (!Restore(FPaths::ProjectSavedDir()/TEXT("Trial.u1"))||Sim->Seconds!=57600||Sim->Units!=1015384699LL))
        Problem=TEXT("Checkpoint restart failed");
}

double AStudyPawn::SeaHeight(double T) const
{
    return Sim->At({ShipLLH.X,ShipLLH.Y},T).Values.Hs;
}

void AStudyPawn::Advance(double Dt)
{
    const auto Result=Sim->Advance(Dt,Track.Last().Z,[this](){Fleet.React(*Sim);if(Bridge)Watch.Scan(*Sim,Fleet);});
    if(Result==Trident::Simulation::Stop::Arrival)Notice=TEXT("ARRIVED  /  Colon offshore");
    if(Result==Trident::Simulation::Stop::Coverage)Notice=TEXT("Unsafe route or coverage limit. Paused.");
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
    const double M=Sim->SeaMode>=Trident::Front?DistanceM():DistanceM()+Sim->Fraction*ThroughWater()*1852/3600;
    while(Index>0 && Track[Index].Z>M)--Index;
    while(Index+2<Track.Num() && Track[Index+1].Z<=M)++Index;
    const bool Active=Sim->SeaMode>=Trident::Front;
    ShipLLH=Route(M);
    if(Active){
        const auto& N=Sim->Nav;
        const auto Fix=Trident::Move(N.Fix,N.Ground*Sim->Fraction);
        ShipLLH={Fix.Longitude,Fix.Latitude,0};
        if(N.Manual||N.Blocked){Arrival=-1; LastForecast=-1; Preview=0;}
        else if(LastForecast<0||Sim->Seconds-LastForecast>=1800||ForecastMode!=Sim->SeaMode||ForecastOrder!=Sim->Speed){
            Arrival=Sim->Forecast(Preview,PreviewPoint,ForecastFuel);
            if(Arrival<Sim->Seconds+Preview*3600)Preview=0;
            ForecastMode=Sim->SeaMode; ForecastOrder=Sim->Speed; LastForecast=Sim->Seconds;
        }
    }
    if(Catalog&&Follow){
        const auto* Fix=Fleet.Active.FindByPredicate([&](const auto& C){return Fleet.Trips[C.Trip].Id==SelectedTrip;});
        if(!Fix){Problem=TEXT("Camera lost voyage");return;}
        const auto Center=Trident::Move({Fix->LL.X,Fix->LL.Y},Trident::AxisOf(Fix->Course-90)*210);
        ShipLLH={Center.Longitude,Center.Latitude,0};
        Sim->Nav.Heading=Fix->Course;
        const auto Air=Sim->At({ShipLLH.X,ShipLLH.Y},Sim->Seconds);
        Sim->Nav.Ground=Trident::AxisOf(Fix->Course)*(Fix->Knots*Trident::Knot);
        Sim->Nav.Set=Air.Current.value_or(Trident::Flow{});
        Sim->Nav.WaterPath=(Sim->Nav.Ground-Sim->Nav.Set)*double(Sim->Seconds%3600);
        Ship->SetVisibility(false);
    }
    const FVector P=WorldPoint(ShipLLH);
    const FVector Up=(WorldPoint(ShipLLH+FVector(0,0,10))-P).GetSafeNormal();
    FVector F=FVector::VectorPlaneProject(WorldPoint(Route(M+240))-WorldPoint(Route(M-240)),Up).GetSafeNormal();
    if(Active){
        const auto Ahead=Trident::Move({ShipLLH.X,ShipLLH.Y},Trident::AxisOf(Sim->Nav.Heading)*100);
        F=FVector::VectorPlaneProject(WorldPoint({Ahead.Longitude,Ahead.Latitude,0})-P,Up).GetSafeNormal();
    }
    Observer=FRotator(Elevation,Orbit+(Steady&&Active?FixedHeading-Sim->Nav.Heading:0.),0).Vector()*Range;
    UpdateOcean(P,F,Up);
    if(Follow)
    {
        const FVector Offset=(F*Observer.X+FVector::CrossProduct(Up,F)*Observer.Y+Up*Observer.Z)*100;
        SetActorLocationAndRotation(P+Offset,FRotationMatrix::MakeFromXZ(-Offset,Up).Rotator());
    }
}

bool AStudyPawn::Store(const FString& File)
{
    const int32 Nanos=FMath::Clamp(int32(Sim->Fraction*1.e9),0,999999999);
    FString Body=FString::Printf(TEXT("KCP4 %d %lld %d %d %d %d %d %d %lld %d"),Sim->Seconds,Sim->Units,Sim->Speed,Sim->Rate,Sim->SeaMode,Sim->Offset,Trident::Revision,Trident::Seed,(int64)Trident::Epoch,Nanos);
    if(Sim->SeaMode>=Trident::Front){
        Body.ReplaceInline(TEXT("KCP4"),Bridge?TEXT("KCP8-35"):TEXT("KCP7-34b"));
        Body+=TEXT("|"); Body+=UTF8_TO_TCHAR(Sim->Nav.Encode().c_str());
        Body+=TEXT("|");Body+=Fleet.Encode();
        if(Bridge){Body+=TEXT("#");Body+=Watch.Encode();}
    }
    if(Bridge){
        if(PackStamp.IsEmpty()||PackStamp!=ScenarioStamp())return false;
        Body=FString::Printf(TEXT("KCP9-36~%s~%lld~%s~"),*PackStamp,(int64)Sim->Utc(Sim->Seconds),
            *Fleet.Ledger(Sim->Seconds+Nanos*1.e-9))+Body;
    }
    FString Temp=File+TEXT(".tmp");
    return FFileHelper::SaveStringToFile(Body+FString::Printf(TEXT(" %u"),FCrc::StrCrc32(*Body)),*Temp)
        && IFileManager::Get().Move(*File,*Temp,true);
}

bool AStudyPawn::Restore(const FString& File)
{
    FString Body;
    TArray<FString> V;
    if(IFileManager::Get().FileSize(*File)>2097152||!FFileHelper::LoadFileToString(Body,*File))return false;
    const bool Packed=Body.StartsWith(TEXT("KCP9-36~"));
    FString ExpectedUtc,ExpectedQueue;
    if(Packed){
        FString Payload,Check;
        TArray<FString> Parts;
        if(!Body.Split(TEXT(" "),&Payload,&Check,ESearchCase::CaseSensitive,ESearchDir::FromEnd)||
            Check!=FString::Printf(TEXT("%u"),FCrc::StrCrc32(*Payload))||Payload.ParseIntoArray(Parts,TEXT("~"),false)!=5||
            Parts[0]!=TEXT("KCP9-36")||PackStamp.IsEmpty()||Parts[1]!=PackStamp||ScenarioStamp()!=PackStamp)return false;
        ExpectedUtc=Parts[2];ExpectedQueue=Parts[3];
        Body=Parts[4]+FString::Printf(TEXT(" %u"),FCrc::StrCrc32(*Parts[4]));
    }
    Trident::Helm Saved;
    FString Maneuvers;
    FWatch Pending;
    const bool HasWatch=Body.StartsWith(TEXT("KCP8-35 "));
    const bool Modern=HasWatch||Body.StartsWith(TEXT("KCP7-34b "));
    const bool Dynamic=Modern||Body.StartsWith(TEXT("KCP5 "))||Body.StartsWith(TEXT("KCP6-34 "));
    if(Dynamic){
        FString Base,Checksum,Header,Data;
        if(!Body.Split(TEXT(" "),&Base,&Checksum,ESearchCase::CaseSensitive,ESearchDir::FromEnd)||
           Checksum!=FString::Printf(TEXT("%u"),FCrc::StrCrc32(*Base))||
           !Base.Split(TEXT("|"),&Header,&Data))return false;
        if(Modern){
            FString NavData;
            if(!Data.Split(TEXT("|"),&NavData,&Maneuvers))return false;
            if(HasWatch){
                FString TrafficData,Observations;
                if(!Maneuvers.Split(TEXT("#"),&TrafficData,&Observations)||!Pending.Decode(Observations)||!FitsStores(Pending))return false;
                Maneuvers=TrafficData;
                Header.ReplaceInline(TEXT("KCP8-35"),TEXT("KCP4"));
            }
            Data=NavData;
            Header.ReplaceInline(TEXT("KCP7-34b"),TEXT("KCP4"));
        }
        if(!Saved.Decode(TCHAR_TO_UTF8(*Data)))return false;
        Header.ReplaceInline(TEXT("KCP5"),TEXT("KCP4"));
        Header.ReplaceInline(TEXT("KCP6-34"),TEXT("KCP4"));
        Body=Header+FString::Printf(TEXT(" %u"),FCrc::StrCrc32(*Header));
    }
    const int32 Fields=Body.ParseIntoArray(V,TEXT(" "));
    const bool Old=Fields==6 && V[0]==TEXT("KCP1");
    int32 Mode=0;
    const bool Extended=Fields==12 && V[0]==TEXT("KCP4");
    const bool Current=Extended || (Fields==7 && V[0]==TEXT("KCP3"));
    int32 Offset=0,Nanos=0;
    if(Extended && (!LexTryParseString(Offset,*V[6])||!LexTryParseString(Nanos,*V[10])||Nanos<0||Nanos>=1000000000))return false;
    if(!Old && ((!Extended&&Fields!=7)||(!Current && V[0]!=TEXT("KCP2"))||!LexTryParseString(Mode,*V[5])||Mode<0||Mode==6||Mode>(Extended?Trident::Crosswind:3)))return false;
    int32 T,S,K;
    int64 D;
    if(!LexTryParseString(T,*V[1])||!LexTryParseString(D,*V[2])||!LexTryParseString(S,*V[3])||!LexTryParseString(K,*V[4]))return false;
    if((Mode<4 && Offset!=0)||T<0||T>3000000||Offset< -T||Offset>239*3600||
        !Sim->Weather.Query(Sim->Position(D*1852./3600000.),Trident::Epoch+T+Offset+Nanos*1.e-9,Mode,Trident::Revision,true).Valid())return false;
    const FString Payload=Extended?FString::Printf(TEXT("KCP4 %d %lld %d %d %d %d %d %d %lld %d"),T,D,S,K,Mode,Offset,Trident::Revision,Trident::Seed,(int64)Trident::Epoch,Nanos):Old ? FString::Printf(TEXT("KCP1 %d %lld %d %d"),T,D,S,K)
        : FString::Printf(TEXT("%s %d %lld %d %d %d"),*V[0],T,D,S,K,Mode);
    if(Body!=Payload+FString::Printf(TEXT(" %u"),FCrc::StrCrc32(*Payload)) || T<0||D<0||(!Dynamic&&(D<(Current?800LL:1LL)*T||D>(Current?24000LL:24LL)*T))||
        D>(Track.Last().Z*3600/1852+24)*(Current?1000:1)||S<1||S>24||K<0||K>=6)return false;
    if(Dynamic&&(Mode<Trident::Front||D>33000LL*T+1||!Sim->Weather.Query(Saved.Fix,Trident::Epoch+Offset+T,Mode).Valid()))return false;
    if(Packed&&(ExpectedUtc!=LexToString(int64(Trident::Epoch)+Offset+T)||ExpectedQueue!=Fleet.Ledger(T+Nanos*1.e-9)||
        (Mode>=Trident::Front&&!HasWatch)))return false;
    if(HasWatch&&!Pending.ValidAt(T,Fleet))return false;
    if(!Fleet.Decode(Maneuvers))return false;
    Fleet.Sample(T+Nanos*1.e-9);
    Watch=MoveTemp(Pending);Truth=false;ShowTraffic=TrafficTrial;Centered=true;Page=0;
    LastForecast=-1; Preview=0;
    Sim->Offset=Offset; Probe=Mode>=4; Sim->SeaMode=Mode; Sim->Seconds=T; Sim->Units=Current?D:D*1000; Sim->Speed=S; Sim->Rate=K; Sim->Running=false; Sim->Fraction=Nanos*1.e-9; Index=0;
    if(Dynamic)Sim->Nav=std::move(Saved);
    else if(Mode>=Trident::Front)Sim->StartHelm();
    return true;
}

void AStudyPawn::TrialStep()
{
    const double Now=FPlatformTime::Seconds();
    if(Now>Deadline){Problem=TEXT("Trial timeout");return;}
    if(!Follow && !(Exercise&&Step>0) && (Progress()<99.9f||VisibleMeshes()==0))return;
    if(Audit){
        if(!RunAudit(FParse::Param(FCommandLine::Get(),TEXT("U36Restart")))){if(Problem.IsEmpty())Problem=TEXT("Replay audit failed");return;}
        UE_LOG(LogTemp,Display,TEXT("U36 passed audit"));FPlatformMisc::RequestExit(false);return;
    }
    if(ScaleRun){ScaleStep();return;}
    if(Exercise){ExerciseStep();return;}
    if(WatchFilm){FilmStep();return;}
    if(WatchTrial){WatchStep();return;}
    if(Catalog){FleetStep();return;}
    if(TrafficTrial){TrafficStep();return;}
    if(FieldTrial){FieldStep();return;}
    if(WeatherTrial){WeatherStep();return;}
    if(FParse::Param(FCommandLine::Get(),TEXT("OceanClip")))
    {
        if(Step==0)
        {
            Follow=true; Sim->Seconds=120; Sim->Units=Sim->Seconds*18000LL;
            Sim->Running=true; Sim->Rate=0; Notice=TEXT("Caribbean passage    /    Heavy swell");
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
            Index=0; Sim->Fraction=0; Sim->Seconds=Times[Scene]; Sim->Units=Sim->Seconds*18000LL;
            Sim->SeaMode=Scene<2?0:Scene==4?2:3;
            // Find a naturally occurring impact in the first storm minute.
            if(Scene==2){
                Follow=false;
                double Peak=0;
                int Best=57600;
                for(int J=57600;J<57660;J++){
                    Sim->Seconds=J; Sim->Units=J*18000LL;
                    PlaceShip();
                    if(Impact>Peak){Best=J; Peak=Impact;}
                }
                Follow=true; Index=0;
                Sim->Seconds=Best-2; Sim->Units=Sim->Seconds*18000LL;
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
            for(const FString& Body : {FString(TEXT("KCP1 100 1800 18 0")),FString(TEXT("KCP2 100 1800 18 0 0")),FString(TEXT("KCP3 100 1800000 18 0 0"))}){
                FFileHelper::SaveStringToFile(Body+FString::Printf(TEXT(" %u"),FCrc::StrCrc32(*Body)),*Legacy);
                if(!Restore(Legacy)||Sim->Units!=1800000||Sim->Seconds!=100){Problem=TEXT("Legacy voyage migration failed");return;}
            }
            Sim->Units=0; Sim->Seconds=0;
            ReadControls(0,EKeys::Up);
            if(Sim->Speed!=19){Problem=TEXT("Speed control failed");return;}
            ReadControls(0,EKeys::Down);
            ReadControls(0,EKeys::SpaceBar);
            for(int J=0;J<57600;J++) Advance(1);
            if(Sim->Units!=1015384699LL||Sim->Seconds!=57600){Problem=TEXT("1x clock failed");return;}
            Sim->Units=0; Sim->Seconds=0;
            ReadControls(0,EKeys::Tab);
            ReadControls(0,EKeys::Tab);
            for(int J=0;J<960;J++)Advance(1);
            ReadControls(0,EKeys::SpaceBar);
            Advance(100);
            ReadControls(0,EKeys::F5);
            if(Sim->Running||Sim->Units!=1015384699LL||Notice!=TEXT("Checkpoint saved")){Problem=TEXT("Trial save failed");return;}
            const FString Broken=File+TEXT(".bad");
            FFileHelper::SaveStringToFile(TEXT("KCP1 0 0 1 1 1"),*Broken);
            if(Restore(Broken)||Store(Broken/TEXT("child"))||Sim->Units!=1015384699LL){Problem=TEXT("Failure guard failed");return;}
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
        if(Step==6)Sim->Speed=4;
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
        Sim->Speed=18;
        PlaceShip();
        const double StormPower=ShaftMW;
        const double Rough=ThroughWater();
        UE_LOG(LogTemp,Display,TEXT("Storm speed %.3f at 18 ordered"),Rough);
        if(Rough>=17||Rough<=14){Problem=TEXT("Wave resistance speed failed");return;}
        Sim->SeaMode=1;
        PlaceShip();
        if(ThroughWater()!=18||StormPower<=ShaftMW||ShaftMW<=LowPower||!Coast||!Coast->GetNumSections())
        {Problem=TEXT("Resistance or terrain failed");return;}
        Sim->Seconds=100181; Sim->Units=Sim->Seconds*18000LL;
        PlaceShip();
        if(Bend<100){Problem=TEXT("Wake lost previous course");return;}
        UE_LOG(LogTemp,Display,TEXT("U2b orbit, coast, wake, resistance passed %.2f MW storm"),StormPower);
        Index=0;
        Follow=false;
        double CalmRoll=0, PeakImpact=0;
        for(int Mode : {1,3})
        {
            Sim->SeaMode=Mode;
            double Sum=0, Squares=0, Rolls=0, Pitches=0, Heaves=0;
            for(int J=0;J<3600;J++)
            {
                Sim->Seconds=57600+J;
                if(!J){Index=0;Sim->Units=1015384699LL;}
                else Sim->Units+=Sim->MilliKnots();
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
        if(!Restore(File)||Sim->SeaMode!=0){Problem=TEXT("Sea mode restore failed");return;}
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
        if(Sim->Speed!=18||Sim->Running||Follow){Problem=TEXT("Load control failed");return;}
        for(int J=0;J<3;J++)ReadControls(0,EKeys::Tab);
        ReadControls(0,EKeys::SpaceBar);
        for(int J=0;J<640;J++) { Advance(1./64); PlaceShip(); }
        if(Sim->Running||Sim->Seconds!=111480||DistanceM()<Track.Last().Z){Problem=TEXT("Arrival timing failed");return;}
    }
    if((Step==8&&!Resume)||Step==4)
    {
        UE_LOG(LogTemp,Display,TEXT("TRIDENT voyage passed %d seconds leg %d"),Sim->Seconds,Legs[Index]);
        FPlatformMisc::RequestExit(false);
    }
    ++Step;
}

bool AStudyPawn::LoadModel(UProceduralMeshComponent* Mesh,const FString& File)
{
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/File))) return false;
    FMemoryReader R(Bytes);
    int32 Count=0;
    R<<Count;
    if(Count<1||Count>64)return false;
    Mesh->SetAbsolute(true,true,true);
    Mesh->RegisterComponent();
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M_TridentHull.M_TridentHull"));
    if(!Base)return false;
#if WITH_EDITOR
    if(Trial)Base->EnsureIsComplete();
#endif
    for(int32 Part=0;Part<Count;Part++)
    {
        int32 N=0,M=0;
        FLinearColor Color=FLinearColor::White;
        R<<N<<M<<Color.R<<Color.G<<Color.B;
        if(N<1||N>100000||M<3||M>500000||M%3||R.TotalSize()-R.Tell()<24*N+4*M)return false;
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
            if(I<0||I>=N)return false;
            Indices.Add(I);
        }
        Mesh->CreateMeshSection(Part,Pos,Indices,Normals,{},{},{},false);
        auto* Mat=UMaterialInstanceDynamic::Create(Base,this);
        Mat->SetVectorParameterValue(TEXT("Color"),Color);
        Mesh->SetMaterial(Part,Mat);
    }
    return true;
}
