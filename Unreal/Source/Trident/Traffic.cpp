#include "Traffic.h"
#include "Misc/FileHelper.h"

namespace {
FVector2D LocalM(FVector2D A,FVector2D B)
{
    return {(B.X-A.X)*111320*cos((A.Y+B.Y)*PI/360),(B.Y-A.Y)*110630};
}
int HourOf(double T){return FMath::FloorToInt(T/3600);}
int CellOf(FVector2D P){return FMath::FloorToInt(P.X*5)+10000*FMath::FloorToInt(P.Y*5);}
bool Conflict(const FPassageLeg& A,const FPassageLeg& B)
{
    const double T=FMath::Max(A.Begin,B.Begin),U=FMath::Min(A.End,B.End);
    if(U<=T)return false;
    const FVector2D R=LocalM(A.At(T),B.At(T)),D=LocalM(A.At(U),B.At(U))-R;
    const double Fraction=FMath::Clamp(-(R|D)/FMath::Max(1.e-8,D.SizeSquared()),0.,1.);
    return (R+D*Fraction).SizeSquared()<400.*400.;
}
}
const TCHAR* FCivilTrip::State(double T) const
{
    if(T<Legs[0].Begin)return TEXT("Scheduled");
    if(T>=Legs.Last().End)return TEXT("Exited");
    if(T<Arrive||Arrive< -1.e8)return TEXT("Underway");
    return T<Release?TEXT("Waiting"):TEXT("Released");
}

