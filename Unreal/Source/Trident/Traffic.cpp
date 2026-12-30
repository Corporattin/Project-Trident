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
    if(!FFileHelper::LoadFileToStringArray(Rows,*(FPaths::ProjectContentDir()/TEXT("Traffic34.csv")))||Rows.Num()!=1913)return false;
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
        if(Trip.Kind==TEXT("Container")||Trip.Kind==TEXT("Feeder"))Trip.Model=TEXT("container");
        if(Trip.Kind==TEXT("Dry bulk"))Trip.Model=TEXT("bulk");
        // Illustrative product subset only. The annual aggregate also includes chemicals.
        if(Trip.Kind==TEXT("Tankers")&&Trip.Id%5==2)Trip.Kind=TEXT("Product tanker");
        if(Trip.Kind==TEXT("Product tanker"))Trip.Model=TEXT("tanker");
        if(Trip.Kind==TEXT("Tug"))Trip.Model=TEXT("tug");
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
                const double Limit=Mid.Y<9.8|| (Mid.Y>17.72&&fabs(Mid.X+76.82)<.2)?8.:Trip.Speed;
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
            const auto LL=L.At(Time),M=LocalM(L.A,L.B);
            const double Bearing=M.IsNearlyZero()?75.+Trip.Id%41:Trident::BearingOf({M.X,M.Y});
            Cells.FindOrAdd(CellOf(LL)).Add(Active.Num());
            Active.Add({I,LL,Bearing,M.Size()/(L.End-L.Begin)/Trident::Knot});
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

bool FCivilTraffic::Verify()
{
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
