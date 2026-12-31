#include "Campaign.h"
#include "Offshore.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"

namespace Wake
{
using Obj=TSharedPtr<FJsonObject>;
using Values=TArray<TSharedPtr<FJsonValue>>;
FString Read(const FString& Path)
{
    FString Data;
    const int64 Size=IFileManager::Get().FileSize(*Path);
    if(Size>0 && Size<=32768) FFileHelper::LoadFileToString(Data,*Path);
    return Data;
}
static Obj Root(const FString& Data)
{
    Obj Result;
    if(Data.IsEmpty() || Data.Len()>32768) return {};
    // Bound recursion before handing untrusted drafts to the JSON reader.
    int Depth=0;
    bool Quote=false;
    for(int I=0;I<Data.Len();++I){
        TCHAR C=Data[I];
        if(Quote && C=='\\'){++I;continue;}
        if(C=='"') Quote=!Quote;
        if(Quote) continue;
        if((C=='{'||C=='[') && ++Depth>8) return {};
        if((C=='}'||C==']') && --Depth<0) return {};
    }
    return FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Data),Result)?Result:Obj{};
}
static FString Str(const Obj& O,const TCHAR* Key)
{
    return O && O->HasTypedField<EJson::String>(Key)?O->GetStringField(Key):FString();
}
static bool Num(const Obj& O,const TCHAR* Key,double& V)
{
    return O && O->HasTypedField<EJson::Number>(Key) && O->TryGetNumberField(Key,V) && FMath::IsFinite(V);
}
static bool Count(const Obj& O,const TCHAR* Key,int& N)
{
    double V;
    if(!Num(O,Key,V)||V<0||V>100000000||V!=FMath::FloorToDouble(V))return false;
    N=int(V);return true;
}
static bool Center(const Obj& O,Trident::GeoPoint& P)
{
    const Obj* C=nullptr;
    return O->TryGetObjectField(TEXT("center_deg"),C) && Num(*C,TEXT("latitude"),P.Latitude)
        && Num(*C,TEXT("longitude"),P.Longitude) && FMath::Abs(P.Latitude)<=90 && FMath::Abs(P.Longitude)<=180;
}
FString Parse(const FString& Json,Definition& Out)
{
    Definition D;
    const Obj O=Root(Json);
    if(Str(O,TEXT("schema"))!=TEXT("trident.command.1"))return TEXT("Load a trident.command.1 package.");
    D.Id=Str(O,TEXT("id")); D.Pack=Str(O,TEXT("pack"));
    if(D.Id!=TEXT("long-wake") || !Count(O,TEXT("revision"),D.Revision)||D.Revision!=1)
        return TEXT("Select long-wake revision 1.");
    const auto* Pack=Offshore::Resolve(D.Pack,true);
    if(!Pack||!Center(O,D.Center)||!Pack->Contains(D.Center.Longitude,D.Center.Latitude))return TEXT("Specify orra.1 and a valid center_deg.");
    const FString Date=Str(O,TEXT("start"));
    if(Date.Len()!=20||!Date.StartsWith(TEXT("2017-"))||!FDateTime::ParseIso8601(*Date,D.Start)||D.Start.ToIso8601().Replace(TEXT(".000Z"),TEXT("Z"))!=Date)
        return TEXT("Set start to a valid UTC instant such as 2017-10-07T03:00:00Z.");
    const Obj* Roles=nullptr;
    if(!O->TryGetObjectField(TEXT("roles"),Roles))return TEXT("Specify both command roles.");
    D.Career=Str(*Roles,TEXT("career")); D.Theatre=Str(*Roles,TEXT("theatre"));
    if(D.Career!=TEXT("request")||D.Theatre!=TEXT("assign"))return TEXT("Career may request relief. Only Theatre may assign it.");
    const Values *Ships=nullptr,*Orders=nullptr;
    if(!O->TryGetArrayField(TEXT("ships"),Ships)||Ships->Num()!=3)return TEXT("Supply two escorts and one support ship.");
    TSet<FString> Ids;
    for(auto& V:*Ships){
        const Obj* Row=nullptr;
        if(!V->TryGetObject(Row))return TEXT("Use a ship object.");
        Ship S;
        S.Id=Str(*Row,TEXT("id")); S.Name=Str(*Row,TEXT("name"));
        if(!S.Id.StartsWith(TEXT("long-wake.ship."),ESearchCase::CaseSensitive)||S.Id.Len()<=15||Ids.Contains(S.Id)
            ||S.Name.IsEmpty()||S.Name.Len()>32||!Count(*Row,TEXT("fuelKg"),S.Fuel))
            return TEXT("Check ships for unique long-wake.ship IDs, names and nonnegative fuelKg.");
        Ids.Add(S.Id); D.Ships.Add(S);
    }
    if(!O->TryGetArrayField(TEXT("orders"),Orders)||Orders->Num()!=2)return TEXT("Supply LW-01 and LW-02.");
    for(auto& V:*Orders){
        const Obj* R=nullptr;
        if(!V->TryGetObject(R))return TEXT("Use an order object.");
        Order A;
        A.Id=Str(*R,TEXT("id")); A.Next=Str(*R,TEXT("next")); A.Title=Str(*R,TEXT("title"));
        A.Lead=Str(*R,TEXT("ship")); A.Relief=Str(*R,TEXT("relief"));
        if(A.Id!=(D.Orders.IsEmpty()?TEXT("LW-01"):TEXT("LW-02"))||A.Next!=(D.Orders.IsEmpty()?TEXT("LW-02"):TEXT("end"))
           ||A.Title.IsEmpty()||A.Title.Len()>36)return TEXT("Link titled orders LW-01 to LW-02 to end.");
        if(A.Lead!=D.Ships[0].Id||A.Relief!=D.Ships[1].Id)return TEXT("Bind ship and relief to the first and second escort IDs.");
        if(!Count(*R,TEXT("opens"),A.Opens)||!Count(*R,TEXT("deadline"),A.Deadline)
          ||!Count(*R,TEXT("release"),A.Release)||!Count(*R,TEXT("reportMaxAge"),A.MaxAge)
          ||A.Opens>=A.Deadline||A.Deadline>A.Release||!A.MaxAge
          ||(!D.Orders.IsEmpty()&&A.Opens<D.Orders.Last().Deadline))
            return TEXT("Check opens, deadline, release and reportMaxAge in seconds. Separate order windows.");
        if(!Count(*R,TEXT("fuelKg"),A.Fuel)||!A.Fuel||!Count(*R,TEXT("reserveKg"),A.Reserve))
            return TEXT("Set a positive fuelKg budget and nonnegative reserveKg.");
        D.Orders.Add(A);
    }
    if(!Pack->Covers(D.Start.ToUnixTimestamp(),FMath::Max(D.Orders[0].Release,D.Orders[1].Release)))
        return TEXT("Move the orders and relief windows inside the October 2017 pack.");
    Out=MoveTemp(D);return {};
}
FString DecodeArea(const FString& Json,Area& Out)
{
    Out={};
    const Obj O=Root(Json);
    if(Str(O,TEXT("schema"))!=TEXT("trident.study-area.1"))return TEXT("Export a trident.study-area.1 JSON file (32 KiB maximum).");
    if(!Center(O,Out.Center))return TEXT("Fix center_deg latitude (-90 to 90) and longitude (-180 to 180).");
    Out.Source=Str(O,TEXT("weather")); Out.Suggestion=Str(O,TEXT("vesselStudy"));
    if(Out.Source.IsEmpty()||!Num(O,TEXT("elapsedHours"),Out.Elapsed)||Out.Elapsed<0)
        return TEXT("Re-export with weather and nonnegative elapsedHours.");
    return {};
}
FString Inspect(const FString& Json,const Trident::ReplayProvider& Weather,Area& Out,int64 Start,int Duration)
{
    const FString Reason=DecodeArea(Json,Out);
    if(!Reason.IsEmpty())return Reason;
    if(!Offshore::Caribbean().Covers(Start,Duration))
        return TEXT("Choose a positive duration inside the Caribbean 30-day weather window.");
    // A stationary exercise validates only the named fix, never an unsampled route.
    Out.Begin=Weather.Local(Out.Center,Start,Trident::Front);
    if(!Out.Begin.Water.has_value())return TEXT("No regional water data. Choose a Caribbean fix or install coverage.");
    if(!*Out.Begin.Water)return TEXT("The water mask marks land. Move the center offshore and re-export.");
    Out.End=Weather.Local(Out.Center,Start+Duration,Trident::Front);
    if(!Out.Begin.Valid()||!Out.End.Valid())return TEXT("Regional weather unavailable. Shorten the exercise or change UTC.");
    return {};
}
}
