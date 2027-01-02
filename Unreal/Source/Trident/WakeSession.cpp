#include "WakeSession.h"
#include "Offshore.h"
#include "Watch.h"
#include "Algo/BinarySearch.h"

double UWakeSession::Hour(int T) const
{
    return (Book.Start.ToUnixTimestamp()-Offshore::Orra().Epoch+T)/3600.;
}
FString UWakeSession::Stamp(int T) const
{
    return (Book.Start+FTimespan::FromSeconds(T)).ToString(TEXT("%Y-%m-%d  %H:%MZ"));
}
const Pacific::Track* UWakeSession::Target(int I) const
{
    if(!Windows.IsValidIndex(I))return nullptr;
    return Region.Voyages.FindByPredicate([&](const auto& V){return V.Id==Windows[I].Trip;});
}
FVector2D UWakeSession::Fix(double Miles) const
{
    const int K=FMath::Clamp(Algo::UpperBound(Distance,Miles),1,Distance.Num()-1);
    return FMath::Lerp(Line[K-1],Line[K],FMath::Clamp((Miles-Distance[K-1])/(Distance[K]-Distance[K-1]),0.,1.));
}
bool UWakeSession::Sight(const Station::State& S,int I,double& Range) const
{
    const auto* V=Target(I);
    const double T=Hour(S.Time);
    if(!V||S.Unit<0||!V->Active(T)||!S.Watching)return false;
    FVector2D Dir;
    const auto P=Fix(S.Ships[S.Unit].Miles),Q=V->Position(T,Dir);
    Range=FVector2D((P.X-Q.X)*94500,(P.Y-Q.Y)*110900).Size();
    if(Range>3570*(sqrt(18.)+sqrt(12.)))return false;
    FSightPath Path;
    Trident::Sample Previous;
    const int Steps=FMath::Max(1,FMath::CeilToInt(Range/300));
    for(int K=0;K<=Steps;++K){
        const auto X=FMath::Lerp(P,Q,double(K)/Steps);
        Pacific::Weather W;
        if(!Region.At(X,T,W))return false;
        Trident::Sample A;
        A.Water=Region.Height(X)<0;A.Source=Trident::Quality::Authored;
        A.Visibility=36000./(1+.55*W.Rain);
        if(K)Path.Segment(Previous,A,Range/Steps);
        Previous=A;
    }
    const double Light=FMath::Clamp(.12+.88*cos((T+P.X/15.-12)*PI/12),0.,1.);
    return !Path.Land&&!Path.Missing&&Range<8500*(.34+.66*Light)*exp(-Path.Depth);
}

