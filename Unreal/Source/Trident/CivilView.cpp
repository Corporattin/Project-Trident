#include "WorldStudy.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Canvas.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
#include "SpectralSea.h"

void AStudyPawn::SyncFleet()
{
    const double T=Sim->Seconds+Sim->Fraction;
    const FVector2D Origin(ShipLLH.X,ShipLLH.Y);
    TSet<int> Retain;
    TMap<int,int> Detail;
    FLinearColor BatchTint=FLinearColor::Black;
    double BatchVisibility=42000;
    if(Follow&&Sim->SeaMode>=Trident::Front&&MeshBudget>0&&(!Bridge||Desk!=2||Truth)){
        const auto Air=Sim->At({Origin.X,Origin.Y},T);
        const double Visibility=Air.Visibility.value_or(42000);
        const FLinearColor Tint=FMath::Lerp(FLinearColor(.52,.69,.84),FLinearColor(.105,.14,.18),float(Air.Cloud.value_or(0)))*float(.115+.885*Air.Daylight);
        BatchTint=Tint;BatchVisibility=Visibility;
        FVector2D Screen(1920,1080);
        if(auto* Client=GetWorld()->GetGameViewport())Client->GetViewportSize(Screen);
        struct FCandidate {int Index;double Priority;int Detail;};
        TArray<FCandidate> Visible;
        const auto* Pick=Watch.Reports.FindByPredicate([&](const auto& R){return R.Number==Watch.Selected&&R.Source==EReport::Sight;});
        for(int I:Fleet.Nearby(Origin,16000)){
            const auto& C=Fleet.Active[I];
            const auto& Trip=Fleet.Trips[C.Trip];
            if(Trip.Model.IsEmpty()||(Bridge&&!Truth&&!Watch.Seen(Trip.Id,Sim->Seconds)))continue;
            const FVector P=WorldPoint({C.LL.X,C.LL.Y,0});
            const double CameraM=FMath::Max(1.,(GetActorLocation()-P).Size()*.01);
            const bool Focus=(Catalog&&Trip.Id==SelectedTrip)||(TrafficFilm&&Trip.Id==400000);
            const double Pixels=Trip.LengthM*Screen.X/(1.6782*CameraM);
            if(!Focus&&(!InView(P,Trip.LengthM)||Pixels<2||CameraM>Visibility*1.3+Trip.LengthM))continue;
            const int* Last=PreviousDetail.Find(Trip.Id);
            const int LevelWanted=Focus?0:HullLevel(Pixels,Last?*Last:-1);
            const double Priority=Focus?1.e8:(Pick&&Pick->Key==Trip.Id?1.e6:0)+Pixels+(Last?3:0);
            Visible.Add({I,Priority,LevelWanted});
        }
        Visible.StableSort([](const auto& A,const auto& B){return A.Priority>B.Priority;});
        const int CloseLimit=FMath::Min(MeshBudget,DetailMode==0?4:DetailMode==1?8:12);
        const int TotalLimit=MeshBudget*(DetailMode==0?4:DetailMode==1?8:12);
        for(const auto& Item:Visible){
            if(Detail.Num()>=TotalLimit)break;
            const auto& C=Fleet.Active[Item.Index];
            const auto& Trip=Fleet.Trips[C.Trip];
            const FVector P=WorldPoint({C.LL.X,C.LL.Y,0});
            const double RangeM=(P-WorldPoint(ShipLLH)).Size()*.01;
            const int Lod=Item.Detail==0&&Retain.Num()>=CloseLimit?1:Item.Detail;
            Detail.Add(Trip.Id,Lod);
            const FVector Up=(WorldPoint({C.LL.X,C.LL.Y,10})-P).GetSafeNormal();
            auto Ahead=Trident::Move({C.LL.X,C.LL.Y},Trident::AxisOf(C.Course)*100);
            const auto Basis=FRotationMatrix::MakeFromXZ(WorldPoint({Ahead.Longitude,Ahead.Latitude,0})-P,Up).ToQuat();
            const auto Path=Sim->Nav.WaterPath+(Sim->Nav.Ground-Sim->Nav.Set)*Sim->Fraction;
            const auto Delta=FVector2D((C.LL.X-Origin.X)*111320*cos(Origin.Y*PI/180),(Origin.Y-C.LL.Y)*110630);
            auto Surface=[&](double X,double Y){
                const double A=C.Course*PI/180;
                return Spectrum->Sample(Path.East+Delta.X+X*sin(A)+Y*cos(A),
                    -Path.North+Delta.Y-X*cos(A)+Y*sin(A),RangeM).Z.X;
            };
            double Z=0,LongMoment=0,BeamMoment=0,Inertia=0;
            const double Half=Trip.BeamM*.37;
            for(int J=-4;J<=4;J++){
                const double X=J*Trip.LengthM*.1;
                const double Port=Surface(X,-Half),Star=Surface(X,Half);
                Z+=(Port+Star)/18;
                LongMoment+=X*(Port+Star)*.5; Inertia+=X*X;
                BeamMoment+=(Star-Port)/(18*Half);
            }
            const auto Attitude=FRotator(FMath::Clamp(atan(LongMoment/Inertia)*57.296,-7.,7.),0,
                FMath::Clamp(-atan(BeamMoment)*36.,-12.,12.)).Quaternion();
            const FTransform Pose(Basis*Attitude,P+Up*(100*Z));
            UProceduralMeshComponent* Mesh=nullptr;
            if(Lod){
                GroupHull(Trip.Model,Lod,Pose);
                if(Air.Daylight>=.5||RangeM>=Visibility)continue;
            }else{
                Retain.Add(Trip.Id);
                if(!Models.Contains(Trip.Id)){
                    auto* Body=NewObject<UProceduralMeshComponent>(this);
                    if(!LoadModel(Body,TEXT("Fleet_")+Trip.Model+TEXT(".dat"))){Problem=TEXT("Invalid civilian hull");return;}
                    Models.Add(Trip.Id,Body);
                }
                Mesh=Models[Trip.Id].Get();
                Mesh->SetWorldLocationAndRotation(P+Up*(100*Z),Basis*Attitude);

                for(int J=0;J<Mesh->GetNumMaterials();J++){
                    if(J>=32)break;
                    auto* Mat=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(J));
                    if(!Mat)continue;
                    Mat->SetVectorParameterValue(TEXT("Haze"),Tint);
                    Mat->SetVectorParameterValue(TEXT("Loss"),FLinearColor(3.912/Visibility,0,0));
                }
            }
            // Point-like emissive octahedra. Arc gates use the viewer bearing in ship axes.
            const double L=Trip.LengthM,B=Trip.BeamM;
            const auto LocalEye=Pose.GetRotation().UnrotateVector(GetActorLocation()-P);
            const double Aspect=Catalog?42+70*Flyby:atan2(LocalEye.Y,LocalEye.X)*180/PI;
            const bool Underway=C.Knots>0;
            auto Lamp=[&](int Slot,FVector Pos,FLinearColor Color,bool InArc){
                const int Section=32+Slot;
                const bool Lit=InArc&&Air.Daylight<.5&&RangeM<Visibility;
                const double Radius=L<50?.19:Slot<2?1.05:.73;
                if(!Mesh){
                    if(Lit)GroupHull(TEXT("lamp"),FMath::Min(Slot,2),FTransform(FQuat::Identity,Pose.TransformPosition(Pos*100),FVector(Radius*.02)));
                    return;
                }
                if(Lit&&!Mesh->GetMaterial(Section)){
                    TArray<FVector> Points;
                    for(const auto& D:{FVector(1,0,0),FVector(0,1,0),FVector(-1,0,0),FVector(0,-1,0),FVector(0,0,1),FVector(0,0,-1)})
                        Points.Add((Pos+Radius*D)*100);
                    TArray<int32> Triangles;
                    for(int K=0;K<4;K++)Triangles.Append({K,(K+1)%4,4,(K+1)%4,K,5});
                    Mesh->CreateMeshSection(Section,Points,Triangles,{},{},{},{},false);
                    auto* Light=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M_TridentHull.M_TridentHull")),this);
                    Light->SetVectorParameterValue(TEXT("Haze"),Color*23);
                    Light->SetVectorParameterValue(TEXT("Loss"),FLinearColor(1,0,0));
                    Mesh->SetMaterial(Section,Light);
                }
                if(Mesh->GetMaterial(Section))Mesh->SetMeshSectionVisible(Section,Lit);
            };
            const double Height=L<50?8:L<100?14:Trip.Model==TEXT("roro")?36:Trip.Model==TEXT("passenger")?35:26;
            const double BridgeStation=Trip.Model==TEXT("roro")?.32:L<50?.14:-.355;
            Lamp(0,{BridgeStation*L,-B*.505,Height},FLinearColor::Red,Underway&&Aspect>=-112.5&&Aspect<=0);
            Lamp(1,{BridgeStation*L,B*.505,Height},FLinearColor::Green,Underway&&Aspect<=112.5&&Aspect>=0);
            Lamp(2,{L*.425,0,L<50?8.:L<100?14.:Height+1},FLinearColor::White,!Underway||fabs(Aspect)<=112.5);
            Lamp(3,{-.355*L,0,Height+10},FLinearColor::White,L>=50&&Underway&&fabs(Aspect)<=112.5);
            Lamp(4,{-.502*L,0,Height*.39},FLinearColor::White,Underway?fabs(Aspect)>112.5:L>=50);
        }
    }
    PreviousDetail=MoveTemp(Detail);
    SubmitFleet(BatchTint,BatchVisibility);
    for(auto It=Models.CreateIterator();It;++It)if(!Retain.Contains(It.Key())){
        It.Value()->DestroyComponent(); It.RemoveCurrent();
    }
    if(Catalog&&Follow&&Models.Contains(SelectedTrip)){
        auto* Target=Models[SelectedTrip].Get();
        const double L=Fleet.Trips[Fleet.ById[SelectedTrip]].LengthM;
        const FVector Offset=Target->GetComponentQuat().RotateVector(FRotator(10+8*Flyby,42+70*Flyby,0).Vector())*(L*119+1900);
        const FVector Aim=Target->GetComponentLocation()+Target->GetUpVector()*L*4.8;
        const auto Up=(WorldPoint(ShipLLH+FVector(0,0,10))-WorldPoint(ShipLLH)).GetSafeNormal();
        SetActorLocationAndRotation(Aim+Offset,FRotationMatrix::MakeFromXZ(-Offset,Up).Rotator());
        Observer=Ship->GetComponentQuat().UnrotateVector(GetActorLocation()-WorldPoint(ShipLLH))*.01;
        if(Water)Water->SetVectorParameterValue(TEXT("Observer"),FLinearColor(Observer));
    }else if(TrafficFilm&&Follow&&Models.Contains(400000)){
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
            if(const auto* Move=Fleet.Moves.Find(Trip.Id)){
                for(const auto& Leg:Trip.Legs)if(Move->Start>=Leg.Begin&&Move->Start<Leg.End){
                    FVector PrevPoint=FVector::ZeroVector;
                    for(int J=0;J<=40;J++){
                        const double At=Move->Start+(Move->Peak-Move->Start)*J/20;
                        const auto Ref=Leg.At(At),Offset=Move->At(At);
                        const auto Pos=Trident::Move({Ref.X,Ref.Y},{Offset.X,Offset.Y});
                        const FVector Pt=Project(View->WorldPoint({Pos.Longitude,Pos.Latitude,0}));
                        if(J)DrawLine(PrevPoint.X,PrevPoint.Y,Pt.X,Pt.Y,Mint,3);
                        PrevPoint=Pt;
                    }
                }
            }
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
        DrawText(FString::Printf(TEXT("%s    %s    %.1f kn"),*Trip.Route,Fleet.Moves.Contains(Trip.Id)?TEXT("Avoiding"):Trip.State(Time),Pick->Knots),Gold,X+12,Y+53);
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
        TSet<FString> Loaded;
        for(const auto& Trip:Fleet.Trips){
            if(Trip.Model.IsEmpty()||Loaded.Contains(Trip.Model))continue;
            auto* ProbeHull=NewObject<UProceduralMeshComponent>(this);
            if(!LoadModel(ProbeHull,TEXT("Fleet_")+Trip.Model+TEXT(".dat"))||ProbeHull->GetNumSections()<3){
                Problem=TEXT("Hull loading failed");return;
            }
            Loaded.Add(Trip.Model);
            ProbeHull->DestroyComponent();
        }
        if(Loaded.Num()!=11){Problem=TEXT("Incomplete fleet");return;}
        UE_LOG(LogTemp,Display,TEXT("Civil loaded 11 distinct hulls"));
        if(!Fleet.Verify()){Problem=TEXT("Civil dwell or fleet integrity failed");return;}
        if(ResumeTest||Cold)Key(EKeys::F9);
        else{Sim->Running=true; Advance(60); Sim->Running=false;}
        if(Sim->Running||Sim->Seconds!=(Cold?120:60)||((ResumeTest||Cold)&&Notice!=TEXT("Restored paused"))||!Choose(Sim->Seconds,true)){
            Problem=TEXT("Civil restore or queue failed");return;
        }
        if(!Fleet.Moves.Contains(400001)){Problem=TEXT("Passing plan missing");return;}
        const auto& Trip=Fleet.Trips[Fleet.ById[SelectedTrip]];
        if(Trip.Id!=100070||fabs(Trip.Release-3322.209)>.01||Trip.Arrive>Sim->Seconds){Problem=TEXT("Queue identity failed");return;}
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
        if(!PreviousDetail.Contains(400000)||(!Models.Contains(400000)&&!GroupedCount)){Problem=TEXT("Tanker activation failed");return;}
        MeshBudget=0;
    }
    if(Step==3){
        if(Models.Num()||GroupedCount||Fleet.Nearby({ShipLLH.X,ShipLLH.Y},1500).Num()==0){Problem=TEXT("Budget changed traffic");return;}
        MeshBudget=12;
    }
    if(Step==4){
        if(!PreviousDetail.Contains(400000)||(!Models.Contains(400000)&&!GroupedCount)){Problem=TEXT("Reacquisition failed");return;}
        Key(EKeys::V);
    }
    if(Step==5){
        if(Models.Num()||GroupedCount){Problem=TEXT("Unload failed");return;}
        Key(EKeys::M);
        if(ResumeTest){Sim->Running=true;Advance(60);Sim->Running=false;Key(EKeys::F5);}
        // Compare the actual closest approach with the schedule without the detour.
        double Direct=1.e9,Steered=1.e9;
        Sim->Rate=0; Key(EKeys::SpaceBar);
        while(Sim->Seconds<1220&&Sim->Running){
            Advance(2);
            Fleet.Sample(Sim->Seconds);
            const auto* Passing=Fleet.Active.FindByPredicate([&](const auto& C){return Fleet.Trips[C.Trip].Id==400001;});
            if(!Passing){Problem=TEXT("Feeder unexpectedly exited");return;}
            auto RangeTo=[&](FVector2D Q){
                return hypot((Q.X-Sim->Nav.Fix.Longitude)*106000,(Q.Y-Sim->Nav.Fix.Latitude)*110630);
            };
            Direct=FMath::Min(Direct,RangeTo(Fleet.Trips[Passing->Trip].Legs[0].At(Sim->Seconds)));
            Steered=FMath::Min(Steered,RangeTo(Passing->LL));
        }
        UE_LOG(LogTemp,Display,TEXT("Civil closest approach direct %.1f m steered %.1f m"),Direct,Steered);
        if(Direct>250||Steered<700||Fleet.Moves.Contains(400001)){Problem=TEXT("Passing margin or recovery failed");return;}
        Sim->Rate=5;Advance(20);
        if(Sim->Running||Sim->Seconds!=108887){Problem=TEXT("Civil passage failed");return;}
        UE_LOG(LogTemp,Display,TEXT("Civil test passed voyage %d"),Sim->Seconds);
        FPlatformMisc::RequestExit(false);return;
    }
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Traffic%d.png"),Step++),false,false);
}

