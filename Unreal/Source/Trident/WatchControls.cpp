#include "WorldStudy.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

bool AStudyPawn::LoadDrones()
{
    TArray<FString> Lines;
    if(!FFileHelper::LoadFileToStringArray(Lines,*(FPaths::ProjectContentDir()/TEXT("Drones.csv"))))return false;
    TSet<FString> Names;
    TSet<int> Ids;
    Drones.SetNum(24);
    for(const auto& Row:Lines){
        TArray<FString> V;
        int Id;
        if(Row.ParseIntoArray(V,TEXT(","),false)!=13||!LexTryParseString(Id,*V[0])||Id<1001||Id>1024||Ids.Contains(Id))return false;
        Ids.Add(Id);V.RemoveAt(0);
        if(Names.Contains(V[1])||V[1].IsEmpty()||V[0]!=(Id<1009?TEXT("UAV"):Id<1017?TEXT("USV"):TEXT("UUV")))return false;
        auto& D=Drones[Id-1001];
        D.Family=V[0];D.Name=V[1];D.Shape=V[2];D.Job=V[3];D.Handling=V[4];D.Energy=V[5];D.Sensor=V[6];
        if(!LexTryParseString(D.Length,*V[7])||!LexTryParseString(D.Width,*V[8])||!LexTryParseString(D.Hours,*V[9])||
           !LexTryParseString(D.Knots,*V[10])||!LexTryParseString(D.Slots,*V[11])||
           FMath::Min(D.Length,D.Width)<=0||D.Hours<=0||D.Knots<=0||D.Slots<=0)return false;
        Names.Add(D.Name);
    }
    return Ids.Num()==24;
}

