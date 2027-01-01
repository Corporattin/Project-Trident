#pragma once
#include "CoreMinimal.h"

namespace Pacific
{
// All track positions are WGS84 longitude, latitude. Time in hours from 06 Oct 00 UTC.
struct Weather
{
    FVector2D Wind{},Swell{};
    FVector2D Current{};
    double Pressure=0,Rain=0,Cloud=0,Hs=0,Period=0;
};
struct Lane
{
    FString Destination,Kind;
    double Speed=0,Draft=0,First=0,Interval=0,Service=0;
    TArray<FVector2D> Fix;
};
struct Track
{
    int Route=0,Id=0;
    TArray<FVector2D> Points;
    TArray<double> Times;
    double Dock=0,Free=0,Delay=0;
    FVector2D Position(double Hour,FVector2D& Direction) const;
    bool Active(double Hour) const {return Hour>=Times[0]&&Hour<Free;}
};
struct Region
{
    TArray<int16> Elevation;
    TArray<float> Fields;
    TArray<Lane> Lanes;
    TArray<Track> Voyages;
    bool Contains(FVector2D P) const;
    bool At(FVector2D P,double Hour,Weather& Out) const;
    bool Clear(FVector2D A,FVector2D B,double Draft,double Start,double End) const;
    bool Schedule();
    double Height(FVector2D Point) const;
    bool Coastal(FVector2D Point,double Hour,Weather& Out) const;
    static bool Conflict(const Track& A,const Track& B);
    FString Install(const FString& Folder,TArray<uint8>& Image);
};
struct Chart
{
    Region Data;
    FString Error;
    bool Open=false,Running=false,Air=false,Routes=true,Follow=false;
    bool Local=false,Steady=false;
    double Orbit=132,Range=385,Pitch=13;
    double Hour=27,Zoom=1,Rate=1;
    int Selected=0;
    FVector2D Center{154,32};
    void Advance(double Dt);
    void Select(int Delta);
    FVector2D Focus() const;
};
}
