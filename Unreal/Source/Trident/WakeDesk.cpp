#include "WakeDesk.h"
#include "WorldStudy.h"
#include "WakeSession.h"
#include "RouteStrip.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Styling/CoreStyle.h"

TSharedRef<SWidget> UWakeDesk::RebuildWidget()
{
    auto Body=SNew(SScrollBox)
        +SScrollBox::Slot()[SAssignNew(Rows,SVerticalBox)];
    Refresh();
    return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(.004,.016,.031,.98)).Padding(FMargin(42,25))[Body];
}
void UWakeDesk::ReleaseSlateResources(bool Children)
{
    Super::ReleaseSlateResources(Children);
    Rows.Reset();
}
void UWakeDesk::Refresh()
{
    if(!Rows||!Captain.IsValid())return;
    auto& P=*Captain.Get();
    auto& L=*P.Live;
    const auto& S=L.State;
    Rows->ClearChildren();
    const FLinearColor Teal=P.Contrast?FLinearColor::White:FLinearColor(.21,.9,.78);
    const FLinearColor Paper(.89,.95,1),Amber(1,.72,.28);
    const int Scale=P.LargePrint?10:4;
    auto Label=[&](FString Copy,int Size,FLinearColor Ink){
        Rows->AddSlot().AutoHeight().Padding(6,5)
            [SNew(STextBlock).Text(FText::FromString(Copy)).AutoWrapText(true)
             .Font(FCoreStyle::GetDefaultFontStyle("Regular",Size+Scale)).ColorAndOpacity(Ink)];
    };
    TSharedPtr<SHorizontalBox> Bar;
    auto Line=[&](){Rows->AddSlot().AutoHeight().Padding(0,4)[SAssignNew(Bar,SHorizontalBox)];};
    auto Button=[&](TCHAR Key,FString Copy){
        Bar->AddSlot().FillWidth(1).Padding(5,2)
          [SNew(SButton).ContentPadding(FMargin(13,10)).ButtonColorAndOpacity(FLinearColor(.028,.165,.21))
            .OnClicked_Lambda([Owner=Captain,Key](){
                if(Owner.IsValid())Owner->WatchAction(Key);
                return FReply::Handled();
            })
            [SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%c    %s"),Key,*Copy)))
              .ColorAndOpacity(FLinearColor::White).AutoWrapText(true)
              .Font(FCoreStyle::GetDefaultFontStyle("Bold",14+Scale))]];
    };
    Label(TEXT("TRIDENT      /      ORRA     •     NORTHWEST PACIFIC                                    FICTIONAL EXERCISE"),14,Teal);
    if(!L.Active){
        Label(TEXT("The Long Wake"),39,Paper);
        Label(TEXT("Two evacuations. Two escorts. A ship sent today may still be on watch tomorrow."),18,Paper);
        Label(TEXT("Career    /    Command Far Lantern and request relief through headquarters."),15,Teal);
        Label(TEXT("Theatre    /    Assign Winter Sound directly. Both roles draw from finite stocks."),15,Teal);
        Label(L.Notice,15,Amber);
        if(P.Confirm){
            Line();Button('Y',TEXT("Continue in a separate legacy copy"));Button('Z',TEXT("Cancel"));return;
        }
        const FString Folder=P.LivePhase?P.TestRoot:FPaths::ProjectSavedDir()/TEXT("LiveWatches");
        for(bool Role:{false,true}){
            const auto Saved=L.Preview(Folder,Role);
            if(!Saved.IsEmpty())Label(Saved,14,Paper);
        }
        Line();Button('4',TEXT("Inspect Career archive"));Button('5',TEXT("Inspect Theatre archive"));
        Line();Button('1',TEXT("Career  /  start or continue"));Button('2',TEXT("Theatre  /  start or continue"));
        Line();Button('3',TEXT("Training and legacy saves"));Button('X',TEXT("Caribbean bridge"));
        Label(TEXT("Each role keeps a separate watch. Legacy J files remain in training with scripted outcomes."),14,Paper);
        return;
    }
    const int I=L.Index();
    Label(FString::Printf(TEXT("%s     /     %s      •      %s   %dx    /    SAVED %d"),
        S.Fleet?TEXT("THEATRE"):TEXT("CAREER"),*L.Stamp(S.Time),L.Running?TEXT("RUNNING"):TEXT("PAUSED"),L.Rate,L.Generation),17,Paper);
    const bool Gap=!L.Done()&&S.Time<L.Windows[I].Open;
    if(L.Done())Label(TEXT("Evacuation review"),26,Paper);
    else{
        const auto& W=L.Windows[I];
        Label(L.Book.Orders[I].Title+TEXT("     /     ")+(Gap?TEXT("Opens "):TEXT("Due "))+L.Stamp(Gap?W.Open:W.Deadline),23,Paper);
        if(Gap)Label(S.Service?TEXT("Offshore transfer in progress until ")+L.Stamp(S.Service):
            TEXT("Next watch pending. Check which ship is still at sea before advancing."),16,Teal);
        else{
            const int Last=S.Latest(W,S.Time);
            FString Report=Last<0?TEXT("No current visual. Call sign alone cannot identify the ferry."):
                FString::Printf(TEXT("Track 01    /    Visual collected %s    /    %d min old    /    Valid for %d min"),*L.Stamp(Last),(S.Time-Last)/60,W.Age/60);
            if(S.Unsure)Report+=TEXT("    /    Reporting uncertainty");
            Label(Report,15,Teal);
            if(Last<0&&S.Claims(W)>1)Label(TEXT("Two transmitters claim LANTERN SIX. A repeated relay adds no independent evidence."),14,Paper);
            if(P.ShowHelp){
                for(auto It=S.Reports.rbegin();It!=S.Reports.rend();++It){
                    if(It->Kind!=Station::Source::Visual||It->Seen<W.Open||It->Delivered>S.Time)continue;
                    Label(FString::Printf(TEXT("Last visual   /   %s   /   delivered %s   /   search radius %.1f km"),
                        *L.Book.Ships[It->Observer].Name,*L.Stamp(It->Delivered),(It->ErrorM+9*(S.Time-It->Seen))/1000),14,Paper);
                    break;
                }
                for(int J=1;J<L.Line.Num();++J)
                    Label(FString::Printf(TEXT("Leg %d    /    %.3f N   %.3f E    /    %.2f nm"),J,L.Line[J].Y,L.Line[J].X,L.Distance[J]-L.Distance[J-1]),14,Paper);
            }
            if(S.Unit>=0){
                const auto& H=S.Ships[S.Unit];
                const auto X=L.Fix(H.Miles);
                Pacific::Weather Air;
                if(L.Region.Coastal(X,L.Hour(S.Time),Air)){
                    Label(FString::Printf(TEXT("%.3f N   %.3f E    /    %.1f kn over ground    /    wind %.1f m/s    /    waves %.1f m    /    visibility %.1f km"),
                        X.Y,X.X,H.Knots,Air.Wind.Size(),Air.Hs,36./(1+.55*Air.Rain)),14,Paper);
                }
            }
            FString Advice=S.Answer?TEXT("Relief requested. Decision due ")+L.Stamp(S.Answer):
                S.Request==3?TEXT("Relief withheld. Assign Far Lantern or defer."):
                S.Unit<0?TEXT("Choose an escort. Waiting until the deadline without one defers the sailing."):
                !S.Watching?TEXT("Lookout stood down. Resume to reacquire."):
                S.Accepted?FString::Printf(TEXT("Watch accepted    /    %d min close escort logged"),S.OnStation/60):
                Last<0?TEXT("Escort underway. Advance to the next report, then take the watch."):
                TEXT("Sighting delivered. Take the watch while within visual range.");
            Label(Advice,15,Amber);
            if(S.HandoffDue)Label(TEXT("Awaiting acknowledgment at ")+L.Stamp(S.HandoffDue),14,Amber);
            if(S.Wing>=0)Label(S.Joined<0?TEXT("Second escort assigned. Rendezvous pending."):TEXT("Second escort joined at ")+L.Stamp(S.Joined),14,Paper);
        }
    }
    if(!P.Confirm&&!P.LargePrint)
        Rows->AddSlot().AutoHeight().Padding(6,4)
            [SNew(SRouteStrip).Legs(L.Distance).Lead(S.Ships[0].Miles).Relief(S.Ships[1].Miles)];
    for(int K=0;K<3;++K){
        const auto& H=S.Ships[K];
        const FString Status=H.Lost?TEXT("Lost"):H.Free>S.Time?TEXT("Committed until ")+L.Stamp(H.Free):
            H.Miles>.01?TEXT("Returning to East Haven"):TEXT("East Haven offshore");
        Label(FString::Printf(TEXT("%s    /    %.2f t    /    %.1f nm along route    /    %s"),
            *L.Book.Ships[K].Name,H.Fuel()/1000,H.Miles,*Status),14,K==S.Unit?Teal:Paper);
    }
    for(int J=0;J<I;++J){
        const auto& R=S.Results[J];
        const bool Arrived=L.Hour(S.Time)>=L.Target(J)->Dock+5./60;
        const int Pending=Arrived?R.Unresolved:L.Windows[J].Passengers;
        Label(FString::Printf(TEXT("%s     %s   /   %s    •    %d passengers unresolved"),
           *L.Book.Orders[J].Id,R.Confirmed?TEXT("Identified"):TEXT("Uncertain"),R.Unit<0?TEXT("Deferred"):R.Escorted?TEXT("Escorted"):TEXT("Incomplete escort"),Pending),14,Amber);
        if(L.Done()||P.ShowHelp){
            const FString Age=R.Age<0?TEXT("No eligible sighting"):FString::Printf(TEXT("Visual age at decision %d min"),R.Age/60);
            Label(FString::Printf(TEXT("%s   /   %s   /   %.2f t cumulative burn   /   %d t allowance"),
                *L.Stamp(L.Windows[J].Deadline),*Age,double(R.Burn)/3600000,L.Book.Orders[J].Fuel/1000),14,Paper);
        }
    }
    Label(L.Notice,14,Amber);
    if(P.Confirm){
        Line();Button('Y',TEXT("Confirm order"));Button('Z',TEXT("Return without changes"));return;
    }
    if(!L.Done()){
        if(!Gap&&S.Unit<0&&!S.Answer){
            Line();Button('H',TEXT("Far Lantern"));Button('A',S.Fleet?TEXT("Assign Winter Sound"):TEXT("Request Winter Sound"));
        }
        if((Gap&&!S.Transferred)||S.Answer){Line();if(!S.Service&&Gap&&!S.Transferred)Button('F',TEXT("Transfer 25 t  /  2 h"));else if(S.Service||S.Answer)Button('C',TEXT("Cancel"));}
        if(S.Unit>=0){
            Line();Button('B',TEXT("Take watch"));Button('L',S.Watching?TEXT("Stand down lookout"):TEXT("Resume lookout"));Button('U',S.Unsure?TEXT("Use visual reports"):TEXT("Report uncertainty"));
            Line();Button('R',S.Delegate?TEXT("Resume manual watch"):TEXT("Delegate watch"));
            if(S.Fleet)Button('J',S.Wing<0?TEXT("Add escort at East Haven"):TEXT("Detach escort"));
            if(S.Wing>=0){Button('O',S.Tight?TEXT("Open spacing"):TEXT("Close spacing"));Button('K',TEXT("Offer watch"));}
            Line();Button('M',TEXT("Bridge"));Button('V',FString::Printf(TEXT("Speed limit   %d kn"),S.Speed));
        }
        Line();Button(' ',L.Running?TEXT("Space   Pause"):TEXT("Space   Run"));Button('Q',TEXT("Rate"));Button('T',TEXT("5 minutes"));Button('N',TEXT("1 hour"));Button('E',TEXT("Next event"));
    }
    Line();Button('G',TEXT("Guide"));Button('P',TEXT("Text size"));Button('X',TEXT("Main menu"));
    if(P.ShowHelp)Label(TEXT("Watch for the visual report, then accept the watch. Stay close for 15 minutes. A visual can expire even after a successful escort. N and T advance by at most the stated time. E stops for a sighting or deadline. F7 contrast. F8 steady view."),14,Paper);
}