TArray<int> AStudyPawn::VisibleReports() const
{
    TArray<int> List;
    for(int I=0;I<Watch.Reports.Num();I++)
        if(!Filter||int(Watch.Reports[I].Source)+1==Filter)List.Add(I);
    List.StableSort([&](int I,int J){
        const auto& A=Watch.Reports[I];const auto& B=Watch.Reports[J];
        if(Ordering==1)return A.Bearing<B.Bearing;
        if(Ordering==2)return A.Time>B.Time;
        if(Ordering==3)return A.Confidence(Sim->Seconds)>B.Confidence(Sim->Seconds);
        return A.Number<B.Number;
    });
    return List;
}
namespace {
int Occupied(const TArray<FDroneCard>& Cards,const FWatch& W,bool Air)
{
    int Total=0;
    for(int I=0;I<Cards.Num();I++)if((I<8)==Air)
        Total+=W.Counts[I]*(Cards[I].Slots+(W.Kits[I]?1:0));
    return Total;
}
}
int AStudyPawn::UsedSlots(bool Air) const {return Occupied(Drones,Watch,Air);}
bool AStudyPawn::FitsStores(const FWatch& Candidate) const
{
    return Occupied(Drones,Candidate,true)<=12&&Occupied(Drones,Candidate,false)<=18;
}
void AStudyPawn::ClickWatch(double X,double Y)
{
    for(int I=Buttons.Num()-1;I>=0;I--){
        const auto& B=Buttons[I];
        if(X>=B.Min.X&&Y>=B.Min.Y&&X<B.Max.X&&Y<B.Max.Y){Dispatch(B.Code);return;}
    }
}
void AStudyPawn::GuideToggle()
{
    Guide=!Guide;Sim->Running=false;Buttons.Reset();
    Notice=TEXT("Paused   /   Space to continue");
}
void AStudyPawn::Preferences(bool Save)
{
    if(Trial||bSmoke)return;
    const auto Path=FPaths::ProjectSavedDir()/TEXT("BridgeDisplay.ini");
    if(Save){
        if(!FFileHelper::SaveStringToFile(FString::Printf(TEXT("%d%d%d"),DetailMode,int(Contrast),int(Steady)),*Path))
            Notice=TEXT("Display changes for this session only");
    }else{
        FString S;
        if(FFileHelper::LoadFileToString(S,*Path)&&S.Len()==3&&S[0]>='0'&&S[0]<='2'){
            DetailMode=S[0]-'0';Contrast=S[1]=='1';Steady=S[2]=='1';
        }
    }
}
void AStudyPawn::Dispatch(int Code)
{
    if(Code==1||Code==13||Code==24||Code==25||Code>=1000)RevealSelection=true;
    if(Code==29){GuideToggle();return;}
    if(Code==30)DetailMode=(DetailMode+1)%3;
    if(Code==31)Contrast=!Contrast;
    if(Code==32){
        if(Steady)Orbit+=FixedHeading-Sim->Nav.Heading;
        FixedHeading=Sim->Nav.Heading;Steady=!Steady;
    }
    if(Code>=30&&Code<=32){Preferences(true);return;}
    if(Code>=1&&Code<=4){Desk=Code-1;Page=0;Probe=Desk==3;}
    if(Code==5){Sim->Running=!Sim->Running;Notice=Sim->Running?TEXT("Voyage underway"):TEXT("Space to continue");}
    if(Code==6)Sim->Rate=(Sim->Rate+1)%6;
    if(Code==7)Follow=!Follow;
    if(Code==8)Watch.Antenna=!Watch.Antenna;
    if(Code==9)Watch.Interference=!Watch.Interference;
    if(Code==10)Watch.Receiver=!Watch.Receiver;
    if(Code==11)Watch.Lookout=!Watch.Lookout;
    if(Code==12)Watch.AIS=!Watch.AIS;
    if(Code==22)DockLeft=!DockLeft;
    if(Code==23)PanelWidth=PanelWidth==325?395:PanelWidth==395?465:325;
    if(Code==24){Filter=(Filter+1)%4;Page=0;Watch.Selected=0;}
    if(Code==25){Ordering=(Ordering+1)%4;Page=0;}
    if(Code==13||Code==24){
        const auto List=VisibleReports();
        const int I=List.IndexOfByPredicate([&](int Id){return Watch.Reports[Id].Number==Watch.Selected;});
        if(List.Num())Watch.Selected=Watch.Reports[List[(I+1)%List.Num()]].Number;
    }
    if(Code>=26&&Code<=28){
        auto& Qty=Watch.Counts[Drone];auto& Kit=Watch.Kits[Drone];
        const int Was=Qty,PrevKit=Kit;
        if(Code==26)Qty--;
        if(Code==27)Qty++;
        if(Code==28)Kit=(Kit+1)%3;
        if(Qty<0||Qty>4||!FitsStores(Watch)){
            Notice=Qty<0?TEXT("None aboard"):Qty>4?TEXT("Shore stock exhausted"):TEXT("Insufficient stowage");
            Qty=Was;Kit=PrevKit;
        }else Notice=FString::Printf(TEXT("%s   /   %d aboard"),*Drones[Drone].Name,Qty);
    }
    if(Code==14){Centered=true;Follow=false;Eye.Z=34000;}
    if(Code==15)Desk=Desk==2?0:2;
    if(Code==16||Code==17){
        if(Desk==2)Drone=(Drone+(Code==16?1:23))%24;
        else Page=FMath::Max(0,Page+(Code==16?1:-1));
    }
    if(Code==18)Turntable=fmod(Turntable+35,360.);
    if(Code==19){Sim->Nav.Manual=!Sim->Nav.Manual;Sim->Nav.Order=Sim->Nav.Heading;LastForecast=-1;Preview=0;}
    if(Code==20)Sim->Speed=FMath::Max(1,Sim->Speed-1);
    if(Code==21)Sim->Speed=FMath::Min(24,Sim->Speed+1);
    if(Code>=100&&Code<124)Drone=Code-100;
    if(Code>=1000){Watch.Selected=Code-1000;Desk=0;}
    if(Code>=8&&Code<=12){
        Watch.Log(Sim->Seconds,Code==8?(Watch.Antenna?TEXT("Antenna raised"):TEXT("Antenna down")):
            Code==9?(Watch.Interference?TEXT("Interference high"):TEXT("Interference clear")):
            Code==10?(Watch.Receiver?TEXT("Receiver on"):TEXT("Receiver off")):
            Code==11?(Watch.Lookout?TEXT("Lookout posted"):TEXT("Lookout off")):
            Watch.AIS?TEXT("AIS on"):TEXT("AIS off"));
    }
}

