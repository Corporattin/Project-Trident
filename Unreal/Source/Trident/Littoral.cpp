#include "Pacific.h"

namespace Pacific
{
double Region::Height(FVector2D P) const
{
    if(!Contains(P)||Elevation.IsEmpty())return -5000;
    const double X=FMath::Clamp((P.X-152.5)*480-.5,0.,1438.9999);
    const double Y=FMath::Clamp((33.25-P.Y)*480-.5,0.,1198.9999);
    const int I=int(Y)*1440+int(X);
    auto R=[&](int J){return Elevation[J]+(Elevation[J+1]-Elevation[J])*(X-int(X));};
    return FMath::Lerp(R(I),R(I+1440),Y-int(Y));
}

bool Region::Coastal(FVector2D P,double Hour,Weather& W) const
{
    if(!At(P,Hour,W))return false;
    // Trace upwind and up-wave separately. Swell penetrates further than local chop.
    auto Shelter=[&](FVector2D Toward){
        const auto U=Toward.GetSafeNormal();
        double Result=0;
        for(double M=350;M<18000;M+=450){
            const double Z=Height(P-FVector2D(U.X/94500,U.Y/110900)*M);
            if(Z>0)Result=FMath::Max(Result,exp(-M/9500.)*(.55+.45*FMath::Min(Z/350.,1.)));
        }
        return Result;
    };
    W.Wind*=1-.62*Shelter(W.Wind);
    W.Hs*=1-.58*Shelter(W.Swell);
    const double Depth=FMath::Max(1.,-Height(P));
    W.Hs=FMath::Min(.45*Depth,W.Hs*(1+.12*exp(-Depth/30.)));
    const double DX=Height(P+FVector2D(.005,0))-Height(P-FVector2D(.005,0));
    const double DY=Height(P+FVector2D(0,.005))-Height(P-FVector2D(0,.005));
    const double Shelf=exp(-Depth/400.);
    const double Tide=sin(2*PI*Hour/12.42+P.X-154);
    W.Current=FVector2D(.21,.06)*(1-Shelf)+W.Wind*.012+
        FVector2D(-DY,DX).GetSafeNormal()*(Tide*Shelf*.62);
    return true;
}

// Exact closest approach for each shared linear time interval, including service.
bool Region::Conflict(const Track& A,const Track& B)
{
    double T=FMath::Max(A.Times[0],B.Times[0]);
    const double End=FMath::Min(A.Free,B.Free);
    if(T>=End)return false;
    int I=1,J=1;
    auto Relative=[&](double H){
        FVector2D Dir;
        const auto U=A.Position(H,Dir);
        const auto R=U-B.Position(H,Dir);
        return FVector2D(R.X*93.,R.Y*110.);
    };
    auto R=Relative(T);
    while(T<End){
        while(I<A.Times.Num()&&A.Times[I]<=T)++I;
        while(J<B.Times.Num()&&B.Times[J]<=T)++J;
        T=FMath::Min(I<A.Times.Num()?A.Times[I]:End,J<B.Times.Num()?B.Times[J]:End);
        T=FMath::Min(T,End);
        const auto Q=Relative(T),D=Q-R;
        const double K=FMath::Clamp(-(R|D)/FMath::Max(1.e-15,D.SizeSquared()),0.,1.);
        if((R+D*K).SizeSquared()<.6*.6)return true;
        R=Q;
    }
    return false;
}
}
