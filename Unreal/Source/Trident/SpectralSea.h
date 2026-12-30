#pragma once
#include "CoreMinimal.h"
#include "MarineEnvironment.h"

// Simulation coordinates are fixed east/south metres. Each field packs two
// real inverse transforms into a complex one: (height, convergence),
// horizontal orbital displacement, and slope, respectively.
class FSpectralSea
{
public:
    struct FSample
    {
        FVector2f Z, Offset, Gradient;
        FSample operator+(const FSample& B) const {return {Z+B.Z,Offset+B.Offset,Gradient+B.Gradient};}
        FSample operator-(const FSample& B) const {return {Z-B.Z,Offset-B.Offset,Gradient-B.Gradient};}
        FSample operator*(float W) const {return {Z*W,Offset*W,Gradient*W};}
    };
    struct FWave
    {
        double X,Y,Phase,A,Omega;
    };
    TArray<FWave> Waves;
    FSpectralSea();
    void Evaluate(FVector Map,FVector Forward,FVector Right,double Time,double Height,bool Render,const Trident::Sample* Air=nullptr);
    FSample Sample(double X,double Y,double Radius) const;
    bool Verify();
private:
    static constexpr int N=128;
    struct FMode
    {
        int Bin,Mirror;
        double X,Y,K,Omega,Seed,Weight;
    };
    struct FLayer
    {
        double Span;
        TArray<FMode> Modes, Candidates;
        TArray<double> Amplitudes;
        TArray<FSample> Field;
        FSample Lookup(double X,double Y) const;
    };
    FLayer Layers[3];
    FVector2f Roots[N/2];
    int Reverse[N];
    void Transform(TArray<FSample>& Field) const;
};
