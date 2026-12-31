#include "MarineEnvironment.h"
#include <cmath>
#include <algorithm>

namespace Trident
{
static double Bearing(double A,double B,double T)
{
    const double Delta=std::fmod(B-A+540.,360.)-180.;
    return std::fmod(A+Delta*T+360.,360.);
}

Record ReplayProvider::Blend(Record A,Record B,double T)
{
    return {Bearing(A.WindFrom,B.WindFrom,T),A.Wind+(B.Wind-A.Wind)*T,
        std::sqrt(A.Hs*A.Hs*(1-T)+B.Hs*B.Hs*T),A.Period+(B.Period-A.Period)*T,
        Bearing(A.WaveFrom,B.WaveFrom,T)};
}

ReplayProvider::ReplayProvider()
{
    double Energy=.45*.45;
    for(int I=0;I<240;I++){
        const double X=(I-94)/36.;
        const double Wind=5+17*std::exp(-X*X);
        const double Target=std::min(8.,.016*Wind*Wind);
        if(I)Energy+=(Target*Target-Energy)*(1-std::exp(-.1/(Target*Target>Energy?2.:6.)));
        const double From=40+95.*I/239;
        Event[I]={From,Wind,std::sqrt(Energy+1.15*1.15),4+1.6*std::sqrt(Energy),From};
    }
}

bool ReplayProvider::Install(const std::array<Record,240>& Rows)
{
    for(const auto& R:Rows)
        if(!(R.WindFrom>=0&&R.WindFrom<=360&&R.WaveFrom>=0&&R.WaveFrom<=360&&
            R.Wind>=0&&R.Wind<90&&R.Hs>=0&&R.Hs<90&&R.Period>0&&R.Period<90))return false;
    Station=Rows;
    Loaded=true;
    return true;
}

Sample ReplayProvider::Query(GeoPoint P,double Utc,int Mode,int Version,bool Tail) const
{
    Sample S;
    S.ValidUtc=Utc;
    if(Version!=Revision||!std::isfinite(Utc)||!(std::abs(P.Latitude)<=90&&std::abs(P.Longitude)<=180))return S;
    const double Time=Utc-Epoch;
    if(Time<0){S.Source=Quality::Expired;return S;}
    if(Mode>=0&&Mode<Buoy){
        const double X=(Time/3600.-16.)/4.5;
        const double Heights[]={1.25+4.65*std::exp(-X*X),.38,2.7,6.4};
        S.Values.Hs=Heights[Mode];
        S.Source=Quality::Legacy;
        return S;
    }
    // Test-only gradient proves that queries can vary independently of the camera.
    if(Mode==SpatialFixture){
        S.Source=Quality::Authored;
        S.Current=Flow{P.Longitude/180.,P.Latitude/90.};
        return S;
    }
    if(Mode>=Front&&Mode<=Crosswind)return Local(P,Utc,Mode);
    if(Mode!=Buoy&&Mode!=Squall)return S;
    const bool Observed=Mode==Buoy;
    if(Observed&&!Loaded)return S;
    const auto& Rows=Observed?Station:Event;
    const double Row=Time/(Observed?3600.:360.);
    if(Row>239){
        if(Observed||!Tail){S.Source=Quality::Expired;return S;}
        // Continue with 5 m/s background wind and six-hour wind-sea relaxation.
        const double E0=Event.back().Hs*Event.back().Hs-1.15*1.15;
        const double E=.16+(E0-.16)*std::exp(-(Row-239)/60.);
        S.Values={135.,5+(Event.back().Wind-5)*std::exp(-(Row-239)/10.),std::sqrt(E+1.15*1.15),4+1.6*std::sqrt(E),135.};
        S.Source=Quality::Tail;
    }else{
        const int I=int(Row);
        S.Values=Blend(Rows[I],Rows[std::min(239,I+1)],Row-I);
        S.Source=Observed?Quality::Station:Quality::Authored;
    }
    const double Angle=S.Values.WindFrom*.017453292519943295;
    S.Wind=Flow{-S.Values.Wind*std::sin(Angle),-S.Values.Wind*std::cos(Angle)};
    if(!Observed){
        S.SwellHs=1.15; S.SwellPeriod=12; S.SwellFrom=115;
        S.WindSeaHs=std::sqrt(S.Values.Hs*S.Values.Hs-1.15*1.15);
    }
    return S;
}

int Simulation::MilliKnots() const
{
    if(SeaMode>=Front)return int(std::round(1000*Nav.Speed/Knot));
    const GeoPoint Point{0,0};
    const double H=At(Point,Seconds).Values.Hs;
    const double Excess=std::max(0.,H*H-.38*.38);
    return int(std::round(1000.*Speed*std::pow((1+.0017*Excess)/(1+.0105*Excess),1./3.)));
}

Simulation::Stop Simulation::Advance(double Dt,double EndM,const std::function<void()>& TrafficTick,const std::function<void()>& Trace)
{
    if(!Running)return Stop::None;
    Fraction+=Dt*Rates[Rate];
    while(Fraction>=1 && DistanceM()<EndM){
        if(SeaMode==Buoy&&Seconds+Offset>=239*3600)break;
        if(SeaMode>=Front){
            if(!Navigate(1)){Running=false; Fraction=0; return Stop::Coverage;}
        }else Units+=MilliKnots();
        ++Seconds;
        if(TrafficTick&&SeaMode>=Front&&Seconds%15==0)TrafficTick();
        Fraction-=1;
        if(Trace)Trace();
    }
    const bool Arrived=DistanceM()>=EndM;
    if(!Arrived && !(SeaMode==Buoy&&Seconds+Offset>=239*3600))return Stop::None;
    Running=false; Fraction=0;
    return Arrived?Stop::Arrival:Stop::Coverage;
}
}
