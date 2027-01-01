#pragma once
#include "CoreMinimal.h"
#include "MarineEnvironment.h"
#include "Pacific.h"

namespace Wake
{
struct Ship
{
    FString Id, Name;
    int Fuel=0;
    bool Lost=false;
};
struct Order
{
    FString Id, Title, Next, Lead, Relief;
    int Opens=0, Deadline=0, Release=0, Fuel=0, Reserve=0, MaxAge=0;
};
struct Definition
{
    FString Id, Pack;
    int Revision=0;
    FDateTime Start;
    Trident::GeoPoint Center{};
    TArray<Ship> Ships;
    TArray<Order> Orders;
    FString Career, Theatre;
};
struct Area
{
    Trident::GeoPoint Center{};
    FString Source, Suggestion;
    double Elapsed=0;
    Trident::Sample Begin, End;
};
FString Read(const FString& Path);
FString Parse(const FString& Json,Definition& Out);
FString DecodeArea(const FString& Json,Area& Out);
FString Inspect(const FString& Json,const Trident::ReplayProvider& Weather,Area& Out,
                int64 Start=Trident::Epoch,int Duration=21600);

enum class Offer { Ready, Delayed, Refused };
struct Receipt
{
    FString Id, Hull, Outcome;
    int Release=0;
};
struct History
{
    TArray<Ship> Ships;
    TArray<Receipt> Receipts;
    FString Pending;
    FString Reserve(const Definition& D,int Index,bool Theatre,bool Direct,Offer Availability);
    FString Settle(const Definition& D,int Index,int ReportTime,int Received,bool Identified);
    bool Available(const Order& O,const FString& Hull) const;
};
struct Desk
{
    bool Open=false, Theatre=false, Atlas=false, High=false, Orra=false;
    bool Persistent=false;
    int Generation=0,Seconds=0,ServiceEnd=0;
    FString Journal,Assignment,Folder;
    FString PackageText,ExpectedSlots[2];
    bool Serviced=false;
    FString StartLedger(const FString& Directory,bool Create=true);
    FString Act(TCHAR Action);
    FString Apply(TCHAR Action);
    FString Record() const;
    bool Publish();
    FString Slot(int G) const;
    Definition Campaign;
    History Copy;
    Area Study;
    FString Error, Message, Origin;
    int Preset=0, Hour=0, Duration=6;
    FString Draft;
    void CheckArea(const Trident::ReplayProvider& Weather,const Pacific::Region* Alternate=nullptr);
    void Load();
    void Reset();
    void Import(bool External,const Trident::ReplayProvider& Weather);
    void Decide(bool Ask);
};
}
