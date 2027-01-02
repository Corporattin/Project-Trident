#include "WakeDesk.h"
#include "WorldStudy.h"
#include "Engine/GameViewportClient.h"
#include "WakeSession.h"
#include "RouteStrip.h"
#include "PassageChart.h"

namespace {
const TCHAR* HullFields[]={TEXT("Stable ship ID"),TEXT("Display name"),TEXT("Capability   /   escort, relief or service"),
    TEXT("Starting fuel (kg)"),TEXT("Capacity (kg)"),TEXT("Hotel load (kg/h)"),TEXT("Propulsion at 16 kn (kg/h)")};
const TCHAR* OrderFields[]={TEXT("Order ID"),TEXT("Briefing title"),TEXT("Passenger sailing number"),TEXT("Opens (s from start)"),
    TEXT("Deadline (s from start)"),TEXT("Release (s from start)"),TEXT("Report age limit (s)"),TEXT("Passenger count"),TEXT("Machinery delay (min)")};
}
#include "Framework/Application/SlateApplication.h"
#include "Layout/WidgetPath.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Styling/CoreStyle.h"

void UWakeDesk::NativeConstruct()
{
    Super::NativeConstruct();
    if(!FParse::Param(FCommandLine::Get(),TEXT("WatchDrawBehind"))){
        DeskViewport=GetWorld()->GetGameViewport();
        if(DeskViewport.IsValid()){
            OriginalSuppression=DeskViewport->bDisableWorldRendering;
            DeskViewport->bDisableWorldRendering=true;
        }
    }
}
void UWakeDesk::NativeDestruct()
{
    if(DeskViewport.IsValid())DeskViewport->bDisableWorldRendering=OriginalSuppression;
    DeskViewport.Reset();
    Super::NativeDestruct();
}
void UWakeDesk::DisplayBridge(bool Enabled)
{
    if(DeskViewport.IsValid())DeskViewport->bDisableWorldRendering=!Enabled||OriginalSuppression;
    SetVisibility(Enabled?ESlateVisibility::Collapsed:ESlateVisibility::Visible);
}

