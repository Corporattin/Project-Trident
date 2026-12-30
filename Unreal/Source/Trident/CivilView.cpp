#include "WorldStudy.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Canvas.h"
#include "UnrealClient.h"

void AStudyPawn::SyncFleet()
{
    const double T=Sim->Seconds+Sim->Fraction;
    const FVector2D Origin(ShipLLH.X,ShipLLH.Y);
    TSet<int> Retain;
    if(Follow&&Sim->SeaMode>=Trident::Front){
        const auto Air=Sim->At({Origin.X,Origin.Y},T);
        const double Visibility=Air.Visibility.value_or(42000);
        const FLinearColor Tint=FMath::Lerp(FLinearColor(.52,.69,.84),FLinearColor(.105,.14,.18),float(Air.Cloud.value_or(0)))*float(.115+.885*Air.Daylight);
        for(int I:Fleet.Nearby(Origin,16000)){
            const auto& C=Fleet.Active[I];
            const auto& Trip=Fleet.Trips[C.Trip];
            if(Trip.Model.IsEmpty()||Retain.Num()>=MeshBudget)continue;
            const FVector P=WorldPoint({C.LL.X,C.LL.Y,0});
            const double RangeM=(P-WorldPoint(ShipLLH)).Size()*.01;
            if(RangeM<330||(!Models.Contains(Trip.Id)&&RangeM>12000))continue;
            Retain.Add(Trip.Id);
            if(!Models.Contains(Trip.Id)){
                auto* Mesh=NewObject<UProceduralMeshComponent>(this);
                if(!LoadModel(Mesh,TEXT("Fleet_")+Trip.Model+TEXT(".dat"))){Problem=TEXT("Invalid civilian hull");return;}
                Models.Add(Trip.Id,Mesh);
            }
            auto* Mesh=Models[Trip.Id].Get();
            const FVector Up=(WorldPoint({C.LL.X,C.LL.Y,10})-P).GetSafeNormal();
            auto Ahead=Trident::Move({C.LL.X,C.LL.Y},Trident::AxisOf(C.Course)*100);
            const auto Basis=FRotationMatrix::MakeFromXZ(WorldPoint({Ahead.Longitude,Ahead.Latitude,0})-P,Up).ToQuat();
            const double Wave=T*.55+Trip.Id;
            Mesh->SetWorldLocationAndRotation(P+Up*(12*Hs*sin(Wave)),Basis*FRotator(.12*Hs*cos(Wave),0,.32*Hs*sin(.7*Wave)).Quaternion());
            Mesh->SetWorldScale3D(FVector(Trip.Kind==TEXT("Feeder")?.62:1.));
            for(int J=0;J<Mesh->GetNumMaterials();J++){
                auto* Mat=CastChecked<UMaterialInstanceDynamic>(Mesh->GetMaterial(J));
                Mat->SetVectorParameterValue(TEXT("Haze"),Tint);
                Mat->SetVectorParameterValue(TEXT("Loss"),FLinearColor(3.912/Visibility,0,0));
            }
        }
    }
    for(auto It=Models.CreateIterator();It;++It)if(!Retain.Contains(It.Key())){
        It.Value()->DestroyComponent(); It.RemoveCurrent();
    }
    if(TrafficFilm&&Follow&&Models.Contains(400000)){
        auto* Target=Models[400000].Get();
        const double Phase=FMath::Clamp((Step-360)/180.,0.,1.);
        const FVector Offset=Target->GetComponentQuat().RotateVector(FRotator(12+8*Phase,54+72*Phase,0).Vector())*(32000+5000*Phase);
        SetActorLocationAndRotation(Target->GetComponentLocation()+Offset,(-Offset).Rotation());
        Observer=Ship->GetComponentQuat().UnrotateVector(GetActorLocation()-WorldPoint(ShipLLH))*.01;
        if(Water)Water->SetVectorParameterValue(TEXT("Observer"),FLinearColor(Observer));
    }
}