void AStudyPawn::FleetStep()
{
    if(FScreenshotRequest::IsScreenshotRequested())return;
    if(!ReadyAt){ReadyAt=FPlatformTime::Seconds();Deadline=ReadyAt+360;return;}
    if(FPlatformTime::Seconds()-ReadyAt<2)return;
    if(Step>=960){
        UE_LOG(LogTemp,Display,TEXT("Fleet showcase passed"));
        FPlatformMisc::RequestExit(false);return;
    }
    const int Scene=Step/96;
    Flyby=(Step%96)/96.;
    const TCHAR* Types[]={TEXT("lng"),TEXT("lpg"),TEXT("roro"),TEXT("feeder"),TEXT("passenger"),TEXT("fishing"),TEXT("coaster"),TEXT("container")};
    const TCHAR* Titles[]={TEXT("01    /    LNG carrier"),TEXT("02    /    LPG carrier"),TEXT("03    /    Vehicle carrier"),TEXT("04    /    Geared feeder"),
        TEXT("05    /    Passenger ship"),TEXT("06    /    Fishing boat"),TEXT("07    /    Coastal cargo"),TEXT("08    /    Navigation lights"),
        TEXT("09    /    Head-on encounter"),TEXT("10    /    Colon roadstead")};
    if(Step%96==0){
        Fleet.Moves.Reset();
        Sim->Seconds=0;Sim->Fraction=0;Sim->Units=0;Sim->Rate=0;Index=0;
        SelectWeather(Trident::Front,0);
        FilmTitle=Titles[Scene]; Follow=Scene<8;
        if(Follow){
            bool Found=false;
            for(int H=0;H<720&&!Found;H++){
                Fleet.Sample(H*3600);
                for(const auto& C:Fleet.Active){
                    const auto& Trip=Fleet.Trips[C.Trip];
                    if(Trip.Model!=Types[Scene]||C.Knots<4||Trip.Legs.Last().End<=H*3600+10)continue;
                    SelectedTrip=Trip.Id; Sim->Seconds=H*3600;Found=true;break;
                }
            }
            if(!Found){Problem=TEXT("No suitable scheduled sailing");return;}
            SelectWeather(Trident::Crosswind,Scene==7?4*3600:16*3600);
            FilmNote=Scene==7?TEXT("Night preset    /    Starboard aspect"):TEXT("Scheduled vessel    /    Daylight preset    /    Real time");
        }else{
            Sim->Running=true;Sim->Rate=2;
            if(Scene==8){
                FilmNote=TEXT("Mint   Starboard alteration     White   Scheduled track");
                SelectedTrip=400001;
            }else{
                FilmNote=TEXT("Atlantic arrivals    /    Amber   Holding positions");
                SelectedTrip=100070;
            }
        }
    }
    if(Follow){
        Sim->Fraction+=1./24;
        if(Sim->Fraction>=1){Sim->Fraction-=1;Sim->Seconds++;}
    }else if(Scene==8){
        Advance(12./60); Eye={-76.85,17.742,8100.-1450*sin(PI*Flyby)};
    }else{
        Advance(48./60); Eye={-80.013,9.684,56000.-20000*Flyby};
    }
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Fleet%04d.png"),++Step),false,false);
}