TSharedRef<SWidget> UWakeDesk::RebuildWidget()
{
    auto Body=SNew(SScrollBox)
        +SScrollBox::Slot()[SAssignNew(Rows,SVerticalBox)];
    Refresh();
    return SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(.004,.016,.031,1)).Padding(FMargin(42,25))[Body];
}
void UWakeDesk::ReleaseSlateResources(bool Children)
{
    Super::ReleaseSlateResources(Children);
    Entry.Reset();Rows.Reset();
}
void UWakeDesk::Refresh()
{
    if(!Rows||!Captain.IsValid())return;
    auto& P=*Captain.Get();
    auto& L=*P.Live;
    const auto& S=L.State;
    Entry.Reset();Commands.Reset();Rows->ClearChildren();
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
        TSharedPtr<SButton> Control;
        Bar->AddSlot().FillWidth(1).Padding(5,2)
          [SAssignNew(Control,SButton).ContentPadding(FMargin(13,10)).ButtonColorAndOpacity(FLinearColor(.028,.165,.21))
            .OnClicked_Lambda([Owner=Captain,Key](){
                if(Owner.IsValid())Owner->WatchAction(Key);
                return FReply::Handled();
            })
            [SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%c    %s"),(L.Active||L.Remapping)?L.Physical(Key):Key,*Copy)))
              .ColorAndOpacity(FLinearColor::White).AutoWrapText(true)
              .Font(FCoreStyle::GetDefaultFontStyle("Bold",14+Scale))]];
        Commands.Add(Key,Control);
    };
    if(L.Remapping){
        Label(TEXT("Desk shortcuts"),24,Paper);
        Label(L.Notice,14,Amber);
        const TCHAR* Actions[]={TEXT("Lead"),TEXT("Relief"),TEXT("Direct"),TEXT("Hour"),TEXT("5 minutes"),
            TEXT("Next event"),TEXT("Take watch"),TEXT("Speed"),TEXT("Transfer"),TEXT("Lookout"),
            TEXT("Cancel"),TEXT("Handoff"),TEXT("Group"),TEXT("Delegate"),TEXT("Spacing"),TEXT("Uncertainty"),
            TEXT("Rate"),TEXT("Text size"),TEXT("Guide")};
        const auto Keys=L.Defaults();
        for(int K=0;K<Keys.Len();++K){
            if(K%4==0)Line();
            Button(Keys[K],FString(Keys[K]==L.SelectedKey?TEXT("Selected   "):TEXT(""))+Actions[K]);
        }
        Line();Button('Z',TEXT("Reset defaults"));Button('X',TEXT("Back"));return;
    }
    if(L.OceanRun.Open){
        const auto& D=L.OceanRun;
        const auto& V=D.Ship;
        const auto Point=D.Position();
        const auto UTC=FDateTime(2017,10,6)+FTimespan::FromSeconds(V.Time);
        const auto Local=UTC+FTimespan::FromHours(FMath::RoundToInt(Point.X/15));
        Label(TEXT("PACIFIC    /    STRATEGIC ONLY     +     SYNTHETIC WEATHER 01"),14,Teal);
        Label(FString::Printf(TEXT("Northlight     /     %s     /     leg %02d"),V.Leg%2?TEXT("Westbound"):TEXT("Eastbound"),V.Leg+1),24,Paper);
        Label(UTC.ToString(TEXT("%Y-%m-%d %H:%M:%S UTC"))+Local.ToString(TEXT("     /     %Y-%m-%d %H:%M ship time")),15,Teal);
        Label(FString::Printf(TEXT("%.5f N    %.5f %s     /     track %.2f deg    /    %.1f of 1927.3 km"),
            Point.Y,FMath::Abs(Point.X),Point.X<0?TEXT("W"):TEXT("E"),Point.Z,V.Mm/1e6),16,Paper);
        TArray<FVector2D> Trace;
        for(int K=0;K<D.Route.Num();K+=20)Trace.Emplace(D.Route[K].X,D.Route[K].Y);
        const FVector2D Here(Point.X<0?Point.X+360:Point.X,Point.Y);
        Rows->AddSlot().AutoHeight().Padding(6,3)
          [SNew(SPassageChart).Track(Trace).Vessel(Here).West(bool(V.Leg%2))];
        const double SolarHour=FMath::Fmod((V.Time%86400)/3600.+Here.X/15.,24.);
        const double Lat=FMath::DegreesToRadians(Point.Y);
        const double Decl=.4091*sin(2*UE_PI*(279+V.Time/86400.-81)/365.);
        const double SunAngle=FMath::RadiansToDegrees(asin(sin(Lat)*sin(Decl)+cos(Lat)*cos(Decl)*cos((SolarHour-12)*UE_PI/12)));
        const double Speed=V.Until?0:8.5-.12*V.Wave+(V.Leg%2?-V.Current:V.Current);
        const FString Eta=V.Until?TEXT("Alongside"):(UTC+FTimespan::FromSeconds((V.Length-V.Mm)/1000./Speed)).ToString(TEXT("ETA at current speed   %Y-%m-%d %H:%M UTC"));
        Label(FString::Printf(TEXT("%.1f kn    /    %s    /    Sun %+.1f deg    /    %s"),
            Speed*3600/1852,*Eta,SunAngle,SunAngle>0?TEXT("Daylight"):SunAngle>-6?TEXT("Twilight"):TEXT("Night")),14,Teal);
        Label(FString::Printf(TEXT("Wind %.1f m/s    Waves %.2f m    Visibility %.1f km    Current %+.2f m/s east"),
            V.Wind,V.Wave,V.Visibility,V.Current),14,Paper);
        Label(FString::Printf(TEXT("Fuel %.2f t    /    Received %.2f t    /    %d services complete"),V.Fuel/1e6,V.Loaded/1e6,V.Leg),15,Paper);
        if(V.Until)Label(FString::Printf(TEXT("Offshore service %02d    /    release in %d min"),V.Leg+1,(V.Until-V.Time+59)/60),15,Amber);
        Label(D.Message,14,Amber);
        Line();Button('E',TEXT("Next event"));Button('T',TEXT("One hour"));Button('X',TEXT("Menu"));
        Label(TEXT("Latitude exaggerated. Approximate solar elevation. NOAA ETOPO 2022 relief. No local navigation."),13,Teal);
        return;
    }
    Label(TEXT("TRIDENT      /      ORRA     •     NORTHWEST PACIFIC                                    FICTIONAL EXERCISE"),14,Teal);
    if(L.Studio.Editing){
        auto& Draft=L.Studio;
        Label(TEXT("Create an offshore exercise"),25,Paper);
        Label(TEXT("Orra   /   6 to 10 October 2017     /     East Haven to Lydon Roads"),14,Teal);
        FString Current=Draft.Value(Draft.Field);
        FString Prompt=Draft.Describe(Draft.Field);
        if(Draft.Field>=8){
            TArray<FString> Items;Current.ParseIntoArray(Items,TEXT("|"),false);
            const bool Hull=Draft.Field<=10;
            Draft.Column=FMath::Clamp(Draft.Column,0,Hull?6:8);
            Prompt=FString::Printf(TEXT("%s %d    /    %s"),Hull?TEXT("Hull"):TEXT("Order"),
                Draft.Field-(Hull?7:10),Hull?HullFields[Draft.Column]:OrderFields[Draft.Column]);
            Current=Items.IsValidIndex(Draft.Column)?Items[Draft.Column]:FString();
        }
        Label(Prompt,15,Paper);
        Rows->AddSlot().AutoHeight().Padding(6,7)
            [SAssignNew(Entry,SEditableTextBox).Text(FText::FromString(Current))
             .Font(FCoreStyle::GetDefaultFontStyle("Regular",16+Scale))
             .OnTextCommitted_Lambda([Owner=Captain](const FText&,ETextCommit::Type Reason){
                 if(Reason==ETextCommit::OnEnter&&Owner.IsValid())Owner->WatchAction('S');
             })];
        Label(Draft.Message,14,Amber);
        Line();Button('B',TEXT("Previous"));Button('N',TEXT("Next"));Button('S',TEXT("Apply edit"));Button('A',TEXT("Add order"));
        Line();Button('U',TEXT("Undo"));Button('R',TEXT("Redo"));Button('T',TEXT("Example"));Button('Z',TEXT("Blank"));
        Line();Button('I',TEXT("Atlas center"));Button('F',TEXT("Import exercise"));Button('V',TEXT("Validate"));Button('P',TEXT("Publish"));
        Line();Button('1',TEXT("Play Career"));Button('2',TEXT("Play Theatre"));Button('L',TEXT("Prior revision"));Button('X',TEXT("Back"));
        Label(TEXT("Rehearse draft    /    X discards the run"),14,Teal);
        Line();Button('H',TEXT("Career"));Button('D',TEXT("Theatre"));Button('C',TEXT("Prior loss"));Button('O',TEXT("Low fuel"));Button('J',TEXT("No lookout"));
        Label(TEXT("Enter applies a field. Each applied change saves the draft. Increase the revision before publishing edits. Play opens the active publication."),14,Paper);
        Label(Draft.Value(3)+TEXT("    /    ")+Draft.Value(4)+TEXT("    /    revision ")+Draft.Value(2),14,Teal);
        for(int K=8;K<Draft.Count();++K){
            TArray<FString> Fields;Draft.Value(K).ParseIntoArray(Fields,TEXT("|"),false);
            if(Fields.Num()!=(K<=10?7:9))continue;
            const FString Info=K<=10?Fields[1]+TEXT("    /    ")+Fields[2]+TEXT("    /    ")+Fields[3]+TEXT(" kg"):
                Fields[1]+TEXT("    /    sailing ")+Fields[2]+TEXT("    /    ")+Fields[7]+TEXT(" passengers");
            Label(Info,13,K==Draft.Field?Amber:Paper);
        }
        return;
    }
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
        Line();Button('R',TEXT("Desk shortcuts"));Button('6',TEXT("Northlight   /   30 days of synthetic Pacific weather"));
        Line();Button('W',TEXT("Create exercise"));Button('3',TEXT("Training and legacy saves"));Button('X',TEXT("Caribbean bridge"));
        Label(TEXT("Each role keeps a separate watch. Legacy J files remain in training with scripted outcomes."),14,Paper);
        return;
    }
    if(L.Disposable)Label(TEXT("REHEARSAL    /    X discards this run"),14,Amber);
    if(!L.ExerciseTitle.IsEmpty())Label(L.ExerciseTitle,18,Teal);
    const int I=L.Index();
    if(!L.Disposable)Label(FString::Printf(TEXT("%s     /     %s      •      %s   %dx    /    SAVED %d"),
        S.Fleet?TEXT("THEATRE"):TEXT("CAREER"),*L.Stamp(S.Time),L.Running?TEXT("RUNNING"):TEXT("PAUSED"),L.Rate,L.Generation),17,Paper);
    if(L.Disposable)Label((S.Fleet?FString(TEXT("THEATRE    /    ")):FString(TEXT("CAREER    /    ")))+L.Stamp(S.Time),17,Paper);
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
                if(P.ShowHelp){
                    const auto& Ship=L.Book.Ships[S.Unit];
                    Label(FString::Printf(TEXT("%s   /   Last track %.0f deg   /   %.1f kn through water   /   current along track %+.1f kn"),
                        *Ship.Name,H.Course,H.ThroughWater,H.AlongSet),14,Paper);
                    Label(FString::Printf(TEXT("Limit %d kn    /    reserve %.1f t    /    margin now %+.2f t"),
                        S.Speed,W.Reserve/1000.,(H.Fuel()-W.Reserve)/1000.),14,Paper);
                }
                Pacific::Weather Air;
                if(L.Region.Coastal(X,L.Hour(S.Time),Air)){
                    Label(FString::Printf(TEXT("%.3f N   %.3f E    /    %.1f kn over ground    /    wind %.1f m/s    /    waves %.1f m    /    visibility %.1f km"),
                        X.Y,X.X,H.Knots,Air.Wind.Size(),Air.Hs,36./(1+.55*Air.Rain)),14,Paper);
                }
            }
            FString Advice=S.Answer?TEXT("Relief requested. Decision due ")+L.Stamp(S.Answer):
                S.Request==3?TEXT("Relief withheld. Assign your posted ship or defer."):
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
            [SNew(SRouteStrip).Legs(L.Distance).Lead(S.Ships[0].Miles).Relief(S.Ships[1].Miles).LeadName(L.Book.Ships[0].Name).ReliefName(L.Book.Ships[1].Name)];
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
            Line();Button('H',L.Book.Ships[0].Name);Button('A',FString(S.Fleet?TEXT("Assign "):TEXT("Request "))+L.Book.Ships[1].Name);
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
    if(P.ShowHelp)Label(TEXT("Watch for the visual report, then accept the watch. Stay close for 15 minutes. A visual can expire even after a successful escort. Hour and five-minute steps stop at decisions. Next event stops for a sighting or deadline. F7 contrast. F8 steady view."),14,Paper);
}
bool UWakeDesk::PointerTest(TCHAR Action)
{
    const auto Target=Commands.FindRef(Action).Pin();
    if(!Target)return false;
    auto& App=FSlateApplication::Get();
    const auto& G=Target->GetCachedGeometry();
    const FVector2D At=G.LocalToAbsolute(G.GetLocalSize()*.5);
    auto Path=App.LocateWindowUnderMouse(At,App.GetInteractiveTopLevelWindows());
    if(!Path.ContainsWidget(Target.Get()))return false;
    const TSet<FKey> Up,Down={EKeys::LeftMouseButton};
    const FModifierKeysState Mods;
    App.RoutePointerMoveEvent(Path,FPointerEvent(0,At,At,Up,EKeys::Invalid,0,Mods),true);
    if(!App.RoutePointerDownEvent(Path,FPointerEvent(0,At,At,Down,EKeys::LeftMouseButton,0,Mods)).IsEventHandled())return false;
    return App.RoutePointerUpEvent(Path,FPointerEvent(0,At,At,Up,EKeys::LeftMouseButton,0,Mods)).IsEventHandled();
}

