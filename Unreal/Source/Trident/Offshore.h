#pragma once
#include "CoreMinimal.h"
#include "MarineEnvironment.h"

namespace Offshore
{
// Curated revisions only. Never choose a fictional layer merely because coordinates match.
struct Pack
{
    const TCHAR* Id;
    double West,South,East,North;
    int64 Epoch;
    int Hours;
    bool Alternate;
    bool Contains(double Lon,double Lat) const
    {
        return Lon>=West&&Lon<East&&Lat>South&&Lat<=North;
    }
    bool Covers(int64 Start,int64 Duration) const
    {
        return Duration>0&&Duration<=Hours*3600&&Start>=Epoch&&Start<=Epoch+Hours*3600-Duration;
    }
};
inline const Pack& Caribbean()
{
    static const Pack Entry{TEXT("caribbean.1"),-84,8,-72,20,Trident::Epoch,720,false};
    return Entry;
}
inline const Pack& Orra()
{
    static const Pack Entry{TEXT("orra.1"),152.5,30.75,155.5,33.25,FDateTime(2017,10,6).ToUnixTimestamp(),119,true};
    return Entry;
}
inline const Pack* Resolve(const FString& Id,bool Fictional)
{
    for(const Pack* P:{&Caribbean(),&Orra()})
        if(P->Alternate==Fictional && Id==P->Id)return P;
    return nullptr;
}
}