bool FCivilTraffic::Build(const Trident::ReplayProvider& Weather)
{
    TArray<FString> Rows;
    if(!FFileHelper::LoadFileToStringArray(Rows,*(FPaths::ProjectContentDir()/TEXT("Traffic34.csv")))||Rows.Num()!=2059)return false;
    // Time buckets support continuous closest-approach checks even at 7200x.
    TMap<int,TArray<FPassageLeg>> Book;
    for(const auto& Row:Rows){
        TArray<FString> V;
        if(Row.ParseIntoArray(V,TEXT(","))<13||V.Num()%2!=1)return false;
        FCivilTrip Trip;
        Trip.Id=FCString::Atoi(*V[0]); Trip.Hull=FCString::Atoi(*V[1]);
        Trip.Kind=V[2]; Trip.Route=V[3]; Trip.Planned=FCString::Atod(*V[4]);
        Trip.Speed=FCString::Atod(*V[5]);
        const int Stop=FCString::Atoi(*V[6]);
        const double Dwell=FCString::Atod(*V[7]);
        Trip.Parent=FCString::Atoi(*V[8]);
        if(ById.Contains(Trip.Id)||Trip.Speed<1||Trip.Speed>30||Dwell<0)return false;
        if(Trip.Parent){
            if(!ById.Contains(Trip.Parent))return false;
            Trip.Planned=Trips[ById[Trip.Parent]].Arrive-900;
        }
        if(Trip.Kind==TEXT("Container"))Trip.Model=TEXT("container");
        for(const TCHAR* Family:{TEXT("LPG"),TEXT("LNG"),TEXT("Feeder"),TEXT("Fishing"),TEXT("Passenger"),TEXT("Coaster")})
            if(Trip.Kind==Family)Trip.Model=Trip.Kind.ToLower();
        if(Trip.Kind==TEXT("Vehicle / RoRo"))Trip.Model=TEXT("roro");
        if(Trip.Kind==TEXT("Dry bulk"))Trip.Model=TEXT("bulk");
        // Illustrative product subset only. The annual aggregate also includes chemicals.
        if(Trip.Kind==TEXT("Tankers")&&Trip.Id%5==2)Trip.Kind=TEXT("Product tanker");
        if(Trip.Kind==TEXT("Product tanker"))Trip.Model=TEXT("tanker");
        if(Trip.Kind==TEXT("Tug"))Trip.Model=TEXT("tug");
        static const TMap<FString,FVector2D> Dimensions={
            {TEXT("lng"),{288,46}},{TEXT("lpg"),{230,36}},{TEXT("feeder"),{166,25}},
            {TEXT("container"),{290,32}},{TEXT("bulk"),{229,32}},{TEXT("roro"),{200,32}},
            {TEXT("passenger"),{218,33}},{TEXT("fishing"),{25,8}},{TEXT("coaster"),{75,14}},{TEXT("tug"),{28,13}}};
        if(const auto* Size=Dimensions.Find(Trip.Model)){Trip.LengthM=Size->X;Trip.BeamM=Size->Y;}
        TArray<FVector2D> Points;
        for(int I=9;I<V.Num();I+=2){
            FVector2D P(FCString::Atod(*V[I]),FCString::Atod(*V[I+1]));
            if(P.ContainsNaN()||!Weather.Local({P.X,P.Y},Trident::Epoch,Trident::Front).Valid()){UE_LOG(LogTemp,Error,TEXT("Waypoint %d %s"),Trip.Id,*P.ToString());return false;}
            Points.Add(P);
        }
        double T=Trip.Planned;
        for(int I=1;I<Points.Num();I++){
            FVector2D P=Points[I-1],Q=Points[I];
            const auto Total=LocalM(P,Q);
            if(Total.Size()<10)return false;
            const int Count=FMath::CeilToInt(Total.Size()/35000.);
            const auto D=Total.GetSafeNormal();
            for(int J=1;J<=Count;J++){
                const auto Next=FMath::Lerp(Points[I-1],Q,double(J)/Count);
                const auto Mid=(Next+P)*.5;
                const auto S=Weather.Local({Mid.X,Mid.Y},Trident::Epoch+FMath::Clamp(T,0.,720.*3600),Trident::Front);
                if(!S.Valid()){UE_LOG(LogTemp,Error,TEXT("Midpoint sea %d %s"),Trip.Id,*Mid.ToString());return false;}
                const auto Along=[&](Trident::Flow U){return D.X*U.East+D.Y*U.North;};
                const double Limit=Trip.Kind==TEXT("Fishing")&&(I==2||I==3)?3.2:Mid.Y<9.8|| (Mid.Y>17.72&&fabs(Mid.X+76.82)<.2)?8.:Trip.Speed;
                const double Head=FMath::Max(0.,-Along(*S.Wind));
                const double Speed=FMath::Min(Trip.Speed,Limit)*Trident::Knot/
                    (1+.006*S.Values.Hs*S.Values.Hs+.00024*Head*Head)+Along(*S.Current);
                const double End=T+LocalM(P,Next).Size()/FMath::Max(1.,Speed);
                Trip.Legs.Add({P,Next,T,End}); T=End; P=Next;
            }
            if(I==Stop){
                Trip.Arrive=T;
                Trip.Release=T+Dwell;
                Trip.Legs.Add({Q,Q,T,Trip.Release}); T=Trip.Release;
            }
        }
        auto Unsafe=[&](){
            for(const auto& L:Trip.Legs)
                for(int H=HourOf(L.Begin);H<=HourOf(L.End);H++)
                    if(const auto* List=Book.Find(H))
                        for(const auto& B:*List)if(Conflict(L,B))return true;
            return false;
        };
        while(Unsafe()){
            if(Trip.Delay>=86400){UE_LOG(LogTemp,Error,TEXT("No slot %d"),Trip.Id);return false;}
            Trip.Delay+=600;
            for(auto& L:Trip.Legs){L.Begin+=600; L.End+=600;}
            if(Stop>=0){Trip.Arrive+=600;Trip.Release+=600;}
        }
        if(Trip.Delay>0)++Delayed;
        if(Stop>=0)VesselHours+=Dwell/3600;
        for(const auto& L:Trip.Legs)
            for(int H=HourOf(L.Begin);H<=HourOf(L.End);H++)Book.FindOrAdd(H).Add(L);
        const int Index=Trips.Num();
        for(int H=HourOf(Trip.Legs[0].Begin);H<=HourOf(Trip.Legs.Last().End);H++)Hours.FindOrAdd(H).Add(Index);
        ById.Add(Trip.Id,Index); Trips.Add(MoveTemp(Trip));
    }
    UE_LOG(LogTemp,Display,TEXT("Traffic schedule %d trips %d delayed %.2f waiting vessel-hours"),Trips.Num(),Delayed,VesselHours);
    return true;
}
void FCivilTraffic::Sample(double Time)
{
    Cells.Reset(); Active.Reset();
    const auto* List=Hours.Find(HourOf(Time));
    if(!List)return;
    for(int I:*List){
        const auto& Trip=Trips[I];
        for(const auto& L:Trip.Legs){
            if(Time<L.Begin||Time>=L.End)continue;
            auto LL=L.At(Time);
            auto M=LocalM(L.A,L.B)/(L.End-L.Begin);
            // Ease in and out of service. Match position and speed at the blend edge.
            const bool Braking=L.End==Trip.Arrive,Leaving=L.Begin==Trip.Release;
            const double Span=FMath::Min(120.,(L.End-L.Begin)*.4);
            const double U=(Braking?L.End-Time:Time-L.Begin)/Span;
            if((Braking||Leaving)&&U<1){
                const double Smooth=Span*U*U*(2-U);
                LL=L.At(Braking?L.End-Smooth:L.Begin+Smooth);
                M*=U*(4-3*U);
            }
            // A quadratic turn fillet joins moving legs with continuous velocity.
            const int LegIndex=int(&L-Trip.Legs.GetData());
            for(int Join:{LegIndex-1,LegIndex}){
                if(Join<0||Join+1>=Trip.Legs.Num())continue;
                const auto& A=Trip.Legs[Join];
                const auto& B=Trip.Legs[Join+1];
                const double Half=FMath::Min(48.,.2*FMath::Min(A.End-A.Begin,B.End-B.Begin));
                if(fabs(Time-A.End)>Half||A.A==A.B||B.A==B.B)continue;
                const double W=(Time-A.End+Half)/(2*Half);
                const auto In=A.At(A.End-Half),Out=B.At(B.Begin+Half);
                LL=In*(1-W)*(1-W)+A.B*(2*W*(1-W))+Out*W*W;
                M=(LocalM(In,A.B)*(1-W)+LocalM(A.B,Out)*W)/Half;
            }
            if(const auto* Pass=Moves.Find(Trip.Id)){
                const auto Delta=Pass->At(Time);
                const auto P=Trident::Move({LL.X,LL.Y},{Delta.X,Delta.Y});
                LL={P.Longitude,P.Latitude};
                M+=Pass->At(Time+.5)-Pass->At(Time-.5);
            }
            double Bearing=M.IsNearlyZero()?75.+Trip.Id%41:Trident::BearingOf({M.X,M.Y});
            if(M.IsNearlyZero()){
                const double Phase=Time/185.+Trip.Id;
                Bearing+=12*sin(Phase);
                const double Swing=FMath::Clamp(FMath::Min(Time-L.Begin,L.End-Time)/120.,0.,1.);
                const int K=int(&L-Trip.Legs.GetData());
                if(Swing<1&&K>0&&K+1<Trip.Legs.Num()){
                    const auto& Adj=Trip.Legs[K+(Time-L.Begin<L.End-Time?-1:1)];
                    const auto Dir=LocalM(Adj.A,Adj.B);
                    const double Course=Trident::BearingOf({Dir.X,Dir.Y});
                    Bearing=Course+std::remainder(Bearing-Course,360.)*Swing;
                }
                const double Radius=Trip.LengthM*.17*Swing;
                LL+=FVector2D(sin(Phase),.35*cos(Phase))*Radius/110000.;
            }
            Cells.FindOrAdd(CellOf(LL)).Add(Active.Num());
            Active.Add({I,LL,Bearing,M.Size()/Trident::Knot});
            break;
        }
    }
}
TArray<int> FCivilTraffic::Nearby(FVector2D Center,double Radius) const
{
    TArray<int> Result;
    const int Range=1+int(Radius/20000);
    for(int Y=-Range;Y<=Range;Y++)for(int X=-Range;X<=Range;X++)
        if(const auto* Items=Cells.Find(CellOf(Center)+Y*10000+X))
            for(int I:*Items)if(LocalM(Center,Active[I].LL).Size()<=Radius)Result.Add(I);
    Result.Sort([&](int A,int B){return LocalM(Center,Active[A].LL).SizeSquared()<LocalM(Center,Active[B].LL).SizeSquared();});
    return Result;
}