FString UWakeSession::Plan(const Station::State& S,int Hull) const
{
    const auto& H=S.Ships[Hull];
    const auto& W=Windows[int(S.Results.size())];
    if(H.Lost)return TEXT("Unavailable after prior loss. Defer or seek another escort.");
    if(H.Free>S.Time)return Book.Ships[Hull].Name+TEXT(" committed until ")+Stamp(H.Free);
    if(S.Service)return TEXT("Complete the offshore transfer first.");
    if(S.Time<W.Open)return TEXT("Next order opens ")+Stamp(W.Open);
    if(S.Time+900>W.Deadline)return TEXT("Insufficient station time. Defer this movement.");
    if(H.Fuel()-double(H.Rate(S.Speed,5))*(W.Release-S.Time)/3600.<W.Reserve)
        return TEXT("Reserve at risk. Reduce speed or defer.");
    return {};
}
FString UWakeSession::Apply(Station::State& S,TCHAR Key) const
{
    using namespace Station;
    const int I=int(S.Results.size());
    if(!Windows.IsValidIndex(I))return TEXT("Opening orders complete.");
    const auto& W=Windows[I];
    if(Key=='D'&&!S.Fleet)return TEXT("Career may request assistance with A. Only Theatre assigns relief.");
    if(Key=='H'||Key=='D'||Key=='A'){
        const int K=Key=='H'?0:1;
        if(S.Unit>=0||S.Answer)return TEXT("Watch already allocated. Cancel a pending request first.");
        if(!K&&S.Time<W.Open)return TEXT("Wait until the opening.");
        const FString Why=Plan(S,K);
        if(!Why.IsEmpty())return Why;
        if(Key=='A'&&!S.Fleet){
            S.Answer=S.Time+900;S.Request=1;
        }else{
            S.Unit=K;S.Ships[K].Free=W.Release;S.Request=2;
        }
        return {};
    }
    if(Key=='O'){
        if(S.Wing<0||!S.Fleet||S.HandoffDue)return TEXT("Set spacing for an assigned pair before handoff.");
        S.Tight=!S.Tight;
        return {};
    }
    if(Key=='K'){
        if(!S.Fleet||S.Unit<0||S.Wing<0)return TEXT("Theatre needs a second escort in the group.");
        if(S.HandoffDue)return TEXT("A handoff is already awaiting acknowledgment.");
        if(S.Joined<0||!S.Accepted)return TEXT("The original ship keeps watch until both are on station.");
        if(S.Time+120>W.Deadline)return TEXT("Too late for the acknowledgment. Keep the current watch.");
        S.HandoffDue=S.Time+120;
        return {};
    }
    if(Key=='J'){
        if(S.HandoffDue)return TEXT("Await the handoff response first.");
        if(!S.Fleet||S.Unit<0)return TEXT("Only Theatre can modify the assigned group.");
        if(S.Wing>=0){
            S.Ships[S.Wing].Free=S.Time;
            S.Wing=S.Joined=-1;
            return {};
        }
        const int Other=1-S.Unit;
        const auto Why=Plan(S,Other);
        if(!Why.IsEmpty())return Why;
        if(S.Ships[Other].Miles>.01||S.Ships[S.Unit].Miles>.01)
            return TEXT("Group rendezvous requires both escorts at East Haven before departure.");
        S.Wing=Other;S.Ships[Other].Free=W.Release;
        return {};
    }
    if(Key=='R'){
        if(S.Unit<0)return TEXT("Assign the patrol first.");
        S.Delegate=!S.Delegate;
        return {};
    }
    if(Key=='C'&&S.Answer){S.Answer=0;S.Request=4;return {};}
    if(Key=='U'){S.Unsure=!S.Unsure;return {};}
    if(Key=='L'){S.Watching=!S.Watching;return {};}
    if(Key=='V'){
        const int Speed=S.Speed==16?22:S.Speed==22?10:16;
        if(S.Unit>=0){
            const auto& H=S.Ships[S.Unit];
            if(H.Fuel()-double(H.Rate(Speed,5))*(W.Deadline-S.Time)/3600.<W.Reserve)
                return TEXT("Speed increase would breach reserve.");
        }
        S.Speed=Speed;return {};
    }
    if(Key=='B'){
        if(S.Accepted)return TEXT("Watch already acknowledged.");
        double Range=0;
        if(!Sight(S,I,Range)||S.Latest(W,S.Time)<0)return TEXT("Await a delivered visual report while on station.");
        S.Accepted=true;return {};
    }
    if(Key=='F'){
        if(S.Service||S.Transferred||S.Ships[0].Fuel()+25000>S.Ships[0].Capacity||S.Time+7200>W.Open||S.Ships[0].Miles>.01||
            !S.Ships[0].Available(S.Time,W.Reserve)||!S.Ships[2].Available(S.Time,125000))
            return TEXT("Need two free hours, both ships at East Haven and 125 t aboard the supplier.");
        S.Service=S.Time+7200;return {};
    }
    if(Key=='C'&&S.Service){S.Service=0;return {};}
    if(Key!='E'&&Key!='N'&&Key!='T'&&Key!='I')return TEXT("No pending operation.");
    int End=S.Time<W.Open?W.Open:W.Deadline;
    if(S.Answer)End=FMath::Min(End,S.Answer);
    if(S.Service)End=FMath::Min(End,S.Service);
    if(S.HandoffDue)End=FMath::Min(End,S.HandoffDue);
    if(Key!='E')End=FMath::Min(End,S.Time+(Key=='N'?3600:Key=='T'?300:60));
    const auto* V=Target(I);
    if(!V)return TEXT("Missing sailing. Restore the matching schedule.");
    const int Previous=S.Latest(W,S.Time);
    while(S.Time<End){
        const int Dt=FMath::Min(60,End-S.Time);
        const double T=Hour(S.Time);
        if(T+Dt/3600.>119)return TEXT("Weather limit. Restore coverage.");
        double Goal=0;
        if(V->Active(T)){
            FVector2D Dir;
            const auto P=V->Position(T,Dir);
            double Best=1.e9;
            for(int J=1;J<Line.Num();++J){
                const auto Axis=Line[J]-Line[J-1];
                const double F=FMath::Clamp(((P-Line[J-1])|Axis)/Axis.SizeSquared(),0.,1.);
                const double Gap=(Line[J-1]+Axis*F-P).SizeSquared();
                if(Gap<Best){Best=Gap;Goal=FMath::Lerp(Distance[J-1],Distance[J],F);}
            }
        }else if(T>=V->Free)Goal=Distance.Last();
        for(int K=0;K<3;++K){
            auto& H=S.Ships[K];
            if(H.Lost||H.Fuel()<=W.Reserve)continue;
            Pacific::Weather Air;
            if(!Region.Coastal(Fix(H.Miles),T,Air))return TEXT("No weather here. Position preserved.");
            if(S.Service&&K!=1&&(Air.Hs>4||Air.Wind.Size()>22))S.Service=0;
            const double Destination=K==S.Unit?FMath::Max(0.,Goal-.85):
                K==S.Wing?FMath::Max(0.,Goal-(S.Tight?1.25:1.55)):H.Free>S.Time?H.Miles:0.;
            const double Delta=Destination-H.Miles;
            const auto D=Fix(Destination)-Fix(H.Miles);
            const auto Axis=FVector2D(D.X*51.,D.Y*59.88).GetSafeNormal();
            const double Loss=FMath::Clamp(.025*Air.Hs+.004*FMath::Max(0.,-(Axis|Air.Wind)),0.,.4);
            const double Set=(Air.Current|Axis)*1.94384;
            const double Limit=((S.Unit==K||S.Wing==K)?S.Speed:14)*(1-Loss)+Set;
            H.Knots=FMath::Min(fabs(Delta)*3600/Dt,FMath::Max(0.,Limit));
            H.Miles+=FMath::Sign(Delta)*H.Knots*Dt/3600.;
            const double Power=H.Knots>0?FMath::Max(0.,(H.Knots-Set)/(1-Loss)):0.;
            H.ThroughWater=FMath::Max(0.,H.Knots-Set);
            H.AlongSet=Set;
            if(H.Knots>0)H.Course=FMath::Fmod(360.+FMath::RadiansToDegrees(atan2(Axis.X,Axis.Y)),360.);
            H.Burn+=int64(H.Rate(Power,Air.Hs))*Dt;
            if(H.Fuel()<W.Reserve)return TEXT("Reserve threatened. Reduce speed or defer.");
        }
        S.Time+=Dt;
        if(S.Time==S.Service&&(S.Ships[2].Fuel()<125000||S.Ships[0].Fuel()+25000>S.Ships[0].Capacity))S.Service=0;
        if(S.Time==S.Service){
            S.Ships[2].Supply-=25000LL*3600;S.Ships[0].Supply+=25000LL*3600;
            S.Service=0;S.Transferred=true;
        }
        if(S.Time==S.Answer){
            S.Answer=0;
            if(Plan(S,1).IsEmpty()&&S.Time-W.Open<=7200){S.Unit=1;S.Ships[1].Free=W.Release;S.Request=2;}
            else S.Request=3;
            break;
        }
        double Range=0;
        if(S.HandoffDue==S.Time){
            S.HandoffDue=0;
            auto Receiver=S;
            Receiver.Unit=S.Wing;
            if(S.Joined>=0&&S.Accepted&&S.Wing>=0&&S.Ships[S.Wing].Free>=W.Release&&
               !S.Ships[S.Wing].Lost&&Sight(Receiver,I,Range)&&Range<4500){
                S.Ships[S.Unit].Free=S.Time;
                S.Unit=S.Wing;S.Wing=S.Joined=-1;S.LastHandoff=S.Time;
            }
        }
        if(Sight(S,I,Range)){
            if(S.Time%300==0)S.Reports.push_back({S.Time,S.Unit,S.Time,S.Time+60,Source::Visual,true,Range*.08});
            if(S.Delegate&&!S.Accepted&&S.Latest(W,S.Time)>=0)S.Accepted=true;
            if(S.Wing>=0&&S.Joined<0&&S.Ships[S.Wing].Miles>0&&
               FMath::Abs(S.Ships[S.Wing].Miles-S.Ships[S.Unit].Miles)<1.5)S.Joined=S.Time;
            if(S.Accepted&&Range<4500)S.OnStation+=Dt;
            if(!S.Accepted&&Previous<0&&S.Latest(W,S.Time)>=0&&Key=='E')break;
        }
    }
    if(S.Time==W.Deadline){S.Close(W);if(Windows.IsValidIndex(I+1))Radio(S,I+1);}
    return {};
}

