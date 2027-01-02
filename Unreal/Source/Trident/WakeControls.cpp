#include "WorldStudy.h"
#include "WakeDesk.h"
#include "WakeSession.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"

TCHAR UWakeSession::Physical(TCHAR Action) const
{
    int At;
    return Defaults().FindChar(Action,At)&&Bindings.IsValidIndex(At)?Bindings[At]:Action;
}
TCHAR UWakeSession::Logical(TCHAR Key) const
{
    int At;
    return Bindings.FindChar(Key,At)?Defaults()[At]:Key;
}
void UWakeSession::RestoreKeys(const FString& Root)
{
    BindingPath=Root/TEXT("WatchKeys.txt");
    const auto Keys=Wake::Read(BindingPath);
    Bindings=Defaults();
    if(Keys.Len()!=Bindings.Len())return;
    for(TCHAR C:Bindings){int At;if(!Keys.FindChar(C,At))return;}
    Bindings=Keys;
}
void UWakeSession::ChooseKey(TCHAR Action)
{
    if(Action=='X'){SelectedKey=0;Remapping=false;Notice=TEXT("Settings closed.");return;}
    FString Next=Bindings;
    if(Action=='Z')Next=Defaults();
    else{
        int A=0,B=0;
        if(!Defaults().FindChar(Action,A))return;
        if(!SelectedKey){SelectedKey=Action;Notice=TEXT("Choose the other action to swap shortcuts.");return;}
        if(!Defaults().FindChar(SelectedKey,B))return;
        Swap(Next[A],Next[B]);
    }
    SelectedKey=0;
    const FString Temp=BindingPath+TEXT(".part");
    auto& Files=IFileManager::Get();
    if(!Files.MakeDirectory(*FPaths::GetPath(BindingPath),true)||
        !FFileHelper::SaveStringToFile(Next,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)||
        Wake::Read(Temp)!=Next||!Files.Move(*BindingPath,*Temp,true,false,false,true)){
        Notice=TEXT("Could not save keys. Check storage.");return;
    }
    Bindings=Next;
    Notice=TEXT("Desk shortcuts saved. Choose two actions to swap again.");
}