bool CheckDuty();
bool FCivilTraffic::Verify()
{
    if(!CheckDuty())return false;
    if(!Conflict({{0,0},{1,0},0,1},{{.5,-1},{.5,1},0,1})||
       Conflict({{0,0},{1,0},0,1},{{1,0},{0,0},1,2}))return false;
    for(int HoursHeld:{2,6}){
        TArray<FCivilTrip> Test;
        for(int H=0;H<48;H++){
            auto& Trip=Test.AddDefaulted_GetRef();
            Trip.Arrive=H;Trip.Release=H+HoursHeld;
            Trip.Legs.Add({{0,0},{0,0},double(H),double(H+HoursHeld+1)});
        }
        int Occupied=0;
        for(int H=0;H<48;H++){
            int Count=0;
            for(const auto& Trip:Test)if(FString(Trip.State(H))==TEXT("Waiting"))++Count;
            if(H>=6&&Count!=HoursHeld)return false;
            Occupied+=Count;
        }
        UE_LOG(LogTemp,Display,TEXT("Dwell %d h arrivals 48 occupied hours %d"),HoursHeld,Occupied);
    }
    for(int H=0;H<720;H++){
        Sample(H*3600.);
        TSet<int> Seen;
        for(const auto& C:Active){
            const auto& Trip=Trips[C.Trip];
            if(Seen.Contains(Trip.Hull)||!FMath::IsFinite(C.Knots)||C.Knots>30)return false;
            Seen.Add(Trip.Hull);
        }
    }
    return true;
}

