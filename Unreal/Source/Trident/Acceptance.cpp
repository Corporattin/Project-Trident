#include "WorldStudy.h"
#include "Misc/FileHelper.h"
#include "ProceduralMeshComponent.h"
#include "RenderTimer.h"
#include "UnrealClient.h"

namespace {
FString AuditPath(int Index)
{
    return FPaths::ProjectSavedDir()/FString::Printf(TEXT("Acceptance%d.u1"),Index);
}
}
bool AStudyPawn::RunAudit(bool Restart)
{
    auto Fail=[&](const TCHAR* Reason){Problem=Reason;return false;};
    const FString TraceFile=FPaths::ProjectSavedDir()/TEXT("U36.trace");
    auto Fingerprint=[&](){
        const FString Helm=UTF8_TO_TCHAR(Sim->Nav.Encode().c_str());
        return FString::Printf(TEXT("%d %lld %lld %d %u %u %u"),Sim->Seconds,int64(Sim->Utc(Sim->Seconds)),Sim->Units,
            Sim->SeaMode,FCrc::StrCrc32(*Helm),FCrc::StrCrc32(*Watch.Encode()),FCrc::StrCrc32(*Fleet.Encode()));
    };
    auto Replay=[&](int Rate,bool Skip){
        FString Rows;
        Sim->Rate=Rate;Sim->Running=true;
        while(Sim->Seconds<720&&Sim->Running){
            const int N=FMath::Min(720-Sim->Seconds,Skip?137:Trident::Rates[Rate]);
            const int Before=Sim->Seconds;
            Sim->Advance(double(N)/Trident::Rates[Rate],Track.Last().Z,[&](){
                Fleet.React(*Sim);Watch.Scan(*Sim,Fleet);
            },[&](){
                const int T=Sim->Seconds;
                if(T==45||T==285){
                    Sim->SeaMode=T==45?Trident::Fog:Trident::Crosswind;
                    Sim->Offset=57600-T;
                }
                if(T==30||T==90){Sim->Nav.Manual=T==30;Sim->Nav.Order=Sim->Nav.Heading+6;}
                if(Skip&&T%100==0)ReadControls(0,T%200?EKeys::Three:EKeys::One);
                Rows+=Fingerprint()+TEXT("\n");
            });
            if(Sim->Seconds<=Before)break;
        }
        Sim->Running=false;
        return Rows;
    };
    FString GoldenTrace;
    if(!Restart){
        SelectWeather(Trident::Crosswind,57600);
        Watch={};Watch.Scan(*Sim,Fleet);
        if(!Store(AuditPath(0)))return Fail(TEXT("Baseline save"));
        GoldenTrace=Replay(0,false);
        if(Sim->Seconds!=720||!FFileHelper::SaveStringToFile(GoldenTrace,*TraceFile))return Fail(TEXT("Short baseline"));
    }else if(!FFileHelper::LoadFileToString(GoldenTrace,*TraceFile))return Fail(TEXT("Trace absent"));
    for(int Rate:{0,2,5,1}){
        if(!Restore(AuditPath(0))||Sim->Running||Replay(Rate,Rate==1)!=GoldenTrace)return Fail(TEXT("Per-second mismatch"));
        UE_LOG(LogTemp,Display,TEXT("U36 720 tick trace matched rate=%d skips=%d restart=%d"),Trident::Rates[Rate],Rate==1,Restart);
    }
    if(!Restart){
        // A temporary sibling is never treated as a completed checkpoint.
        FString Good;
        if(!FFileHelper::LoadFileToString(Good,*AuditPath(0))||!FFileHelper::SaveStringToFile(TEXT("partial"),*(AuditPath(0)+TEXT(".tmp")))||
            !Restore(AuditPath(0)))return Fail(TEXT("Interrupted write"));
        const FString Initial=Fingerprint();
        auto Reject=[&](const FString& Body){
            return FFileHelper::SaveStringToFile(Body,*AuditPath(9))&&!Restore(AuditPath(9))&&Fingerprint()==Initial;
        };
        FString Base,Checksum;
        Good.Split(TEXT(" "),&Base,&Checksum,ESearchCase::CaseSensitive,ESearchDir::FromEnd);
        auto Seal=[](FString S){return S+FString::Printf(TEXT(" %u"),FCrc::StrCrc32(*S));};
        if(!Reject(Good.Left(30))||!Reject(Seal(Base.Replace(*PackStamp,TEXT("absent")))))return Fail(TEXT("Pack guard"));
        FString Header,Inner;
        Base.Split(TEXT("~"),&Header,&Inner,ESearchCase::CaseSensitive,ESearchDir::FromEnd);
        auto Invalid=Watch;
        Invalid.Reports.Add(FObservation(Watch.Reports[0]));
        FString Before,After;
        Inner.Split(TEXT("#"),&Before,&After);
        if(!Reject(Seal(Header+TEXT("~")+Before+TEXT("#")+Invalid.Encode()))||
            !FFileHelper::SaveStringToFile(Seal(Inner),*AuditPath(9))||!Restore(AuditPath(9)))return Fail(TEXT("Duplicate ID or old envelope"));
        UE_LOG(LogTemp,Display,TEXT("U36 corrupt, missing revision, duplicate, interrupted and KCP8 guards passed"));
    }
    double Queue=1.e9;
    for(const auto& Trip:Fleet.Trips)if(Trip.Arrive>1&&Trip.Release>Trip.Arrive)Queue=FMath::Min(Queue,Trip.Arrive);
    if(Queue>100000)return Fail(TEXT("Queue fixture absent"));
    for(int I=1;I<=3;I++){
        const int Target=I==1?210:I==2?FMath::FloorToInt(Queue):36000;
        const FString Path=AuditPath(I),ExpectedPath=Path+TEXT(".after");
        if(!Restart){
            if(!Restore(AuditPath(0)))return false;
            SelectWeather(I==3?Trident::Front:Trident::Crosswind,I==3?0:57600);
            Sim->Rate=0;Sim->Running=true;
            if(I==1){Advance(30);SelectWeather(Trident::Fog,57600);Sim->Running=true;}
            Advance(Target-Sim->Seconds);
            if(Sim->Seconds!=Target||!Store(Path))return Fail(TEXT("Checkpoint setup"));
            if(I==1&&!Watch.Reports.ContainsByPredicate([](const auto& R){return R.Source==EReport::Sight&&R.Stale(210);}))return Fail(TEXT("No aged report"));
        }else if(!Restore(Path)||Sim->Running||Sim->Seconds!=Target)return Fail(TEXT("Restart state"));
        FString Evidence=Fingerprint()+Fleet.Ledger(Target);
        Sim->Running=true;Advance(30);Sim->Running=false;
        Evidence+=TEXT("|")+Fingerprint()+Fleet.Ledger(Target+30);
        FString Saved;
        if(Restart?(!FFileHelper::LoadFileToString(Saved,*ExpectedPath)||Saved!=Evidence):!FFileHelper::SaveStringToFile(Evidence,*ExpectedPath))return Fail(TEXT("Restart transition mismatch"));
        UE_LOG(LogTemp,Display,TEXT("U36 restart=%d checkpoint=%d t=%d verified"),Restart,I,Target);
    }
    return true;
}
void AStudyPawn::ExerciseStep()
{
    if(FScreenshotRequest::IsScreenshotRequested())return;
    auto Key=[&](FKey K){ReadControls(0,K);};
    auto Find=[&](EReport Source){return Watch.Reports.FindByPredicate([&](const auto& R){return R.Source==Source&&R.Key==400001;});};
    if(Step==0){
        Key(EKeys::C);Watch={};Watch.Scan(*Sim,Fleet);
        if(!Find(EReport::Sight)){Problem=TEXT("No merchant");return;}
        Watch.Selected=Find(EReport::Sight)->Number;
        FilmTitle=TEXT("01   /   Kingston departure     +     Visual watch");
    }
    if(Step==30){Key(EKeys::T);Key(EKeys::Period);Key(EKeys::Period);FilmTitle=TEXT("02   /   Manual course correction     +10 deg");}
    if(Step==60){
        Key(EKeys::T);Key(EKeys::Down);Key(EKeys::Down);Key(EKeys::F);
        FilmTitle=TEXT("03   /   Fog bank     +     Passive watch");
    }
    if(Step<260){
        Sim->Running=true;Sim->Rate=1;Advance(.1);
        auto* Pulse=Find(EReport::Intercept);
        auto* Visual=Find(EReport::Sight);
        if(Step==20){ScaleStart=Arrival;UE_LOG(LogTemp,Display,TEXT("U36 initial ETA %d"),Arrival);}
        if(Step==84){
            if(!Pulse||Pulse->Time<75||!Visual||Visual->Time>=75||Arrival<=ScaleStart){Problem=TEXT("Fog or ETA");return;}
            Watch.Selected=Pulse->Number;
            UE_LOG(LogTemp,Display,TEXT("U36 revised ETA %d optical loss, bearing continues"),Arrival);
        }
        if(Step==125){FilmTitle=TEXT("04   /   No new pulses     +     Bearing uncertainty grows");Key(EKeys::F2);}
        if(Step==185){
            if(!Pulse||Pulse->Time!=105||!Pulse->Stale(Sim->Seconds)){Problem=TEXT("No stale bearing");return;}
            Key(EKeys::F1);FilmTitle=TEXT("05   /   Last bearing stale     +     Range unknown");
        }
        if(Step==213){Key(EKeys::C);FilmTitle=TEXT("06   /   Clearing visibility     +     Visual watch");}
        if(Step==230){
            if(!Visual||Visual->Time<225){Problem=TEXT("No visual return");return;}
            Watch.Selected=Visual->Number;
            UE_LOG(LogTemp,Display,TEXT("U36 stale then reacquired feeder %d"),Visual->Key);
        }
    }
    if(Step==260){
        Key(EKeys::G);Key(EKeys::K);Follow=true;
        FilmTitle=TEXT("07   /   Squall replay     +     Wind maximum");
    }
    if(Step>=260&&Step<360){
        const int Delta=FMath::Clamp(Step-290,0,40)*108;
        SelectWeather(Trident::Squall,94*360+Delta);
        const auto Sample=Sim->At(Sim->Nav.Fix,Sim->Seconds);
        if(Step>290)FilmTitle=Delta<4320?TEXT("08   /   Falling wind     +     Seas building"):TEXT("09   /   Wave maximum     +     72 minutes later");
        if(Step==260||Step==330){
            if(Step==260?fabs(Sample.Values.Wind-22)>.01:fabs(Sample.Values.Hs-6.607)>.01){Problem=TEXT("Squall peak mismatch");return;}
            UE_LOG(LogTemp,Display,TEXT("U36 replay wind %.2f waves %.3f"),Sample.Values.Wind,Sample.Values.Hs);
        }
    }
    if(Step>=360){UE_LOG(LogTemp,Display,TEXT("U36 passed exercise"));FPlatformMisc::RequestExit(false);return;}
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("U36_%04d.png"),Step++),false,false);
}
void AStudyPawn::ScaleStep()
{
    const bool Crowd=FParse::Param(FCommandLine::Get(),TEXT("Crowd"));
    const bool Schedule=FParse::Param(FCommandLine::Get(),TEXT("Schedule"));
    if(!Step){
        RawCrowd=FParse::Param(FCommandLine::Get(),TEXT("RawCrowd"));
        Follow=true;Range=2000;Elevation=44;MeshBudget=0;
        Sim->Running=true;Sim->Rate=0;
        if(!Schedule)Fleet={};
        else {
            const int SourceCount=Fleet.Trips.Num();
            for(int I=SourceCount;I<10000;I++){
                auto Copy=Fleet.Trips[I%SourceCount];
                Copy.Id=7000000+I;Copy.Hull=8000000+I;
                for(int H=FMath::FloorToInt(Copy.Legs[0].Begin/3600);H<=FMath::FloorToInt(Copy.Legs.Last().End/3600);H++)
                    Fleet.Hours.FindOrAdd(H).Add(I);
                Fleet.ById.Add(Copy.Id,I);Fleet.Trips.Add(MoveTemp(Copy));
            }
        }
        Watch={};
        if(Crowd)for(int I=0;I<100;I++){
            auto* Vessel=GetWorld()->SpawnActor<AActor>();
            if(!Vessel){Problem=TEXT("Benchmark actor");return;}
            if(!RawCrowd){
                auto* Root=NewObject<USceneComponent>(Vessel);Vessel->SetRootComponent(Root);Root->RegisterComponent();
                StressShips.Add(Vessel);continue;
            }
            auto* Body=NewObject<UProceduralMeshComponent>(Vessel);
            Vessel->SetRootComponent(Body);
            if(!LoadModel(Body,TEXT("Fleet_coaster.dat"))){Problem=TEXT("Benchmark hull");return;}
            StressShips.Add(Vessel);
        }
    }
    if(Step==60){
        ScaleStart=FPlatformTime::Seconds();MissStart=Trident::WeatherMisses;TickCost=0;
    }
    if(Step>=61){
        GameTimes.Add(FPlatformTime::ToMilliseconds(GGameThreadTime));
        RenderTimes.Add(FPlatformTime::ToMilliseconds(GRenderThreadTime));
    }
    if(Step==360){
        const double Duration=FPlatformTime::Seconds()-ScaleStart;
        GameTimes.Sort();RenderTimes.Sort();
        if(GameTimes[284]<=0||RenderTimes[284]<=0||Sim->Seconds!=360){Problem=TEXT("Invalid scale timers");return;}
        if(Crowd&&!RawCrowd&&(GroupedCount!=100||FleetGroups.Num()>2)){Problem=TEXT("Missing crowd instances");return;}
        UE_LOG(LogTemp,Display,TEXT("U36 instances=%d batches=%d"),GroupedCount,FleetGroups.Num());
        UE_LOG(LogTemp,Display,TEXT("U36 scale extras=%d trips=%d p95/p99 Game %.3f %.3f Render %.3f %.3f ms RSS %.1f MiB sim %.1f ticks/s wall %.1f ticks/s misses %lld"),
            StressShips.Num(),Fleet.Trips.Num(),GameTimes[284],GameTimes[296],RenderTimes[284],RenderTimes[296],
            FPlatformMemory::GetStats().UsedPhysical/1048576.,300/TickCost,300/Duration,int64(Trident::WeatherMisses-MissStart));
        UE_LOG(LogTemp,Display,TEXT("U36 passed scale"));FPlatformMisc::RequestExit(false);return;
    }
    const double Start=FPlatformTime::Seconds();
    Advance(1);
    TickCost+=FPlatformTime::Seconds()-Start;
    for(int I=0;I<StressShips.Num();I++){
        const auto P=Trident::Move(Sim->Nav.Fix,{(I%10-4.5)*135.,(I/10-4.5)*135.});
        const auto Position=WorldPoint({P.Longitude,P.Latitude,.5*sin(Step*.1+I)});
        StressShips[I]->SetActorLocationAndRotation(Position,Ship->GetComponentQuat());
        if(!RawCrowd){
            const double D=FMath::Max(1.,(Position-GetActorLocation()).Size()*.01);
            GroupHull(TEXT("coaster"),FMath::Max(1,HullLevel(75*1920/(1.6782*D),-1)),StressShips[I]->GetActorTransform());
        }
    }
    if(Step==40)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/(Crowd?TEXT("ScaleCrowd.png"):Schedule?TEXT("ScaleSchedule.png"):TEXT("ScaleSolo.png")),false,false);
    ++Step;
}