void AStudyHUD::DrawTraffic(const AStudyPawn* View)
{
    const auto& Fleet=View->Fleet;
    const double Time=View->Sim->Seconds+View->Sim->Fraction;
    const bool Film=View->TrafficFilm;
    const FLinearColor Ink(.004,.016,.031,.94),Mint(.21,.95,.78),Gold(1,.66,.17),White(.92,.96,1);
    const FContactFix* Pick=nullptr;
    int Waiting=0;
    for(const auto& C:Fleet.Active){
        const auto& Trip=Fleet.Trips[C.Trip];
        const bool Chosen=Trip.Id==View->SelectedTrip;
        if(Chosen)Pick=&C;
        if(C.Knots==0)++Waiting;
        if(View->Follow)continue;
        const FVector P=Project(View->WorldPoint({C.LL.X,C.LL.Y,0}));
        if(P.X<0||P.X>Canvas->SizeX||P.Y<0||P.Y>Canvas->SizeY)continue;
        auto Color=C.Knots==0?Gold:Trip.Model.IsEmpty()?FLinearColor(.64,.69,1):Mint;
        if(Chosen){
            Color=White;
            for(const auto& Leg:Trip.Legs){
                const FVector A=Project(View->WorldPoint({Leg.A.X,Leg.A.Y,0})),B=Project(View->WorldPoint({Leg.B.X,Leg.B.Y,0}));
                DrawLine(A.X,A.Y,B.X,B.Y,FLinearColor(.82,.92,1,.6),1.5);
            }
        }
        const double A=FMath::DegreesToRadians(C.Course);
        const FVector D(sin(A),-cos(A),0),Side(-D.Y,D.X,0);
        if(C.Knots>0){
            for(int Sign:{-1,1}){
                const FVector B=P-5*D+Sign*3.5*Side;
                DrawLine(P.X+D.X*5,P.Y+D.Y*5,B.X,B.Y,Ink,4);
                DrawLine(P.X+D.X*5,P.Y+D.Y*5,B.X,B.Y,Color,2);
            }
        }else{
            DrawRect(Ink,P.X-5,P.Y-5,10,10);
            DrawRect(Gold,P.X-3,P.Y-3,6,6);
        }
        if(Chosen){
            const FString Label=FString::Printf(TEXT("%s  %d"),*Trip.Kind,Trip.Id);
            DrawRect(Ink,P.X+9,P.Y-11,Label.Len()*7+14,22);
            DrawText(Label,Color,P.X+14,P.Y-9);
        }
    }
    const float X=Film?24:Canvas->SizeX-374,Y=Film?Canvas->SizeY-141:384;
    if(Film){
        DrawRect(Ink,24,24,506,77);DrawRect(Mint,24,24,4,77);
        DrawText(View->FilmTitle,White,42,34,nullptr,1.45);
        DrawText(View->FilmNote,Mint,42,71);
    }
    DrawRect(Ink,X,Y,Film?460:356,120);
    DrawRect(Mint,X,Y,Film?460:356,2);
    DrawText(FString::Printf(TEXT("CIVILIAN   /   %d active    %d waiting    %s UTC"),Fleet.Active.Num(),Waiting,
        *FDateTime::FromUnixTimestamp(Trident::Epoch+int64(Time)).ToString(TEXT("%H:%M"))),Mint,X+12,Y+9);
    if(Pick){
        const auto& Trip=Fleet.Trips[Pick->Trip];
        DrawText(FString::Printf(TEXT("%s    H%d   /   V%d"),*Trip.Kind,Trip.Hull,Trip.Id),White,X+12,Y+32);
        DrawText(FString::Printf(TEXT("%s    %s    %.1f kn"),*Trip.Route,Trip.State(Time),Pick->Knots),Gold,X+12,Y+53);
        const bool Held=Pick->Knots==0;
        const double Next=Held?Trip.Release:Trip.Arrive>Time?Trip.Arrive:Trip.Legs.Last().End;
        DrawText(FString::Printf(TEXT("%s in %.2f h    %s"),Held?TEXT("Release"):Trip.Arrive>Time?TEXT("Hold"):TEXT("Exit"),(Next-Time)/3600,
            Trip.Model.IsEmpty()?TEXT("Chart only"):Trip.Parent?TEXT("Assist"):TEXT("Simulated")),White,X+12,Y+74);
    }else DrawText(TEXT("Select a voyage in the chart view"),White,X+12,Y+45);
    DrawText(Film?TEXT("Mint   Underway       Amber   Waiting       Violet   Chart only"):TEXT("I   Next ship     U   Center     N   Hide traffic"),Mint,X+12,Y+95);
}