void AStudyPawn::FilmStep()
{
    if(FScreenshotRequest::IsScreenshotRequested())return;
    if(!ReadyAt)ReadyAt=FPlatformTime::Seconds();
    if(FPlatformTime::Seconds()-ReadyAt<1)return;
    if(Step==0){
        ReadControls(0,EKeys::C);Watch={};Watch.Scan(*Sim,Fleet);
        Sim->Rate=1;Sim->Running=true;Notice=TEXT("Clear watch   /   Kingston");
    }
    if(Step==45){Dispatch(23);Dispatch(23);Dispatch(25);Notice=TEXT("Sorted by true bearing");}
    if(Step==90){Dispatch(22);Dispatch(24);Dispatch(25);Dispatch(25);Notice=TEXT("Lookout   /   best quality first");}
    if(Step==145){
        Dispatch(24);ReadControls(0,EKeys::F);Sim->Running=true;
        Notice=TEXT("Fog   /   passive bearings");
    }
    if(Step==204){Dispatch(2);Notice=TEXT("Loss of signal   /   aging");}
    if(Step==250){Dispatch(22);Dispatch(23);Dispatch(1);Dispatch(24);Dispatch(24);ReadControls(0,EKeys::C);Follow=true;}
    if(Step<250)Advance(1./15.);
    if(Step>=250&&Step<310){Sim->Rate=0;Sim->Running=true;Advance(1./15.);}
    if(Step==310){Sim->Running=false;Follow=false;Dispatch(3);Dispatch(101);Notice=TEXT("Air detachment");}
    if(Step==330||Step==340||Step==406||Step==478||Step==544)Dispatch(27);
    if(Step==350||Step==425||Step==495)Dispatch(28);
    if(Step==385)Dispatch(110);
    if(Step==460)Dispatch(120);
    if(Step==530)Dispatch(117);
    if(Step>=310)Turntable=22+(Step-310)*1.65;
    if(Step>=600){
        if(UsedSlots(true)!=4||UsedSlots(false)!=12){Problem=TEXT("Film manifest mismatch");return;}
        UE_LOG(LogTemp,Display,TEXT("Watch passed film"));FPlatformMisc::RequestExit(false);return;
    }
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Bridge%04d.png"),Step++),false,false);
}
void AStudyPawn::WatchStep()
{
    if(FScreenshotRequest::IsScreenshotRequested())return;
    const double Now=FPlatformTime::Seconds();
    if(!ReadyAt)ReadyAt=Now;
    if(Now-ReadyAt<.7)return;
    ReadyAt=0;
    auto Key=[this](FKey K){ReadControls(0,K);};
    auto Count=[&](EReport Channel){return Watch.Reports.FilterByPredicate([&](const auto& R){return R.Source==Channel;}).Num();};
    if(FParse::Param(FCommandLine::Get(),TEXT("WatchResume"))){
        if(!Step){
            Key(EKeys::F9);
            if(Watch.Counts[0]!=2||Watch.Kits[0]!=1||!Watch.Reports.Num()||Watch.Reports[0].Trail.Num()<2||Sim->Seconds!=210||Sim->Running||!Count(EReport::Intercept)||Watch.LastScan!=210){Problem=TEXT("Watch restore failed");return;}
            ++Step;return;
        }
        Sim->Rate=5;Sim->Running=true;
        auto Baseline=*Sim;
        Baseline.Advance(20,Track.Last().Z);
        Advance(20);
        if(Sim->Seconds!=Baseline.Seconds||Sim->Units!=Baseline.Units||DistanceM()<Track.Last().Z||Sim->Running){Problem=TEXT("Watch passage failed");return;}
        UE_LOG(LogTemp,Display,TEXT("Watch passed arrival and restart %d"),Sim->Seconds);
        FPlatformMisc::RequestExit(false);return;
    }
    if(Step==0){
        if(!FWatch::Verify()||Truth||ShowTraffic){Problem=TEXT("Watch geometry failed");return;}
        Key(EKeys::M);
        // Isolate one scripted feeder at the regional front's rain maximum.
        FCivilTraffic Fixture;
        Fixture.Trips.Add(Fleet.Trips[Fleet.ById[400001]]);
        const FVector2D Target(-77.57,13.17);
        Fixture.Active.Add({0,Target,0,12});
        Fixture.Cells.FindOrAdd(FMath::FloorToInt(Target.X*5)+10000*FMath::FloorToInt(Target.Y*5)).Add(0);
        const auto StartFix=Sim->Nav.Fix;
        for(int Wet=0;Wet<2;Wet++){
            SelectWeather(Wet?Trident::Front:Trident::Crosswind,16*3600);
            Sim->Nav.Fix={-77.6,13.17};
            const double Rain=Sim->At(Sim->Nav.Fix,0).Rain.value_or(0);
            Watch={};Watch.Scan(*Sim,Fixture);
            Sim->Nav.Fix=StartFix;
            UE_LOG(LogTemp,Display,TEXT("Watch offshore %.1f mm/h %d visual %d passive"),Rain,Count(EReport::Sight),Count(EReport::Intercept));
            if((Wet&&Rain<20)||Count(EReport::Sight)!=1-Wet||Count(EReport::Intercept)!=1){Problem=TEXT("Rain comparison failed");return;}
        }
        Key(EKeys::C);Watch={};Watch.Scan(*Sim,Fleet);
        UE_LOG(LogTemp,Display,TEXT("Watch clear %d visual %d passive"),Count(EReport::Sight),Count(EReport::Intercept));
        if(!Count(EReport::Sight)||!Count(EReport::Intercept)){Problem=TEXT("Clear reports missing");return;}
        const auto Clear=Watch;
        if(HullLevel(240,-1)!=0||HullLevel(150,0)!=0||HullLevel(150,1)!=1||HullLevel(51,1)!=1||HullLevel(51,2)!=2||
            InView(GetActorLocation()-GetActorForwardVector()*100000,70)){Problem=TEXT("View selection or detail deadband");return;}
        const auto SavedEye=Eye;
        const int SavedBudget=MeshBudget;
        const bool WasFollowing=Follow;
        Follow=true;
        const auto OriginalPose=GetActorTransform();
        const auto* Tanker=Fleet.Active.FindByPredicate([&](const auto& C){return Fleet.Trips[C.Trip].Id==400000;});
        if(!Tanker){Problem=TEXT("No test target");return;}
        const FVector Center=WorldPoint({Tanker->LL.X,Tanker->LL.Y,0});
        for(int Lod=0;Lod<3;Lod++){
            const double TestRange=Lod==0?300:Lod==1?1750:9500;
            SetActorLocation(Center-GetActorForwardVector()*TestRange*100);
            SyncFleet();
            const int* Observed=PreviousDetail.Find(400000);
            if(!Observed||*Observed!=Lod||Models.Contains(400000)!=(Lod==0)||(Lod&&!GroupedCount)){
                Problem=FString::Printf(TEXT("Tanker detail %d expected, saw %d"),Lod,Observed?*Observed:-1);return;
            }
        }
        SetActorLocation(Center+GetActorForwardVector()*100000);
        SyncFleet();
        if(PreviousDetail.Contains(400000)){Problem=TEXT("Behind-camera hull retained");return;}
        SetActorTransform(OriginalPose);
        UE_LOG(LogTemp,Display,TEXT("Watch hull near, middle, far and offscreen passed"));
        Eye+=FVector(10000,20000,80000);MeshBudget=0;SyncFleet();
        Watch={};Watch.Scan(*Sim,Fleet);
        if(Models.Num()||GroupedCount||Watch.Encode()!=Clear.Encode()){Problem=TEXT("Render state changed observations");return;}
        Eye=SavedEye;MeshBudget=SavedBudget;Follow=WasFollowing;SyncFleet();
        for(const auto& R:Clear.Reports)if(R.Source==EReport::Intercept&&(R.RangeM>=0||R.Description!=TEXT("Navigation pulses"))){Problem=TEXT("Intercept leaked identity");return;}
        Watch={};Watch.Receiver=false;Watch.Scan(*Sim,Fleet);
        if(Count(EReport::Intercept)){Problem=TEXT("Disabled receiver reported");return;}
        Watch={};Watch.Antenna=false;Watch.Scan(*Sim,Fleet);
        if(Count(EReport::Intercept)){Problem=TEXT("Antenna test failed");return;}
        Watch={};Watch.AIS=true;Watch.Scan(*Sim,Fleet);
        FWatch Copy;
        if(!Copy.Decode(Watch.Encode())||Copy.Encode()!=Watch.Encode()){Problem=TEXT("Report archive failed");return;}
        if(!Count(EReport::Beacon)){Problem=TEXT("Cooperative report absent");return;}
        Watch={};Watch.Interference=true;Watch.Scan(*Sim,Fleet);
        const auto* Jam=Watch.Reports.FindByPredicate([](const auto& R){return R.Source==EReport::Intercept;});
        if(!Jam||Jam->Error<10){Problem=TEXT("Interference failed");return;}
        Watch=Clear;
        Dispatch(22);Dispatch(23);Dispatch(24);Dispatch(25);
        const auto Sorted=VisibleReports();
        if(!DockLeft||PanelWidth!=395||Sorted.Num()!=Count(EReport::Sight)){Problem=TEXT("Panel or filter failed");return;}
        for(int J=1;J<Sorted.Num();J++)if(Watch.Reports[Sorted[J]].Bearing<Watch.Reports[Sorted[J-1]].Bearing){Problem=TEXT("Sort failed");return;}
        Dispatch(24);Dispatch(24);Dispatch(24);
        const int Initial=Sim->Seconds;
        for(int I=1;I<=8;I++){Sim->Seconds=15*I;Watch.Scan(*Sim,Fleet);}
        Sim->Seconds=Initial;
        if(!Watch.Reports.ContainsByPredicate([](const auto& Row){return Row.Evidence>=1.25&&Row.Trail.Num()==9;})){Problem=TEXT("Recognition history failed");return;}
        Watch=Clear;
    }
    if(Step==1){
        Key(EKeys::F); Watch={}; Watch.Scan(*Sim,Fleet);
        UE_LOG(LogTemp,Display,TEXT("Watch fog %d visual %d passive"),Count(EReport::Sight),Count(EReport::Intercept));
        if(Count(EReport::Sight)||!Count(EReport::Intercept)){Problem=TEXT("Fog channel separation failed");return;}
        auto* Pulse=Watch.Reports.FindByPredicate([](const auto& R){return R.Key==400001&&R.Source==EReport::Intercept;});
        if(!Pulse){Problem=TEXT("Scripted signal missing");return;}
        Watch.Selected=Pulse->Number;
    }
    if(Step==2){
        Sim->Running=true;Advance(210);Sim->Running=false;
        auto* R=Watch.Reports.FindByPredicate([](const auto& Row){return Row.Key==400001&&Row.Source==EReport::Intercept;});
        if(!R||R->Time!=105||!R->Stale(210)||R->Spread(210)<=R->Error||Models.Num()||GroupedCount){Problem=TEXT("Silence and aging failed");return;}
        Dispatch(103);Dispatch(27);Dispatch(27);
        if(UsedSlots(true)!=7){Problem=TEXT("Air limit failed");return;}
        Dispatch(26);Dispatch(100);Dispatch(27);Dispatch(27);Dispatch(28);
        Dispatch(113);Dispatch(27);Dispatch(27);Dispatch(28);Dispatch(27);
        if(UsedSlots(false)!=18||UsedSlots(true)!=4){Problem=TEXT("Loadout limits failed");return;}
        Dispatch(100);
        Key(EKeys::F5);
        if(Notice!=TEXT("Checkpoint saved")){Problem=TEXT("Watch checkpoint failed");return;}
        Key(EKeys::F2);
    }
    if(Step==3){
        Sim->Running=true;Advance(210);Sim->Running=false;
        if(Watch.Reports.ContainsByPredicate([](const auto& R){return R.Key==400001&&R.Source==EReport::Intercept;})){Problem=TEXT("Report expiry failed");return;}
        Key(EKeys::F3);
    }
    if(Step==4){
        const auto* Hit=Buttons.FindByPredicate([](const auto& B){return B.Code==108;});
        if(!Hit){Problem=TEXT("Catalog hit target absent");return;}
        const auto Middle=(Hit->Min+Hit->Max)*.5;
        ClickWatch(Middle.X,Middle.Y);
        if(Drone!=8){Problem=TEXT("Catalog selection failed");return;}
        Dispatch(110);
    }
    if(Step==5)Dispatch(117);
    if(Step==6){Key(EKeys::F10);if(!Truth){Problem=TEXT("Truth switch failed");return;}}
    if(Step==7){Key(EKeys::F10);Key(EKeys::C);Key(EKeys::V);}
    if(Step==8){Key(EKeys::V);Key(EKeys::F4);}
    if(Step==9){Key(EKeys::F1);Key(EKeys::M);Key(EKeys::Three);}
    if(Step==10){
        Key(EKeys::F1);Sim->Running=true;Key(EKeys::F6);Key(EKeys::SpaceBar);
        Key(EKeys::F7);Key(EKeys::F8);Key(EKeys::D);
        if(!Guide||Sim->Running||!Contrast||!Steady||DetailMode!=2){Problem=TEXT("Display options failed");return;}
    }
    if(Step==11){
        const auto* Close=Buttons.FindByPredicate([](auto B){return B.Code==29;});
        if(!Close){Problem=TEXT("Missing guide close");return;}
        const auto Midpoint=(Close->Min+Close->Max)*.5;
        ClickWatch(Midpoint.X,Midpoint.Y);
        if(Guide||Sim->Running){Problem=TEXT("Guide resume failed");return;}
        Key(EKeys::U);
    }
    if(Step==12){
        for(const auto* Kind:{TEXT("bulk"),TEXT("coaster"),TEXT("container"),TEXT("feeder"),TEXT("fishing"),TEXT("lng"),TEXT("lpg"),TEXT("passenger"),TEXT("roro"),TEXT("tanker"),TEXT("tug")}){
            for(int Detail=1;Detail<=2;Detail++)GroupHull(Kind,Detail,FTransform::Identity);
        }
        SubmitFleet(FLinearColor::Black,40000);
        if(GroupedCount!=22||!Problem.IsEmpty()){Problem=TEXT("Hull family coverage");return;}
        Key(EKeys::F1);Key(EKeys::R);
        if(Truth||Watch.Receiver){Problem=TEXT("Bridge controls failed");return;}
        UE_LOG(LogTemp,Display,TEXT("Watch passed reports and controls"));FPlatformMisc::RequestExit(false);return;
    }
    FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Watch%d.png"),Step++),false,false);
}
