#pragma once
#include "CoreMinimal.h"

namespace Passage {
struct Voyage {
    static constexpr int End=2592000;
    static constexpr int64 Length=1927254593;
    int Time=0,Leg=0,Until=0,Mark=0,Seed=17;
    int64 Mm=0,Fuel=460000000,Burn=0,Loaded=0;
    double Wind=8,Wave=1.6,Current=0,Visibility=20;
    uint32 Digest=0;
    TArray<FString> Events;
    FString Receipt() const;
    void Advance(int Seconds,int Limit=End,bool Stop=false);
};
struct Desk {
    bool Open=false;
    FString Path,Prior,Message;
    Voyage Ship;
    TArray<FVector> Route;
    bool Load(const FString& Folder,int Seed);
    FVector Position() const;
    void Jump(bool Hour);
    bool Verify() const;
};
}
