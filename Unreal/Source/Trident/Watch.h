#pragma once
#include "Traffic.h"

enum class EReport : uint8 { Sight,Intercept,Beacon };
struct FPlot
{
    int Time;
    double Bearing;
    FVector2D Estimate;
};
struct FObservation
{
    int Key=0,Number=0,Time=0;
    EReport Source=EReport::Sight;
    FVector2D Origin{};
    double Bearing=0,Error=0,RangeM=-1,Quality=0;
    FString Description;
    TArray<FPlot> Trail;
    double Evidence=0;
    FString Aspect;
    double Spread(int Now) const {return FMath::Min(80.,Error+.085*FMath::Max(0,Now-Time));}
    double Radius(int Now) const {return (Source==EReport::Beacon?80:RangeM*(.07+.19*(1-Quality)))+9.*FMath::Max(0,Now-Time);}
    double Confidence(int Now) const {return Quality*exp(-FMath::Max(0,Now-Time)/155.);}
    bool Stale(int Now) const {return Now-Time>=75;}
};
struct FSightPath
{
    double Depth=0;
    bool Land=false,Missing=false;
    void Segment(const Trident::Sample& A,const Trident::Sample& B,double Metres);
};
struct FWatch
{
    TArray<FObservation> Reports;
    TArray<FString> Journal;
    int Counts[24]{},Kits[24]{};
    int Next=1,Selected=0;
    bool Receiver=true,Antenna=true,Interference=false,AIS=false,Lookout=true;
    int LastScan=-1;
    void Scan(const Trident::Simulation& Sim,const FCivilTraffic& Fleet);
    bool Seen(int Id,int Time) const;
    void Log(int Time,const FString& Text);
    bool ValidAt(int T,const FCivilTraffic& Fleet) const;
    FString Encode() const;
    bool Decode(const FString& Text);
    static bool Verify();
};
struct FDroneCard
{
    FString Family,Name,Shape,Job,Handling,Energy,Sensor;
    double Length=0,Width=0,Hours=0,Knots=0;
    int Slots=0;
};
struct FWatchButton
{
    FVector2D Min,Max;
    int Code;
};
