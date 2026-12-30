#include "WorldStudy.h"
#include "UnrealClient.h"

void AStudyPawn::FieldStep()
{
    using namespace Trident;
    auto Key=[this](FKey K){ReadControls(0,K);};
    const bool Clip=FParse::Param(FCommandLine::Get(),TEXT("FieldClip"));
    const bool Restart=FParse::Param(FCommandLine::Get(),TEXT("FieldResume"));
    const double Now=FPlatformTime::Seconds();
    if(FScreenshotRequest::IsScreenshotRequested())return;
    if(!ReadyAt)ReadyAt=Now;
    if(Now-ReadyAt<(Clip?2.:1.))return;
    if(Clip){
        if(Step>=720){UE_LOG(LogTemp,Display,TEXT("Regional recording passed")); FPlatformMisc::RequestExit(false);return;}
        const int Scene=Step/120;
        const double T=(Step%120)/120.;
        if(Step%120==0){
            Index=0;
            Sim->Seconds=0;Sim->Units=0;Sim->Fraction=0;
            Key(EKeys::M);
            Sim->Running=true;
            Sim->Rate=5;
            Advance(6.);
            Sim->Rate=0;
            if(Scene<3){
                Eye=FVector(-77.6,13.2,640000);
                Follow=false;
                Overlay=Scene==0?0:Scene==1?1:2;
            }else{
                Follow=true;
                if(Scene==3)SelectWeather(Front,15*3600);
                if(Scene==4)Key(EKeys::F);
                if(Scene==5)Key(EKeys::J);
                Sim->Running=true;
            }
        }
        if(Scene<3){Sim->Rate=5;Advance(1./24);}
        else{
            Orbit=Scene==3?122+22*T:Scene==4?58+25*T:154-30*T;
            Range=Scene==4?245:350;
            Elevation=Scene==3?16:7;
            Advance(1./24);
        }
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Regional%03d.png"),++Step),false,false);
        return;
    }
    ReadyAt=0;
    if(Restart){
        if(Step++==0){
            Key(EKeys::F9);
            if(Sim->SeaMode!=Front||Sim->Seconds!=57600||Sim->Running||!Probe){Problem=TEXT("Regional restart failed");return;}
            Key(EKeys::V);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("RegionalResume.png"),false,false);
            return;
        }
        const double Estimate=ForecastFuel;
        const int Expected=Arrival;
        Sim->Rate=5; Sim->Running=true;
        Advance(12);
        UE_LOG(LogTemp,Display,TEXT("Navigation arrival %d fuel %.2f kg XTE %.2f m"),Sim->Seconds,Sim->Nav.Fuel,Sim->Nav.Cross);
        if(fabs(Estimate-Sim->Nav.Fuel)>Sim->Nav.Fuel*.02||abs(Expected-Sim->Seconds)>300){Problem=TEXT("Forecast tolerance failed");return;}
        if(Sim->Running||DistanceM()<Track.Last().Z){Problem=TEXT("Regional arrival failed");return;}
        UE_LOG(LogTemp,Display,TEXT("Regional test passed arrival %d"),Sim->Seconds);
        FPlatformMisc::RequestExit(false);return;
    }
    if(Step==0){
        const auto& Provider=Sim->Weather;
        auto Read=[&](double X,double Y,double H,int Mode=Front){return Provider.Query({X,Y},Epoch+H*3600,Mode);};
        const auto Peak=Read(-77.6,13.17,16),Early=Read(-77.6,13.17,10);
        const auto Bank=Read(-77.6,13.17,16,Fog),Dry=Read(-77.6,13.17,16,DrySwell);
        if(!Peak.Valid()||!Early.Valid()||!Bank.Valid()||!Dry.Valid()||
            *Peak.Rain<=*Early.Rain||*Peak.Visibility>=*Early.Visibility||
            *Bank.Visibility>500||Dry.Values.Hs<4||*Dry.Rain!=0||*Dry.Visibility<30000||
            Read(-77.3,18.1,16).Valid()||Read(-88,13,16).Valid()||Read(-77,13,721).Valid()){
            Problem=TEXT("Regional boundary or weather cases failed");return;
        }
        double Largest=0;
        for(int I=0;I<240;I++){
            const double X=-80.+I*.02,Y=12.6;
            const auto A=Read(X,Y,16.-1.e-7),B=Read(X+1.e-7,Y,16.+1.e-7);
            if(!A.Valid()||!B.Valid()||!A.Current||!B.Visibility||*A.Gust<A.Values.Wind||
               fabs(A.Current->East-A.Background.East-A.Drift.East)>1.e-9){Problem=TEXT("Invalid field");return;}
            Largest=FMath::Max(Largest,fabs(A.Values.Wind-B.Values.Wind));
        }
        if(Largest>.001||Read(-77.6,13.17,16).Values.Hs!=Peak.Values.Hs){Problem=TEXT("Seam or cache failure");return;}
        UE_LOG(LogTemp,Display,TEXT("Field peak rain %.2f visibility %.1f fog %.1f dry %.1f seam %.8f"),*Peak.Rain,*Peak.Visibility,*Bank.Visibility,*Dry.Visibility,Largest);
        Key(EKeys::M);
        // Uniform flow fixtures isolate vector addition from wind load.
        Sample Uniform;
        Uniform.Current=Flow{0,2*Knot};
        Uniform.Wind=Flow{};
        Helm ShipTest;
        ShipTest.Speed=18*Knot;
        ShipTest.Drive(Uniform,0,18*Knot,0);
        if(fabs(Length(ShipTest.Ground)/Knot-20)>1.e-8){Problem=TEXT("Following current failed");return;}
        Uniform.Current=Flow{0,-2*Knot};
        ShipTest.Drive(Uniform,0,18*Knot,0);
        if(fabs(Length(ShipTest.Ground)/Knot-16)>1.e-8){Problem=TEXT("Opposing current failed");return;}
        Uniform.Current=Flow{2*Knot,0};
        ShipTest.Manual=true;
        ShipTest.Drive(Uniform,0,18*Knot,0);
        if(fabs(ShipTest.Ground.East*3600-3704)>.001){Problem=TEXT("Drift failed");return;}
        ShipTest.Manual=false;
        ShipTest.Drive(Uniform,0,18*Knot,0);
        ShipTest.Heading=ShipTest.Order;
        ShipTest.Drive(Uniform,0,18*Knot,0);
        if(fabs(ShipTest.Heading-353.62)>.01||fabs(ShipTest.Ground.North/Knot-17.89)>.01||fabs(ShipTest.Ground.East)>1.e-6){Problem=TEXT("Crab angle failed");return;}
        Uniform.Current=Flow{-20*Knot,0};
        ShipTest.Drive(Uniform,0,18*Knot,1);
        if(!ShipTest.Blocked||ShipTest.Heading<353.62||ShipTest.Heading>354.03){Problem=TEXT("Turn guard failed");return;}
        auto Burn=[&](double WindSpeed,double CurrentSpeed,double Knots){
            Helm H;
            H.Speed=Knots*Knot;
            Uniform.Current=Flow{0,CurrentSpeed*Knot};
            Uniform.Wind=Flow{0,WindSpeed};
            double Distance=0;
            for(int J=0;J<18000&&Distance<18*1852;J++){
                H.Drive(Uniform,0,Knots*Knot,1); Distance+=H.Ground.North;
            }
            return H.Fuel;
        };
        const double Head=Burn(-15,0,18),Tail=Burn(15,0,18),Against=Burn(0,-2,18),With=Burn(0,2,18),Slow=Burn(0,0,12);
        UE_LOG(LogTemp,Display,TEXT("Navigation 18 NM kg head %.2f tail %.2f adverse %.2f fair %.2f slow %.2f"),Head,Tail,Against,With,Slow);
        if(Head<=Tail||Against<=With||Slow>=With){Problem=TEXT("Fuel response failed");return;}
        const auto Initial=*Sim;
        auto Unsafe=Initial;
        Unsafe.Nav.Fix={-77.3,18.1};
        if(Unsafe.Navigate(1)||Unsafe.Nav.Fuel){Problem=TEXT("Land guard failed");return;}
        Unsafe=Initial;
        Unsafe.Nav.Fix=Move(Unsafe.Nav.Fix,{19000,0});
        if(Unsafe.Navigate(1)||Unsafe.Nav.Fuel){Problem=TEXT("Corridor guard failed");return;}
        Unsafe=Initial;
        Unsafe.Units=int64_t((Track.Last().Z-3)*3600000/1852);
        Unsafe.StartHelm();
        Unsafe.Nav.Fix=Move(Unsafe.Nav.Fix,{800,0});
        if(Unsafe.Navigate(1)){Problem=TEXT("Missed destination failed");return;}
        Unsafe=Initial;
        Unsafe.Speed=12;
        Unsafe.Navigate(1);
        if(Unsafe.Nav.Speed<=12*Knot||Unsafe.Nav.MW>=Initial.Nav.MW){Problem=TEXT("Engine inertia failed");return;}
        Key(EKeys::T); Key(EKeys::Period);
        Sim->Running=true; Advance(1200);
        if(!Sim->Nav.Manual||fabs(Sim->Nav.Cross)<500){Problem=TEXT("Heading drift failed");return;}
        Key(EKeys::T); Advance(8);
        const auto Before=Sim->Nav.Encode();
        Key(EKeys::F5); Advance(8); Key(EKeys::F9);
        if(Sim->Running||Before!=Sim->Nav.Encode()){Problem=TEXT("Recovery persistence failed");return;}
        Sim->Running=true; Advance(1800);
        if(fabs(Sim->Nav.Cross)>20){Problem=TEXT("Track recovery failed");return;}
        *Sim=Initial;
        Key(EKeys::Y); PlaceShip();
        UE_LOG(LogTemp,Display,TEXT("Navigation forecast arrival %d fuel %.2f"),Arrival,ForecastFuel);
        if(Preview!=3||Sim->Seconds||Sim->Nav.Fuel||Arrival<0||PreviewPoint.Latitude>=Sim->Nav.Fix.Latitude){Problem=TEXT("Forecast failed");return;}
        Preview=0; LastForecast=-1;
        int64 Baseline=0;
        std::string ReferenceState;
        for(int I:{0,2,5}){
            auto Run=*Sim;
            Run.Rate=I;Run.Running=true;
            for(int J=0;J<57600/Rates[I];J++)Run.Advance(1,Track.Last().Z);
            if(I==0){Baseline=Run.Units;ReferenceState=Run.Nav.Encode();}
            if(ReferenceState!=Run.Nav.Encode()){Problem=TEXT("Helm rate mismatch");return;}
            if(Run.Seconds!=57600||Run.Units!=Baseline){Problem=TEXT("Regional rates failed");return;}
        }
        Sim->Rate=5; Key(EKeys::SpaceBar); Advance(8); Key(EKeys::SpaceBar);
        Key(EKeys::F5);
        if(Notice!=TEXT("Checkpoint saved")||Sim->Units!=Baseline){Problem=TEXT("Regional save failed");return;}
    }
    if(Step>0&&Step<4)Key(EKeys::L);
    if(Step==4)Key(EKeys::V);
    if(Step==5)Key(EKeys::F);
    if(Step==6)Key(EKeys::J);
    if(Step==7)Key(EKeys::C);
    if(Step==8){UE_LOG(LogTemp,Display,TEXT("Regional test passed samples and save"));FPlatformMisc::RequestExit(false);return;}
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Field%d.png"),Step++),false,false);
}
