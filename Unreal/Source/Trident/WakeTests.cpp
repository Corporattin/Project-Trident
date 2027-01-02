#include "WorldStudy.h"
#include "WakeSession.h"
#include "WakeDesk.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include <source_location>
#include "Misc/FileHelper.h"
#include "GameFramework/PlayerController.h"

void AStudyPawn::LiveStep()
{
    const bool Measure=FParse::Param(FCommandLine::Get(),TEXT("WatchMeasure"));
    if(Measure){
        const double Now=FPlatformTime::Seconds();
        if(LastWatchFrame>0){
            FrameRows+=FString::Printf(TEXT("%d,%d,%d,%.5f,%.2f\n"),Step-1,int(OnBridge),Live->State.Time,
                (Now-LastWatchFrame)*1000,FPlatformMemory::GetStats().UsedPhysical/1048576.);
        }else FrameRows=TEXT("step,bridge,sim,ms,rss_mib\n");
        LastWatchFrame=Now;
    }
    if(FScreenshotRequest::IsScreenshotRequested())return;
    if(HoldFrames){
        if(OnBridge)LocalView();
        if(!Measure)FScreenshotRequest::RequestScreenshot(TestRoot/FString::Printf(TEXT("Watch%d-%03d.png"),LivePhase,WatchFrame++),true,false);
        --HoldFrames;return;
    }
    auto& L=*Live;
    const auto& S=L.State;
    auto Finish=[&](){
        const FString Result=FString::Printf(TEXT("WATCH journey passed phase %d"),LivePhase);
        if(Measure&&!FFileHelper::SaveStringToFile(FrameRows,*(TestRoot/FString::Printf(TEXT("Timing%d.csv"),LivePhase)))){
            FPlatformMisc::RequestExitWithStatus(false,1);return;
        }
        const bool Saved=FFileHelper::SaveStringToFile(Result,*(TestRoot/FString::Printf(TEXT("Phase%d.ok"),LivePhase)));
        FPlatformMisc::RequestExitWithStatus(false,Saved?0:1);
    };
    auto Check=[&](bool Pass,std::source_location Where=std::source_location::current()){
        if(!Pass){
            UE_LOG(LogTemp,Error,TEXT("WATCH divergence line %d phase %d step %d t=%d action=%s notice=%s"),int(Where.line()),LivePhase,Step,S.Time,*L.Journal,*L.Notice);
            FPlatformMisc::RequestExitWithStatus(false,1);
        }
        return Pass;
    };
    if(!Step&&LivePhase==11){
        if(!Check(L.OceanRun.Load(TestRoot/TEXT("Checks"),LiveSeed)&&L.OceanRun.Verify()))return;
        UE_LOG(LogTemp,Display,TEXT("WATCH journey passed phase %d"),LivePhase);
        Finish();return;
    }
    if(!Step&&LivePhase==9){
        auto& D=L.Studio;
        D.Root=TestRoot/TEXT("AuthorChecks");
        D.Restore();
        if(!Check(D.Store(D.Example(false)).IsEmpty()))return;
        const FString Original=D.Text;
        if(!Check(D.Change(5,TEXT("88")).IsEmpty()&&!L.InspectDraft().IsEmpty()&&D.Travel(false).IsEmpty()&&D.Text==Original))return;
        if(!Check(D.Change(8,D.Value(9)).IsEmpty()&&!L.InspectDraft().IsEmpty()&&D.Travel(false).IsEmpty()))return;
        if(!Check(L.InspectDraft().IsEmpty()&&D.Publish().IsEmpty()))return;
        const auto First=D.Revision;
        if(!Check(D.Change(3,TEXT("Other title")).IsEmpty()&&!D.Publish().IsEmpty()&&
            D.Travel(false).IsEmpty()&&Wake::Read(D.Root/TEXT("Active.txt"))==First))return;
        for(TCHAR Preset:{'C','O','J','H','D'}){
            if(!Check(L.Rehearse(Preset).IsEmpty()&&L.Disposable&&S.Fleet==(Preset=='D')))return;
            if(Preset=='C'&&!Check(!L.Command('H').IsEmpty()))return;
            if(Preset=='O'&&!Check(!L.Command('A').IsEmpty()))return;
            if(!Check(L.Command(Preset=='C'?'A':'H').IsEmpty()&&L.Command('E').IsEmpty()
                &&!FPaths::FileExists(L.Slot(2))&&!FPaths::FileExists(L.Slot(3))))return;
            if(Preset=='J'&&!Check(S.Results.size()==1&&!S.Results.front().Confirmed))return;
        }
        if(!Check(D.Text==Original&&Wake::Read(D.Root/TEXT("Active.txt"))==First))return;
        const auto H=D.Value(8);
        if(!Check(D.Change(8,D.Value(10)).IsEmpty()&&D.Change(10,H).IsEmpty()&&D.Change(2,TEXT("2")).IsEmpty()))return;
        if(!Check(D.Change(D.Count(),TEXT("third|Recovery|42016|129600|144000|154800|1800|200|0")).IsEmpty()))return;
        auto& Files=IFileManager::Get();
        const auto Staged=D.Root/TEXT("Active.txt.part");
        if(!Check(Files.MakeDirectory(*Staged,true)&&!D.Publish().IsEmpty()&&Wake::Read(D.Root/TEXT("Active.txt"))==First
            &&Files.DeleteDirectory(*Staged,false,false)))return;
        if(!Check(L.InspectDraft().IsEmpty()&&D.Publish().IsEmpty()&&D.Revision!=First))return;
        if(!Check(L.RunPublished(true,TEXT("Active.txt")).IsEmpty()&&L.Windows.Num()==3&&L.Book.Ships[0].Id==TEXT("swift")))return;
        for(int K=0;K<6&&!L.Done();++K)if(!Check(L.Command('E').IsEmpty()))return;
        if(!Check(L.Done()&&S.Results.size()==3&&L.RunPublished(false,TEXT("Rollback.txt")).IsEmpty()&&L.Windows.Num()==2))return;
        FString Bad;
        if(!Check(!D.ReadPublished(TEXT("../bad"),Bad).IsEmpty()))return;
        if(!Check(FFileHelper::SaveStringToFile(TEXT("Trident-1 truncated\ninvalid"),*(D.Root/TEXT("Import.trident")))
            &&!D.ReadPublished({},Bad).IsEmpty()&&Wake::Read(D.Root/TEXT("Active.txt"))==D.Revision))return;
        Wake::Definition Wrong;FString Config;
        if(!Check(!D.Validate(Original.Replace(TEXT("orra.1"),TEXT("missing.2")),Wrong,Config).IsEmpty()))return;
        UE_LOG(LogTemp,Display,TEXT("WATCH journey passed phase %d"),LivePhase);
        Finish();return;
    }
    if(!Step&&LivePhase==7){
        WatchAction('R');WatchAction('H');WatchAction('E');
        L.RestoreKeys(TestRoot);
        if(!Check(L.Remapping&&L.Logical('E')=='H'&&L.Physical('H')=='E'))return;
        WatchAction('Z');WatchAction('X');
        if(!Check(!L.Remapping&&L.Bindings==L.Defaults()))return;
        const auto Root=TestRoot/TEXT("Faults");
        if(!Check(L.Start(Root,false,LiveSeed).IsEmpty()))return;
        if(!Check(S.Claims(L.Windows[0])==2&&S.Latest(L.Windows[0],S.Time)<0))return;
        auto Relay=S;Relay.Time=120;
        if(!Check(Relay.Claims(L.Windows[0])==2&&Relay.Latest(L.Windows[0],120)<0))return;
        for(const auto& Window:L.Windows)for(int Unit:{0,1}){
            Station::State NoEvidence;
            NoEvidence.Unit=Unit;NoEvidence.Close(Window);
            if(!Check(!NoEvidence.Results.front().Confirmed&&!NoEvidence.Results.front().Escorted))return;
        }
        const FString Staging=L.Slot(2)+TEXT(".pending");
        auto& Files=IFileManager::Get();
        if(!Check(Files.MakeDirectory(*Staging,true)&&!L.Command('H').IsEmpty()&&L.Generation==1&&S.Unit<0))return;
        if(!Check(Files.DeleteDirectory(*Staging,false,false)&&L.Command('H').IsEmpty()&&L.Command('N').IsEmpty()))return;
        const FString Kept=Wake::Read(L.Slot(2));
        if(!Check(FFileHelper::SaveStringToFile(TEXT("interrupted"),*L.Slot(3))))return;
        if(!Check(L.Start(Root,false,LiveSeed).IsEmpty()&&L.Generation==2&&S.Unit==0&&S.Time==0))return;
        if(!Check(L.Command('N').IsEmpty()&&S.Time==3600&&Wake::Read(L.Slot(2))==Kept))return;
        if(!Check(!L.Start(Root,false,LiveSeed+1).IsEmpty()&&Wake::Read(L.Slot(2))==Kept))return;
        if(!Check(L.Start(Root,false,LiveSeed).IsEmpty()&&S.Time==3600))return;
        const FString Before=L.Save(S,L.Journal,L.Generation);
        L.Region.Fields.Reset();
        if(!Check(!L.Command('E').IsEmpty()&&Before==L.Save(S,L.Journal,L.Generation)))return;
        if(!Check(L.Start(Root,false,LiveSeed).IsEmpty()&&Before==L.Save(S,L.Journal,L.Generation)))return;
        auto Missing=S;Missing.Unit=-1;Missing.Ships[0].Lost=true;Missing.Ships[1].Initial=0;
        if(!Check(!L.Apply(Missing,'H').IsEmpty()&&!L.Apply(Missing,'A').IsEmpty()))return;
        if(!Check(L.Apply(Missing,'E').IsEmpty()&&Missing.Results.size()==1&&Missing.Results[0].Unit<0))return;
        if(!Check(L.Start(Root,true,LiveSeed).IsEmpty()))return;
        for(int Rate:{1,60,7200}){
            const auto RateRoot=Root/FString::FromInt(Rate);
            if(!Check(L.Start(RateRoot,true,LiveSeed).IsEmpty()&&L.Command('H').IsEmpty()))return;
            const auto Original=S;
            auto Expected=Original;
            if(!Check(L.Apply(Expected,'T').IsEmpty()))return;
            L.Rate=Rate;L.Running=true;
            L.Advance(300./Rate);
            if(!Check(S.Time==240))return;
            L.Advance(0);
            if(!Check(S.Time==300&&S.Ships[0].Burn==Expected.Ships[0].Burn&&S.Ships[0].Miles==Expected.Ships[0].Miles))return;
            L.Running=false;
            if(!Check(!L.Advance(3600)&&S.Time==300))return;
        }
        if(!Check(L.Start(Root,true,LiveSeed).IsEmpty()))return;
        auto Thin=S;
        if(!Check(L.Apply(Thin,'E').IsEmpty()&&Thin.Results.size()==1))return;
        Thin.Ships[2].Initial=125000LL*3600+Thin.Ships[2].Burn;
        if(!Check(L.Apply(Thin,'F').IsEmpty()&&L.Apply(Thin,'E').IsEmpty()&&!Thin.Transferred&&
           !Thin.Service&&Thin.Ships[2].Supply==0&&Thin.Ships[0].Supply==0))return;
        auto Team=S;
        if(!Check(L.Apply(Team,'H').IsEmpty()&&L.Apply(Team,'J').IsEmpty()&&Team.Wing==1&&
            !L.Apply(Team,'A').IsEmpty()&&L.Apply(Team,'R').IsEmpty()))return;
        auto Handoff=Team;
        if(!Check(!L.Apply(Handoff,'K').IsEmpty()))return;
        auto Dusk=Team;
        for(int N=0;N<4;++N)if(!Check(L.Apply(Dusk,'N').IsEmpty()))return;
        if(!Check(L.Apply(Dusk,'K').IsEmpty()&&L.Apply(Dusk,'E').IsEmpty()&&Dusk.Unit==0&&Dusk.Ships[0].Free==108000))return;
        if(!Check(L.Apply(Handoff,'V').IsEmpty()&&L.Apply(Handoff,'O').IsEmpty()))return;
        for(int N=0;N<3;++N)if(!Check(L.Apply(Handoff,'N').IsEmpty()))return;
        for(int N=0;N<2;++N)if(!Check(L.Apply(Handoff,'T').IsEmpty()))return;
        auto Receiver=Handoff;Receiver.Unit=Handoff.Wing;
        double Separation=0;
        const bool Visible=L.Sight(Receiver,0,Separation);
        UE_LOG(LogTemp,Display,TEXT("WATCH transfer T%d join=%d accepted=%d visible=%d range=%.2f"),Handoff.Time,Handoff.Joined,int(Handoff.Accepted),int(Visible),Separation);
        if(!Check(Handoff.Joined>=0&&Handoff.Accepted&&L.Apply(Handoff,'K').IsEmpty()&&Handoff.Unit==0))return;
        auto Missed=Handoff;
        Missed.Watching=false;
        if(!Check(L.Apply(Missed,'E').IsEmpty()&&Missed.Unit==0&&Missed.Ships[0].Free==108000))return;
        if(!Check(L.Apply(Handoff,'E').IsEmpty()&&Handoff.Unit==1&&Handoff.Ships[0].Free==Handoff.Time))return;
        auto Single=Team;
        if(!Check(L.Apply(Single,'J').IsEmpty()&&Single.Wing==-1&&Single.Ships[1].Free==0))return;
        if(!Check(L.Apply(Team,'E').IsEmpty()&&Team.Results.size()==1&&Team.Results[0].Escorted&&
            Team.Ships[1].Miles>0&&Team.Ships[1].Free==108000))return;
        if(!Check(L.Apply(Single,'E').IsEmpty()&&Single.Ships[0].Burn==Team.Ships[0].Burn&&
            Single.Results[0].Age==Team.Results[0].Age&&Single.Ships[1].Burn<Team.Ships[1].Burn))return;
        UE_LOG(LogTemp,Display,TEXT("WATCH journey passed phase %d"),LivePhase);
        Finish();return;
    }
    if(!Step&&LivePhase==4){
        WatchAction('4');
        if(!Check(Confirm=='4'))return;
        WatchAction('Z');
        if(!Check(!Confirm&&!Command.Persistent))return;
        for(bool FleetRole:{false,true}){
            L.InspectLegacy(TestRoot/TEXT("Archive"),FleetRole);
            if(!Check(L.Legacy.Persistent&&L.Legacy.Generation==(FleetRole?4:10)))return;
            const FString Original=L.Legacy.Record();
            Wake::Desk Copy;
            if(!Check(L.CopyLegacy(TestRoot,Copy).IsEmpty()&&Copy.Record()==Original&&Copy.Folder!=L.Legacy.Folder))return;
            Copy.Act('S');
            if(!Check(Copy.Generation==L.Legacy.Generation+1&&L.CopyLegacy(TestRoot,Copy).IsEmpty()
                &&Copy.Generation==L.Legacy.Generation+1&&Wake::Read(L.Legacy.Slot(L.Legacy.Generation))==Original))return;
        }
        UE_LOG(LogTemp,Display,TEXT("WATCH journey passed phase %d"),LivePhase);
        Finish();return;
    }
    if(!Step){
        for(int Limit:{1800,3600})for(int Offset:{-1,0,1}){
            Station::Observation R{1,0,21600-Limit-Offset,21600,Station::Source::Visual,true,40};
            if(!Check(R.Eligible(0,21600,Limit)==(Offset<=0)))return;
            R.Delivered++;
            if(!Check(!R.Eligible(0,21600,Limit)))return;
        }
        Station::Hull H;H.Free=108000;
        for(int T:{107999,108000,108001})if(!Check(H.Available(T,0)==(T>=108000)))return;
    }
    const bool Pointer=LivePhase==19||LivePhase==20;
    const TCHAR* Keys=LivePhase==21?TEXT(" WFP1HYREEAYEEBE"):LivePhase==22?TEXT(" 1PGHYETGPMVTM"):LivePhase==19?TEXT(" 1HYREEAYEEBE"):LivePhase==20?TEXT(" 2AYEBEEHYEBE"):LivePhase>=12&&LivePhase<=17?TEXT(" 6E"):LivePhase==18?TEXT(" 6EEEEEEEE"):LivePhase==1?TEXT(" 1DAYET"):LivePhase==2?TEXT(" 1EBMVTMEFYNEEAHYEBE"):LivePhase==3?TEXT(" 2HYLEEAYLE"):
        LivePhase==5?TEXT(" 2AYEBMVTMEFYNEEAHYEBE"):
        LivePhase==6?TEXT(" 1NNNAYEHYULEEAYEBEBE"):
        LivePhase==8?TEXT(" WTNNSVP1HYREEAYEEBE"):LivePhase==10?TEXT(" WFP2AYEBEEHYEBE"):TEXT("");
    const int Count=FCString::Strlen(Keys);
    if(Step>=Count&&Pointer){
        if(!Check(L.Active&&L.Done()&&S.Results.size()==2&&S.Fleet==(LivePhase==20)&&
            S.Results[0].Unit==(LivePhase==19?0:1)&&S.Results[1].Unit==(LivePhase==19?1:0)))return;
        UE_LOG(LogTemp,Display,TEXT("WATCH journey passed phase %d"),LivePhase);
        Finish();return;
    }
    if(Step>=Count&&LivePhase==22){
        if(!Check(L.Active&&!LargePrint&&!ShowHelp&&!OnBridge&&S.Unit==0&&S.Speed==22))return;
        UE_LOG(LogTemp,Display,TEXT("WATCH journey passed phase %d"),LivePhase);
        Finish();return;
    }
    if(Step>=Count&&LivePhase>=12&&LivePhase<=18){
        auto& D=L.OceanRun;
        const int Event=LivePhase==18?8:LivePhase-11;
        if(!Check(D.Open&&D.Ship.Leg==Event/4&&D.Ship.Mark==FMath::Min(2,Event%4)&&
           (D.Ship.Until>0)==(Event%4==3)&&D.Prior==D.Ship.Receipt()))return;
        UE_LOG(LogTemp,Display,TEXT("WATCH journey passed phase %d lon=%.7f %s"),LivePhase,D.Position().X,*D.Prior);
        Finish();return;
    }
    if(Step>=Count){
        if(!Check(L.Active&&(((LivePhase==8||LivePhase==10||LivePhase==21)&&L.Done()&&L.Book.Id==TEXT("harbour-light")&&S.Results.size()==2)
           ||(LivePhase==5&&L.Done()&&S.Results[0].Escorted&&S.Results[1].Escorted&&S.Results[1].Unit==0)
           ||(LivePhase==6&&L.Done()&&!S.Results[0].Confirmed&&S.Results[0].Unresolved==240&&S.Results[1].Unit==1)
           ||(LivePhase==1&&S.Unit==1&&S.Time==1200)||
           (LivePhase==2&&L.Done()&&S.Transferred&&S.Results[0].Escorted&&S.Results[1].Escorted
                &&S.Results[0].Unit==1&&S.Results[1].Unit==0&&S.Ships[0].Supply+S.Ships[2].Supply==0)||(LivePhase==3&&L.Done()&&!S.Results[0].Confirmed&&!S.Results[1].Confirmed))))return;
        UE_LOG(LogTemp,Display,TEXT("WATCH journey passed phase %d"),LivePhase);
        Finish();return;
    }
    const int Before=S.Time;
    if(LivePhase==8&&Step==5)WatchMenu->SetField(TEXT("The night convoy"));
    if(Step&&Pointer){
        if(!Check(WatchMenu->PointerTest(Keys[Step])))return;
    }else if(Step){
        auto* PC=CastChecked<APlayerController>(GetController());
        const FKey K=Keys[Step]=='6'?EKeys::Six:Keys[Step]=='1'?EKeys::One:Keys[Step]=='2'?EKeys::Two:FKey(FName(*FString::Chr(Keys[Step])));
        if(!ReadyAt){
            PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Pressed,1));
            ReadyAt=1;return;
        }
        const double Started=FPlatformTime::Seconds();
        WatchInput();
        if(Measure)UE_LOG(LogTemp,Display,TEXT("WATCH input step=%d key=%c ms=%.5f"),Step,Keys[Step],1000*(FPlatformTime::Seconds()-Started));
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,IE_Released,0));
        ReadyAt=0;
    }
    if(LivePhase==6&&Step==17&&!Check(!S.Accepted&&L.Notice.Contains(TEXT("visual"))))return;
    if(LivePhase==6&&Step==7&&!Check(S.Request==3&&S.Unit<0))return;
    if(Keys[Step]=='M'&&!Check(S.Time==Before))return;
    if(LivePhase==2&&Step==4&&!Check(OnBridge&&S.Accepted))return;
    if(LivePhase==2&&Step==14&&!Check(S.Unit<0&&!Confirm&&L.Notice.Contains(TEXT("committed"))))return;
    if(LivePhase==8&&Step==8&&!Check(L.Active&&L.Book.Id==TEXT("harbour-light")&&L.ExerciseTitle==TEXT("The night convoy")))return;
    if(LivePhase==21&&Step==4&&!Check(L.Active&&L.ExerciseTitle==TEXT("The night convoy")&&!S.Fleet))return;
    if(LivePhase==10&&Step==4&&!Check(L.Active&&L.ExerciseTitle==TEXT("The night convoy")&&S.Fleet))return;
    if(Step==1&&LivePhase<11&&LivePhase!=8&&LivePhase!=10&&!Check(L.Active&&(LivePhase!=2||(S.Unit==1&&S.Time==1200))))return;
    if(LivePhase==1&&Step==2&&!Check(!Confirm&&L.Generation==1&&S.Unit<0&&L.Notice.Contains(TEXT("Career"))))return;
    if(LivePhase==1&&Step==4&&!Check(S.Answer==900&&S.Unit<0))return;
    UE_LOG(LogTemp,Display,TEXT("WATCH phase %d step %d t=%d gen=%d unit=%d reports=%d %s"),LivePhase,Step,S.Time,L.Generation,S.Unit,int(S.Reports.size()),*L.Notice);
    HoldFrames=Measure?24:FParse::Param(FCommandLine::Get(),TEXT("WatchRecord"))?17:0;
    if(!Measure)FScreenshotRequest::RequestScreenshot(TestRoot/FString::Printf(TEXT("Watch%d-%03d.png"),LivePhase,WatchFrame++),true,false);
    ++Step;
}
