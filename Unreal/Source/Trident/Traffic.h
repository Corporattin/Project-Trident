#pragma once
#include "CoreMinimal.h"
#include "MarineEnvironment.h"

// A sailing is an immutable timeline. Its model may be discarded at any time.
struct FPassageLeg
{
    FVector2D A,B;
    double Begin,End;
    FVector2D At(double T) const {return FMath::Lerp(A,B,(T-Begin)/(End-Begin));}
};
struct FCivilTrip
{
    int Id=0,Hull=0,Parent=0;
    FString Kind,Route,Model;
    double Planned=0,Delay=0,Arrive=-1.e9,Release=-1.e9,Speed=0;
    TArray<FPassageLeg> Legs;
    double LengthM=228,BeamM=32;
    const TCHAR* State(double T) const;
};
struct FContactFix
{
    int Trip;
    FVector2D LL;
    double Course,Knots;
};
struct FPassingMove
{
    double Start,Peak;
    FVector2D Shift;
    FVector2D At(double Time) const;
};
struct FCivilTraffic
{
    TArray<FCivilTrip> Trips;
    TMap<int,int> ById;
    TMap<int,TArray<int>> Hours,Cells;
    TArray<FContactFix> Active;
    TMap<int,FPassingMove> Moves;
    void React(const Trident::Simulation& Sim);
    FString Ledger(double Time) const;
    FString Encode() const;
    bool Decode(const FString& Data);
    int Delayed=0;
    double VesselHours=0;
    bool Build(const Trident::ReplayProvider& Weather);
    void Sample(double Time);
    TArray<int> Nearby(FVector2D Center,double Radius) const;
    bool Verify();
};