void AStudyPawn::TrafficStep()
{
    auto Key=[this](FKey K){ReadControls(0,K);};
    const double Now=FPlatformTime::Seconds();
    if(FScreenshotRequest::IsScreenshotRequested())return;
    if(!ReadyAt)ReadyAt=Now;
    if(Now-ReadyAt<(TrafficFilm?2.:.7))return;
    auto Choose=[&](double Time,bool Panama){
        Fleet.Sample(Time);
        double Best=1.e9;
        for(const auto& C:Fleet.Active){
            const auto& Trip=Fleet.Trips[C.Trip];
            if(Panama && (C.LL.Y>10||C.Knots>0))continue;
            if(!Panama && (Trip.Kind!=TEXT("Feeder")||Trip.Legs.Last().End<Time+43200))continue;
            const double Cost=Panama?fabs(Trip.Release-Time-2300):(C.LL-FVector2D(-76.82,17.7)).Size();
            if(Cost<Best){Best=Cost; SelectedTrip=Trip.Id;}
        }
        return Best<1.e9;
    };
    if(TrafficFilm){
        if(Step>=720){UE_LOG(LogTemp,Display,TEXT("Civil recording passed"));FPlatformMisc::RequestExit(false);return;}
        const int Scene=Step/180;
        const double A=(Step%180)/180.;
        if(Step%180==0){
            Follow=false;
            Sim->Seconds=0; Sim->Fraction=0; Sim->Units=0;
            Key(EKeys::M);Sim->Rate=5;Sim->Running=true;
            if(Scene==0){
                FilmTitle=TEXT("01    /    Caribbean shipping lanes");FilmNote=TEXT("Regional simulation    /    12 hours at 5760x");
                Choose(0,false);
            }
            if(Scene==1){
                FilmTitle=TEXT("02    /    Kingston approaches");FilmNote=TEXT("Port calls and local service    /    2 hours at 960x");
                Choose(0,false);
            }
            if(Scene==2){
                FilmTitle=TEXT("03    /    Product tanker");FilmNote=TEXT("Kingston inbound    /    Daylight weather preset    /    1x");
                SelectedTrip=400000; Key(EKeys::C); Follow=true; Sim->Rate=0;Sim->Running=true;
            }
            if(Scene==3){
                FilmTitle=TEXT("04    /    Colon offshore holding");FilmNote=TEXT("Atlantic approach    /    90 minutes at 720x");
                Advance(2.);
                if(!Choose(14400,true)){Problem=TEXT("No holding ship");return;}
            }
        }
        if(Scene==0)Eye={-78.05,14.15,1170000.-160000*A};
        if(Scene==1)Eye={-76.83,17.75,133000.-72000*A};
        if(Scene==3)Eye={-79.946,9.745,72000.-36000*A};
        const double Times[]={240,40,1./24,30};
        Advance(Times[Scene]/Trident::Rates[Sim->Rate]);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Civil%03d.png"),++Step),false,false);
        return;
    }
    ReadyAt=0;
    const bool ResumeTest=FParse::Param(FCommandLine::Get(),TEXT("TrafficResume"));
    const bool Cold=FParse::Param(FCommandLine::Get(),TEXT("TrafficCold"));
    if(Step==0){
        if(!Fleet.Verify()){Problem=TEXT("Civil dwell or fleet integrity failed");return;}
        if(ResumeTest||Cold)Key(EKeys::F9);
        else{Sim->Running=true; Advance(60); Sim->Running=false;}
        if(Sim->Running||Sim->Seconds!=(Cold?120:60)||((ResumeTest||Cold)&&Notice!=TEXT("Restored paused"))||!Choose(Sim->Seconds,true)){
            Problem=TEXT("Civil restore or queue failed");return;
        }
        const auto& Trip=Fleet.Trips[Fleet.ById[SelectedTrip]];
        if(Trip.Id!=100068||fabs(Trip.Release-16788.489)>.01){Problem=TEXT("Queue identity failed");return;}
        UE_LOG(LogTemp,Display,TEXT("Civil identity H%d V%d waits until %.3f"),Trip.Hull,Trip.Id,Trip.Release);
        Key(EKeys::Two);
        Key(EKeys::U);
        if(Eye.Z!=80000){Problem=TEXT("Traffic selection failed");return;}
        if(!Cold&&!ResumeTest)Key(EKeys::F5);
    }
    if(Step==1){
        Key(EKeys::N); if(ShowTraffic){Problem=TEXT("Chart filter failed");return;}
        Key(EKeys::N);Key(EKeys::One);Key(EKeys::I);
        SelectedTrip=400000;
        Key(EKeys::V); Key(EKeys::C);
        // Center the passing target in the unobstructed camera area at either checkpoint.
        const auto* Target=Fleet.Active.FindByPredicate([&](const auto& C){return Fleet.Trips[C.Trip].Id==400000;});
        if(!Target){Problem=TEXT("Opening encounter missing");return;}
        const FVector2D Offset(Target->LL.X-Sim->Nav.Fix.Longitude,Target->LL.Y-Sim->Nav.Fix.Latitude);
        Orbit=Trident::BearingOf({.95*Offset.X,Offset.Y})-Sim->Nav.Heading+180;
    }
    if(Step==2){
        if(!Models.Contains(400000)){Problem=TEXT("Tanker activation failed");return;}
        MeshBudget=0;
    }
    if(Step==3){
        if(Models.Num()||Fleet.Nearby({ShipLLH.X,ShipLLH.Y},1500).Num()==0){Problem=TEXT("Budget changed traffic");return;}
        MeshBudget=12;
    }
    if(Step==4){
        if(!Models.Contains(400000)){Problem=TEXT("Reacquisition failed");return;}
        Key(EKeys::V);
    }
    if(Step==5){
        if(Models.Num()){Problem=TEXT("Unload failed");return;}
        Key(EKeys::M);
        if(ResumeTest){Sim->Running=true;Advance(60);Sim->Running=false;Key(EKeys::F5);}
        Sim->Rate=5;Key(EKeys::SpaceBar);Advance(20);
        if(Sim->Running||Sim->Seconds!=108887){Problem=TEXT("Civil passage failed");return;}
        UE_LOG(LogTemp,Display,TEXT("Civil test passed voyage %d"),Sim->Seconds);
        FPlatformMisc::RequestExit(false);return;
    }
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Traffic%d.png"),Step++),false,false);
}