void UWakeSession::Radio(Station::State& S,int I) const
{
    // Fictional radio traffic. A relay references the same transmission.
    const auto& W=Windows[I];
    const int Origin=W.Trip*10;
    S.Reports.push_back({Origin,-1,W.Open,W.Open,Station::Source::Radio,true,6500});
    S.Reports.push_back({Origin+1,-1,W.Open,W.Open,Station::Source::Radio,false,11000});
    S.Reports.push_back({Origin,-1,W.Open,W.Open+120,Station::Source::Radio,true,6500});
}

// Pacing affects presentation only. One minute is the same committed transaction at every rate.
bool UWakeSession::Advance(double Seconds)
{
    if(!Active||!Running||Done())return false;
    Debt+=Seconds*Rate;
    bool Changed=false;
    for(int K=0;K<4&&Debt>=60&&Running;++K){
        const int I=Index();
        const auto W=Windows[I];
        const int Seen=State.Latest(W,State.Time);
        const bool WasBusy=State.Service||State.Answer||State.HandoffDue;
        const bool BeforeOpening=State.Time<W.Open;
        const auto Why=Command('I');
        Changed=true;Debt-=60;
        if(!Why.IsEmpty()||Index()!=I||(WasBusy&&!State.Answer&&!State.Service&&!State.HandoffDue)||(BeforeOpening&&State.Time>=W.Open)
           ||(Seen<0&&!State.Accepted&&State.Latest(W,State.Time)>=0)){
            Running=false;Debt=0;
            Notice=Why.IsEmpty()?TEXT("Decision point reached. Time paused."):Why;
        }
    }
    return Changed;
}