void AStudyPawn::OpenWatch()
{
    Sim->Running=false;
    Command={};
    Live=GetGameInstance()->GetSubsystem<UWakeSession>();
    Live->Active=false;
    Live->RestoreKeys(LivePhase?TestRoot:FPaths::ProjectSavedDir());
    Live->Notice=TEXT("Choose your posting. Watches resume paused.");
    WatchMenu=CreateWidget<UWakeDesk>(CastChecked<APlayerController>(GetController()),UWakeDesk::StaticClass());
    WatchMenu->Captain=this;
    WatchMenu->AddToViewport(20);
}
void AStudyPawn::WatchInput()
{
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC||WatchMenu->Typing())return;
    if(PC->WasInputKeyJustPressed(EKeys::F6)){if(Live->Active)WatchAction('G');return;}
    if(PC->WasInputKeyJustPressed(EKeys::F7)){Contrast=!Contrast;WatchMenu->Refresh();return;}
    if(PC->WasInputKeyJustPressed(EKeys::F8)){Theatre.Steady=!Theatre.Steady;return;}
    if(OnBridge){
        if(PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)){
            float X=0,Y=0;int W=0,H=0;PC->GetViewportSize(W,H);
            if(PC->GetMousePosition(X,Y)&&Y>=50&&Y<105&&X<W){
                WatchAction(X<W/3?'M':X<2*W/3?'V':'T');return;
            }
        }
        if(PC->WasInputKeyJustPressed(EKeys::Left))Theatre.Orbit-=15;
        if(PC->WasInputKeyJustPressed(EKeys::Right))Theatre.Orbit+=15;
        LocalView();
    }
    for(const auto& K:{EKeys::One,EKeys::Two,EKeys::Three,EKeys::Six,EKeys::W,EKeys::S,EKeys::I,EKeys::SpaceBar,EKeys::O,EKeys::K,EKeys::Q,EKeys::J,EKeys::R,EKeys::Four,EKeys::Five,EKeys::X,EKeys::H,EKeys::A,EKeys::D,EKeys::N,
        EKeys::T,EKeys::E,EKeys::B,EKeys::V,EKeys::M,EKeys::F,EKeys::L,EKeys::C,EKeys::U,EKeys::Y,EKeys::Z,EKeys::P,EKeys::G}){
        if(PC->WasInputKeyJustPressed(K)){
            const TCHAR Pressed=K==EKeys::SpaceBar?' ':K==EKeys::One?'1':K==EKeys::Two?'2':K==EKeys::Three?'3':K==EKeys::Four?'4':K==EKeys::Five?'5':K==EKeys::Six?'6':K.GetFName().ToString()[0];
            WatchAction((Live->Active&&!OnBridge)||Live->Remapping?Live->Logical(Pressed):Pressed);
            return;
        }
    }
}
void AStudyPawn::WatchAction(TCHAR Key)
{
    auto& L=*Live;
    auto& S=L.State;
    if(L.Remapping){L.ChooseKey(Key);WatchMenu->Refresh();return;}
    if(L.OceanRun.Open){
        if(Key=='X')L.OceanRun.Open=false;
        if(Key=='E'||Key=='T')L.OceanRun.Jump(Key=='T');
        WatchMenu->Refresh();return;
    }
    if(L.Studio.Editing){WatchMenu->Edit(Key);return;}
    if(!L.Active){
        const FString Root=LivePhase?(LivePhase>=5?TestRoot/FString::FromInt(LivePhase):TestRoot):
            FPaths::ProjectSavedDir()/TEXT("LiveWatches");
        if(Confirm){
            if(Key!='Z'&&Key!='Y')return;
            Confirm=0;
            if(Key=='Z')L.Notice=TEXT("Cancelled. Original archive preserved.");
            else{
                L.Notice=L.CopyLegacy(Root,Command);
                if(L.Notice.IsEmpty()){
                    WatchMenu->RemoveFromParent();WatchMenu=nullptr;
                    return;
                }
            }
        }else if(Key=='R'){
            L.Remapping=true;L.SelectedKey=0;
            L.Notice=TEXT("Select two actions to swap desk shortcuts. Bridge and editor keys stay fixed.");
        }else if(Key=='6'){
            if(!L.OceanRun.Load((LivePhase?TestRoot:FPaths::ProjectSavedDir())/TEXT("Crossing"),LiveSeed))
                L.Notice=L.OceanRun.Message;
        }else if(Key=='W'){
            L.Studio.Root=(LivePhase?TestRoot:FPaths::ProjectSavedDir())/TEXT("Workshop");
            L.Studio.Editing=true;
            L.Studio.Message=L.Studio.Restore();
        }else if(Key=='4'||Key=='5'){
            L.Notice=L.InspectLegacy(LivePhase?TestRoot/TEXT("Archive"):FPaths::ProjectSavedDir()/TEXT("Campaigns"),Key=='5');
            if(L.Legacy.Persistent)Confirm=Key;
        }else if(Key=='1'||Key=='2'){
            FString Why=L.Start(Root,Key=='2',LiveSeed);
            if(!Why.IsEmpty())L.Notice=Why;
            else{
                Theatre.Local=false;
                Theatre.Open=Theatre.Running=false;
            }
        }else if(Key=='X'||Key=='3'){
            WatchMenu->RemoveFromParent();WatchMenu=nullptr;
            if(Key=='3'){Command.Load();Command.High=Contrast;}
            return;
        }
        WatchMenu->Refresh();return;
    }
    if(OnBridge&&Key!='M'&&Key!='V'&&Key!='T')return;
    if(!Confirm&&Key==' '&&!L.Done()){
        L.Running=!L.Running;L.Debt=0;L.Notice=L.Running?TEXT("Advancing in one-minute steps. Space pauses."):TEXT("Paused.");
        WatchMenu->Refresh();return;
    }
    if(!Confirm&&Key=='Q'){
        L.Rate=L.Rate==1?60:L.Rate==60?7200:1;WatchMenu->Refresh();return;
    }
    L.Running=false;L.Debt=0;
    if(Confirm){
        if(Key!='Y'&&Key!='Z')return;
        Key=Key=='Y'?Confirm:0;
        Confirm=0;
    }else if(!L.Done()&&(Key=='H'||Key=='A'||Key=='D'||Key=='K'||Key=='J'||Key=='F'||(Key=='E'&&S.Unit<0&&!S.Answer&&S.Time>=L.Windows[L.Index()].Open))){
        auto Copy=S;
        L.Notice=L.Apply(Copy,Key);
        if(L.Notice.IsEmpty()){
            Confirm=Key;
            if(Key=='E')L.Notice=TEXT("Defer without escort? Passenger safety will remain unresolved.");
            else if(Key=='K')L.Notice=TEXT("Transfer watch if the receiver sees the sailing in two minutes? The current escort returns on acknowledgment.");
            else if(Key=='J')L.Notice=S.Wing>=0?TEXT("Detach the second escort and return it to East Haven?"):
                TEXT("Book both escorts for this watch? Neither will be free at the next opening.");
            else if(Key=='F')L.Notice=TEXT("Reserve both vessels for two hours at East Haven? Cancel before completion for no credit.");
            else{
                const auto& H=S.Ships[Key=='H'?0:1];
                const auto& W=L.Windows[L.Index()];
                const double Burn=double(H.Rate(S.Speed,5))*(W.Release-S.Time)/3600000.;
                const double Miles=L.Distance.Last()-H.Miles;
                const int Earliest=S.Time+int(Miles*3600/S.Speed);
                const int Latest=S.Time+int(Miles*3600/(S.Speed*.75));
                L.Notice=FString::Printf(TEXT("Preview   /   %s until %s. Direct run %.1f to %.1f h. Estimated %.1f t remaining at sustained power.%s"),
                    *L.Book.Ships[Key=='H'?0:1].Name,*L.Stamp(W.Release),(Earliest-S.Time)/3600.,(Latest-S.Time)/3600.,
                    H.Fuel()/1000-Burn,L.Windows.IsValidIndex(L.Index()+1)&&W.Release>L.Windows[L.Index()+1].Open?TEXT(" Unavailable at the next opening."):TEXT(""));
            }
        }
        WatchMenu->Refresh();return;
    }
    if(Key=='X'&&L.Disposable){
        L.Disposable=L.Active=false;L.Studio.Editing=true;
        L.Studio.Message=TEXT("Rehearsal discarded. Draft and published watches unchanged.");
        WatchMenu->Refresh();return;
    }
    if(Key=='X'){L.Active=false;L.Notice=TEXT("Watch saved. Choose either posting to resume.");}
    else if(Key=='P')LargePrint=!LargePrint;
    else if(Key=='G')ShowHelp=!ShowHelp;
    else if(Key=='M'&&S.Unit>=0){
        OnBridge=!OnBridge;
        if(OnBridge){
            Theatre.Local=true;Theatre.Orbit=165;Theatre.Range=190;Theatre.Pitch=7;
            WatchMenu->DisplayBridge(true);
        }
    }else if(Key){
        const bool Pending=S.HandoffDue!=0;
        const bool Servicing=S.Service!=0;
        const auto Why=L.Command(Key);
        L.Notice=Why.IsEmpty()?(L.Disposable?TEXT("Rehearsal paused. No writes."):TEXT("Saved. Time is paused.")):Why;
        if(Servicing&&!S.Service&&!S.Transferred&&Key!='C')L.Notice=TEXT("Transfer interrupted by conditions or stock. Neither ship received a credit.");
        if(Pending&&!S.HandoffDue)L.Notice=S.LastHandoff==S.Time?TEXT("Acknowledged. Previous escort returning."):
            TEXT("Receiving unit could not confirm. Original escort retains watch.");
    }else L.Notice=TEXT("Cancelled. Nothing changed.");
    if(OnBridge&&S.Unit>=0){Theatre.Hour=L.Hour(S.Time);LocalView();}
    else if(Theatre.Local){
        OnBridge=false;LeaveLocal();WatchMenu->DisplayBridge(false);
    }
    WatchMenu->Refresh();
}
