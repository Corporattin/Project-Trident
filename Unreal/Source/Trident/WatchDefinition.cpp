#include "WakeSession.h"
#include "Serialization/JsonSerializer.h"

namespace {
using Object=TSharedPtr<FJsonObject>;
bool Integer(const Object& Row,const TCHAR* Name,int& Out,int Max)
{
    double V;
    if(!Row||!Row->TryGetNumberField(Name,V)||!(V>=0&&V<=Max)||V!=int(V))return false;
    Out=int(V);return true;
}
bool ReadRows(const Object& Root,const TCHAR* Name,const TCHAR* Id,TMap<FString,Object>& Out)
{
    const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
    if(!Root->TryGetArrayField(Name,Rows)||Rows->Num()>64)return false;
    for(const auto& Item:*Rows){
        const Object* Row=nullptr;
        FString Key;
        if(!Item->TryGetObject(Row)||!(*Row)->TryGetStringField(Id,Key)||Key.IsEmpty()||Out.Contains(Key))return false;
        Out.Add(Key,*Row);
    }
    return true;
}
}
FString UWakeSession::Configure(const FString& Data)
{
    Object Root;
    FString Schema,Campaign;
    int Revision=0;
    TMap<FString,Object> Profiles,Movements;
    if(Data.Len()>8192||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Data),Root)||!Root||
       !Root->TryGetStringField(TEXT("schema"),Schema)||Schema!=TEXT("trident.watch.1")||
       !Root->TryGetStringField(TEXT("campaign"),Campaign)||Campaign!=Book.Id||
       !Integer(Root,TEXT("revision"),Revision,10000)||Revision!=1||
       !ReadRows(Root,TEXT("ships"),TEXT("id"),Profiles)||Profiles.Num()!=Book.Ships.Num()||
       !ReadRows(Root,TEXT("movements"),TEXT("order"),Movements)||Movements.Num()!=Book.Orders.Num())
        return TEXT("Check watch revision, ship profiles and passenger movements.");
    for(int I=0;I<Book.Ships.Num();++I){
        auto& H=State.Ships[I];
        const auto& Ship=Book.Ships[I];
        const auto Profile=Profiles.FindRef(Ship.Id);
        if(!Integer(Profile,TEXT("hotelKgHour"),H.Hotel,2000)||!H.Hotel||
           !Integer(Profile,TEXT("driveKgHourAt16"),H.Drive,10000)||!H.Drive||
           !Integer(Profile,TEXT("capacityKg"),H.Capacity,2000000)||Ship.Fuel>H.Capacity)
            return TEXT("Check fuel capacity and consumption for ")+Ship.Name;
        H.Initial=int64(Ship.Fuel)*3600;H.Lost=Ship.Lost;
    }
    TSet<int> Used;
    for(const auto& O:Book.Orders){
        int Id,Passengers,Minutes;
        const auto Movement=Movements.FindRef(O.Id);
        if(!Integer(Movement,TEXT("trip"),Id,99999)||Used.Contains(Id)||
           !Integer(Movement,TEXT("passengers"),Passengers,2000)||!Passengers||
           !Integer(Movement,TEXT("faultMinutes"),Minutes,90))
            return TEXT("Check trip, passenger count and casualty duration for ")+O.Id;
        Used.Add(Id);
        auto* V=Region.Voyages.FindByPredicate([Id](const auto& T){return T.Id==Id;});
        if(!V||Region.Lanes[V->Route].Kind!=TEXT("Ferry")||V->Free<=Hour(O.Opens)||V->Times[0]>=Hour(O.Deadline))
            return TEXT("No passenger sailing in the order window for ")+O.Id;
        if(Minutes){
            // Lower speed for one offshore leg. Keep every original safe-water waypoint.
            const double Begin=V->Times[0]+.45;
            const double Delay=(Minutes+int(uint32(Seed)%6))/60.;
            for(auto& T:V->Times)T+=FMath::Clamp((T-Begin)/.5,0.,1.)*Delay;
            V->Dock=V->Times.Last();V->Free=V->Dock+Region.Lanes[V->Route].Service;
            // Preserve departures already underway. Rebook subsequent traffic in departure order.
            TArray<Pacific::Track*> Queue,Booked;
            for(auto& Other:Region.Voyages){
                if(Other.Times[0]<=V->Times[0])Booked.Add(&Other);
                else Queue.Add(&Other);
            }
            Queue.Sort([](const Pacific::Track& A,const Pacific::Track& B){
                return A.Times[0]==B.Times[0]?A.Id<B.Id:A.Times[0]<B.Times[0];
            });
            auto Collision=[&](const Pacific::Track& A){
                for(const auto* B:Booked){
                    if(B->Id==A.Id||A.Times[0]>=B->Free||B->Times[0]>=A.Free)continue;
                    if(Pacific::Region::Conflict(A,*B)||
                       (Region.Lanes[B->Route].Destination==Region.Lanes[A.Route].Destination&&
                        A.Dock<B->Free&&B->Dock<A.Free))return B->Id;
                }
                return 0;
            };
            if(const int Other=Collision(*V))return FString::Printf(TEXT("Incident conflicts with underway sailing %d."),Other);
            for(auto* Later:Queue){
                int Slots=0;
                while(Collision(*Later)){
                    if(++Slots>120||Later->Free+1./12>119)return TEXT("No safe delayed sailing within coverage.");
                    for(auto& T:Later->Times)T+=1./12;
                    Later->Dock+=1./12;Later->Free+=1./12;Later->Delay+=1./12;
                }
                if(Slots)UE_LOG(LogTemp,Display,TEXT("WATCH rebooked %d by %d min"),Later->Id,Slots*5);
                Booked.Add(Later);
            }
        }
        Windows.Add({O.Opens,O.Deadline,O.Release,O.MaxAge,O.Reserve,Passengers,Id});
        if(Line.IsEmpty())Line=Region.Lanes[V->Route].Fix;
        if(Line!=Region.Lanes[V->Route].Fix)return TEXT("Separate patrol routes need a connecting passage.");
        UE_LOG(LogTemp,Display,TEXT("WATCH sailing %s trip %d depart %.3f berth %.3f release %.3f"),*O.Id,V->Id,V->Times[0],V->Dock,V->Free);
    }
    return {};
}
