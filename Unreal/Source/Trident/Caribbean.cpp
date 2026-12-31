#include "MarineEnvironment.h"
#include <algorithm>
#include <cmath>

namespace Trident
{
namespace
{
constexpr double Rad=.017453292519943295;
double Bell(double X){return std::exp(-X*X);}
double Mix(double A,double B,double T){return A+(B-A)*T;}
double Limit(double X){return std::clamp(X,0.,1.);}
struct Node
{
    double U,V,DriftU,DriftV,Energy,Low;
    Node Blend(const Node& B,double T) const {
        return {Mix(U,B.U,T),Mix(V,B.V,T),Mix(DriftU,B.DriftU,T),Mix(DriftV,B.DriftV,T),
            Mix(Energy,B.Energy,T),Mix(Low,B.Low,T)};
    }
};
// Kilometres east and north relative to an authored westbound low.
void Relative(double Lon,double Lat,double Hour,double& X,double& Y)
{
    X=(Lon+77.6)*108+32*(Hour-16);
    Y=(Lat-13.17)*111-5*(Hour-16);
}
Node Wind(double Lon,double Lat,double Hour)
{
    double X,Y;
    Relative(Lon,Lat,Hour,X,Y);
    const double R=std::hypot(X,Y);
    const double Low=Bell(R/175);
    const double Spin=17*std::exp(.5)*Bell(R/145)/102.53;
    // Counterclockwise inflow superimposed on prevailing easterlies.
    return {-6.8-1.45*std::cos(Lat*1.5)-Spin*(Y+.18*X),
        -1.2+1.4*std::sin(Lon*1.7)+Spin*(X-.18*Y),0,0,0,Low};
}
Node Keyframe(double Lon,double Lat,double Hour)
{
    Node N=Wind(Lon,Lat,Hour);
    // Bounded history at the water column. Fixed quadrature makes random seeks
    // independent of frame rate, camera history and cache eviction.
    double E=1.1;
    for(int I=48;I>=0;--I){
        const Node W=Wind(Lon,Lat,Hour-I*.5);
        const double Target=std::min(7.8,.016*(W.U*W.U+W.V*W.V));
        E=Mix(E,Target*Target,1-std::exp(-.5/(Target*Target>E?2.:6.)));
        const double Response=1-std::exp(-.5/3.);
        N.DriftU=Mix(N.DriftU,.016*(.9063*W.U+.4226*W.V),Response);
        N.DriftV=Mix(N.DriftV,.016*(.9063*W.V-.4226*W.U),Response);
    }
    N.Energy=E;
    return N;
}
}

int64_t WeatherMisses=0;
class Caribbean
{
    struct Entry {int Key=-1; Node Value{};};
    std::array<uint8_t,64800> Mask;
    // Two adjacent 10-minute slices with shared grid nodes. Simulation thread only.
    std::array<Entry,2*121*121> Cache;
    bool Wet(int X,int Y) const {
        if(X<0||Y<0||X>=720||Y>=720)return false;
        const int Index=Y*720+X;
        return (Mask[Index/8]&(128>>(Index%8)))!=0;
    }
    Node Grid(int X,int Y,int Key){
        auto& Slot=Cache[(Key%2)*121*121+Y*121+X];
        if(Slot.Key!=Key){
            ++WeatherMisses;
            Slot.Value=Keyframe(-84+X*.1,20-Y*.1,Key/6.);
            Slot.Key=Key;
        }
        return Slot.Value;
    }
public:
    explicit Caribbean(const uint8_t* Bytes){std::copy_n(Bytes,Mask.size(),Mask.begin());}
    Sample Read(GeoPoint P,double Utc,int Mode){
        Sample S;
        S.ValidUtc=Utc;
        const double X=(P.Longitude+84)*10,Y=(20-P.Latitude)*10;
        if(X<0||X>=120||Y<0||Y>=120)return S;
        S.Water=Wet(int(X*6),int(Y*6));
        if(!*S.Water)return S;
        const double H=(Utc-Epoch)/3600.;
        if(H<0||H>720){S.Source=Quality::Expired;return S;}
        const int I=int(X),J=int(Y),K=int(H*6);
        auto Plane=[&](int Key){
            const Node A=Grid(I,J,Key).Blend(Grid(I+1,J,Key),X-I);
            const Node B=Grid(I,J+1,Key).Blend(Grid(I+1,J+1,Key),X-I);
            return A.Blend(B,Y-J);
        };
        // Atmospheric wind may cross land. In coastal cells compute the ocean
        // response locally rather than mixing marine states across land.
        Node N=Plane(K).Blend(Plane(K+1),H*6-K);
        bool Open=true;
        for(int V=J*6;Open&&V<=J*6+6;V++)
            for(int U=I*6;U<=I*6+6;U++)if(!Wet(U,V)){Open=false;break;}
        if(!Open)N=Keyframe(P.Longitude,P.Latitude,K/6.).Blend(Keyframe(P.Longitude,P.Latitude,(K+1)/6.),H*6-K);
        double A,B;
        Relative(P.Longitude,P.Latitude,H,A,B);
        const double R=std::hypot(A,B);
        const double Stripe=A+.32*B+17*std::sin(B/42.+.45*H);
        const double Bands=Bell(B/150)*(Bell(Stripe/24)+.58*Bell((Stripe+75)/17));
        const double Cells=.72+.28*std::sin(.13*B+.045*A+H*2.1);
        const bool Active=Mode==Front;
        const double Low=Active?N.Low:0;
        const double Rain=Active?(3.8*Low+42*Bands*Cells):0.;
        const double Hour=H+P.Longitude/15.+1./6.;
        const double Sun=std::sin((Hour-6)*.2617993878);
        S.Daylight=Limit(.16+.84*Sun);
        double Cloud=Limit(.15+.76*Low+.52*Bands);
        double Mist=Active?.75*Bell((B+170)/42)*Bell((A-115)/87):0;
        if(!Active){
            Cloud=Mode==Fog?.78:.14;
            Mist=Mode==Fog?1:0;
            N.U=Mode==Crosswind?-15:Mode==Fog?-1.1:-3;
            N.V=Mode==Crosswind?0:.45;
            N.DriftU=.016*N.U; N.DriftV=.016*N.V;
            N.Energy=Mode==DrySwell?.09:Mode==Fog?.04:2.25;
        }
        const double Mean=std::hypot(N.U,N.V);
        const double Pulse=.5+.5*std::sin(144*H+.27*A+.1*B);
        S.Source=Quality::Authored;
        S.Wind=Flow{N.U,N.V}; S.WindHeight=10;
        S.Gust=Mean*(1.12+.12*Pulse)+Rain*.095;
        S.Cloud=Cloud; S.Rain=Rain;
        S.Pressure=101420-2350*Low+85*std::cos(H*.524);
        S.Temperature=299.15+2.6*Sun-3*Low-1.9*Mist;
        S.Humidity=Limit(.73+.19*Low+.27*Mist+.003*Rain);
        S.CloudBase=std::max(45.,2600*(1-*S.Humidity)+450*(1-Cloud));
        // Contrast extinction coefficients add along a path. Rain is counted once.
        const double Extinction=3.912/42000+.000245*std::pow(Rain,.84)+.0085*Mist*Mist;
        S.Visibility=3.912/Extinction;
        const double East=(P.Longitude+78)*108,North=(P.Latitude-13.7)*111;
        const double Eddy=Bell(std::hypot(East,North)/155)*.0029;
        S.Background={-.19-.43*Bell((North-35*std::sin(East/130))/145)-North*Eddy,
            .13*std::sin(East/118)+East*Eddy};
        S.Drift={N.DriftU,N.DriftV};
        S.Current=Flow{S.Background.East+S.Drift.East,S.Background.North+S.Drift.North};
        S.CurrentDepth=0;
        S.WindSeaHs=std::sqrt(N.Energy);
        S.SwellHs=Mode==DrySwell?4.5:Mode==Fog?.35:1.35;
        S.SwellFrom=115; S.SwellPeriod=12;
        const double From=std::fmod(std::atan2(-N.U,-N.V)/Rad+360,360.);
        S.Values={From,Mean,std::hypot(S.WindSeaHs,S.SwellHs),4+1.4*S.WindSeaHs,From};
        return S;
    }
};

void ReplayProvider::InstallRegion(const uint8_t* Mask){Region=std::make_shared<Caribbean>(Mask);}
Sample ReplayProvider::Local(GeoPoint P,double Utc,int Mode) const
{
    return Region?Region->Read(P,Utc,Mode):Sample{};
}
GeoPoint Simulation::Position(double Metres) const
{
    if(Route.empty())return {0,0};
    const auto It=std::lower_bound(Route.begin(),Route.end(),Metres,[](const Waypoint& W,double D){return W.Metres<D;});
    if(It==Route.begin())return It->Position;
    if(It==Route.end())return Route.back().Position;
    const auto& A=*(It-1);
    const double T=(Metres-A.Metres)/(It->Metres-A.Metres);
    return {Mix(A.Position.Longitude,It->Position.Longitude,T),Mix(A.Position.Latitude,It->Position.Latitude,T)};
}
}