// Finite, smooth course alteration followed by reciprocal recovery. East/north metres.
FVector2D FPassingMove::At(double Time) const
{
    const double U=FMath::Clamp((Time-Start)/(Peak-Start),0.,2.);
    return Shift*(.5-.5*cos(PI*U));
}
namespace {
enum class EDuty { Clear, HeadOn, Cross, Overtake, StandOn };
EDuty Encounter(FVector2D Separation,FVector2D Self,FVector2D Other,double& Seconds)
{
    const auto Relative=Other-Self;
    Seconds=-(Separation|Relative)/FMath::Max(.01,Relative.SizeSquared());
    if(Seconds<20||Seconds>600||(Separation+Seconds*Relative).Size()>650)return EDuty::Clear;
    const auto A=Self.GetSafeNormal(), B=Other.GetSafeNormal(), Sight=Separation.GetSafeNormal();
    if((A|B)<-.94&&(A|Sight)>.94)return EDuty::HeadOn;
    if((B|Sight)>.383&&(A|B)>.5&&Self.Size()>Other.Size())return EDuty::Overtake;
    if((A|Sight)>-.383&&A.Y*Sight.X-A.X*Sight.Y>0)return EDuty::Cross;
    return EDuty::StandOn;
}
}
void FCivilTraffic::React(const Trident::Simulation& Sim)
{
    const double Now=Sim.Seconds;
    for(auto It=Moves.CreateIterator();It;++It)
        if(Now>=2*It.Value().Peak-It.Value().Start)It.RemoveCurrent();
    Sample(Now);
    const FVector2D Own(Sim.Nav.Fix.Longitude,Sim.Nav.Fix.Latitude),V(Sim.Nav.Ground.East,Sim.Nav.Ground.North);
    for(int Index:Nearby(Own,10500)){
        const auto& C=Active[Index];
        const auto& Trip=Trips[C.Trip];
        if(Moves.Contains(Trip.Id)||C.Knots<3)continue;
        const auto Axis=Trident::AxisOf(C.Course);
        const FVector2D F(Axis.East,Axis.North),R(F.Y,-F.X);
        const auto U=F*(C.Knots*Trident::Knot);
        double Lead;
        const auto Gap=LocalM(C.LL,Own);
        const auto Duty=Encounter(Gap,U,V,Lead);
        if(Duty==EDuty::Clear||Duty==EDuty::StandOn)continue;
        const auto* Leg=Trip.Legs.FindByPredicate([&](const auto& L){return L.Begin<=Now&&Now<L.End;});
        if(!Leg||Leg->End<Now+Lead*2)continue;
        // A crossing ship eases speed to pass astern. Never trade one predicted
        // encounter for a closer one with another scheduled ship.
        const auto Shift=(Duty==EDuty::Cross?R*.45-F*.82:R)*FMath::Min(1080.,U.Size()*Lead*.48);
        FPassingMove Move{Now,Now+Lead,Shift};
        double Closest=1.e9;
        bool Safe=true;
        for(int J=1;J<=40&&Safe;J++){
            const double Dt=2*Lead*J/40;
            const auto Delta=U*Dt+Move.At(Now+Dt);
            Closest=FMath::Min(Closest,(Gap+V*Dt-Delta).Size());
            const auto P=Trident::Move({C.LL.X,C.LL.Y},{Delta.X,Delta.Y});
            Safe=Sim.At(P,Now+Dt).Valid();
            if(const auto* Bucket=Hours.Find(HourOf(Now+Dt))){
                for(int Neighbor:*Bucket){
                    if(Neighbor==C.Trip)continue;
                    const auto& N=Trips[Neighbor];
                    for(const auto& L:N.Legs){
                        if(Now+Dt<L.Begin||Now+Dt>=L.End)continue;
                        auto Distance=LocalM(C.LL,L.At(Now+Dt))-Delta;
                        if(const auto* Other=Moves.Find(N.Id))Distance+=Other->At(Now+Dt);
                        if(Distance.Size()<430)Safe=false;
                        break;
                    }
                }
            }
        }
        const double Direct=(Gap+Lead*(V-U)).Size();
        if(Safe&&Closest>Direct+80)Moves.Add(Trip.Id,Move);
    }
}
FString FCivilTraffic::Encode() const
{
    FString S;
    TArray<int> Keys;
    Moves.GetKeys(Keys);Keys.Sort();
    for(int Id:Keys){
        const auto& M=Moves[Id];
        S+=FString::Printf(TEXT("%d,%.17g,%.17g,%.17g,%.17g;"),Id,M.Start,M.Peak,M.Shift.X,M.Shift.Y);
    }
    return S;
}
bool FCivilTraffic::Decode(const FString& Data)
{
    TMap<int,FPassingMove> Pending;
    TArray<FString> Rows;
    Data.ParseIntoArray(Rows,TEXT(";"));
    for(const auto& Row:Rows){
        TArray<FString> Parts;
        if(Row.ParseIntoArray(Parts,TEXT(","))!=5)return false;
        int Id;
        FPassingMove M;
        if(!LexTryParseString(Id,*Parts[0])||!ById.Contains(Id)||Pending.Contains(Id)||
           !LexTryParseString(M.Start,*Parts[1])||!LexTryParseString(M.Peak,*Parts[2])||
           !LexTryParseString(M.Shift.X,*Parts[3])||!LexTryParseString(M.Shift.Y,*Parts[4])||
           !FMath::IsFinite(M.Start+M.Peak)||M.Peak<=M.Start||M.Shift.ContainsNaN()||M.Shift.Size()>1200)return false;
        Pending.Add(Id,M);
    }
    Moves=MoveTemp(Pending);return true;
}

bool CheckDuty()
{
    double Time;
    const FVector2D North(0,8);
    return Encounter({0,4800},North,{0,-8},Time)==EDuty::HeadOn&&
           Encounter({2400,2400},North,{-8,0},Time)==EDuty::Cross&&
           Encounter({-2400,2400},North,{8,0},Time)==EDuty::StandOn&&
           Encounter({0,1400},North,{0,4},Time)==EDuty::Overtake&&
           Encounter({0,-1400},North,{0,4},Time)==EDuty::Clear;
}