void UWakeDesk::SetField(const FString& NewValue)
{
    if(Entry)Entry->SetText(FText::FromString(NewValue));
}
bool UWakeDesk::Typing() const
{
    return Entry.IsValid()&&(Entry->HasKeyboardFocus()||Entry->HasFocusedDescendants());
}
void UWakeDesk::Edit(TCHAR Key)
{
    if(!Captain.IsValid())return;
    auto& Session=*Captain->Live;
    auto& Draft=Session.Studio;
    FString Why,Success=TEXT("Draft saved.");
    if(Key=='X'){Draft.Editing=false;Session.Notice=TEXT("Draft retained. Return to Create to reopen.");}
    else if(Key=='B'||Key=='N'){
        const int Step=Key=='N'?1:-1;
        const int Limit=Draft.Field<8?0:Draft.Field<=10?6:8;
        Draft.Column+=Step;
        if(Draft.Column<0||Draft.Column>Limit){
            Draft.Field+=Step;
            if(Draft.Field==7)Draft.Field+=Step;
            if(Draft.Field>=Draft.Count())Draft.Field=1;
            if(Draft.Field<1)Draft.Field=Draft.Count()-1;
            Draft.Column=Step>0||Draft.Field<8?0:Draft.Field<=10?6:8;
        }
        Success=TEXT("Edit the selected field. Press Enter or Apply edit.");
    }else if(Key=='S'&&Entry){
        FString Value=Entry->GetText().ToString().TrimStartAndEnd();
        if(Value.Contains(TEXT("|")))Why=TEXT("This field cannot contain a vertical bar.");
        else{
            if(Draft.Field>=8){
                TArray<FString> Items;Draft.Value(Draft.Field).ParseIntoArray(Items,TEXT("|"),false);
                Items.SetNum(Draft.Field<=10?7:9);
                Items[Draft.Column]=Value;Value=FString::Join(Items,TEXT("|"));
            }
            Why=Draft.Change(Draft.Field,Value);
        }
    }
    else if(Key=='A'){Why=Draft.Change(Draft.Count(),TEXT("next|New watch|42016|129600|144000|154800|1800|200|0"));Draft.Field=Draft.Count()-1;Draft.Column=0;}
    else if(Key=='U'||Key=='R')Why=Draft.Travel(Key=='R');
    else if(Key=='I')Why=Draft.ImportArea();
    else if(Key=='F'){
        FString Body;
        Why=Draft.ReadPublished({},Body);
        if(Why.IsEmpty())Why=Draft.Store(Body);
    }else if(Key=='V'||Key=='P'){
        Why=Session.InspectDraft();
        Success=TEXT("Routes and schedule checked. Review roles and publish this revision.");
        if(Why.IsEmpty()&&Key=='P'){
            Why=Draft.Publish();
            Success=TEXT("Active revision in Saved/Workshop/")+Draft.Revision+TEXT(".trident");
        }
    }else if(Key=='H'||Key=='D'||Key=='C'||Key=='O'||Key=='J'){
        Why=Session.Rehearse(Key);
    }else if(Key=='1'||Key=='2'||Key=='L'){
        Why=Session.RunPublished(Key=='2',Key=='L'?TEXT("Rollback.txt"):TEXT("Active.txt"));
    }else return;
    Draft.Message=Why.IsEmpty()?Success:Why;
    Refresh();
}
