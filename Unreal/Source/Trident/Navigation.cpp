#include "MarineEnvironment.h"
#include <cmath>
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace Trident
{
namespace {
constexpr double Degree=.017453292519943295;
Flow ScaleAt(double Lat)
{
    const double A=Lat*Degree;
    const double D=1-.00669437999*std::sin(A)*std::sin(A);
    return {Degree*6378137*std::cos(A)/std::sqrt(D),Degree*6335439.327/(D*std::sqrt(D))};
}
Flow Delta(GeoPoint A,GeoPoint B)
{
    const Flow S=ScaleAt((A.Latitude+B.Latitude)*.5);
    return {(B.Longitude-A.Longitude)*S.East,(B.Latitude-A.Latitude)*S.North};
}
Flow Starboard(Flow A){return {A.North,-A.East};}
double Hull(double U)
{
    const double R=std::log10(std::max(1.e5,290*U/1.1e-6))-2;
    return .5*1025*290*56*.86*U*U*(1.26*.075/(R*R)+.00045);
}
}
double Dot(Flow A,Flow B){return A.East*B.East+A.North*B.North;}
double Length(Flow A){return std::hypot(A.East,A.North);}
double BearingOf(Flow A){return std::fmod(360+std::atan2(A.East,A.North)/Degree,360.);}
Flow AxisOf(double D){return {std::sin(D*Degree),std::cos(D*Degree)};}
GeoPoint Move(GeoPoint P,Flow M)
{
    const Flow S=ScaleAt(P.Latitude+.5*M.North/111000);
    return {P.Longitude+M.East/S.East,P.Latitude+M.North/S.North};
}

void Helm::Drive(const Sample& Air,double Course,double Command,double Dt)
{
    Set=*Air.Current;
    const Flow Track=AxisOf(Course);
    Along=Dot(Set,Track);
    const double Desired=Course-std::atan2(Cross,1400.)/Degree;
    const double Beam=Dot(Set,Starboard(AxisOf(Desired)));
    const double Stw=std::hypot(Speed,Sway);
    Blocked=std::abs(Beam)>=Stw || Dot(Set,AxisOf(Desired))+std::sqrt(std::max(0.,Stw*Stw-Beam*Beam))<=0;
    if(!Manual)Order=Desired-(std::asin(std::clamp(Beam/std::max(.01,Stw),-1.,1.))+std::atan2(Sway,Speed))/Degree;
    const double Limit=std::min(.4,.04*Speed)*Dt;
    const double Turn=std::clamp(std::remainder(Order-Heading,360.),-Limit,Limit);
    Heading=std::fmod(Heading+Turn+360,360.);
    const Flow F=AxisOf(Heading),R=Starboard(F);
    Apparent=*Air.Wind-(F*Speed+R*Sway+Set);
    // Projected frontal and beam areas. Balance lateral wind with underwater lift.
    const double Density=Air.Pressure.value_or(101325)/(287.05*Air.Temperature.value_or(293));
    const double Q=.5*Density*Length(Apparent);
    AirKN=-Q*.85*875*Dot(Apparent,F)/1000;
    const double Side=Q*4250*Dot(Apparent,R);
    const double Drift=Side/(.5*1025*290*12*.65*std::max(1.,Speed));
    Sway+=(std::clamp(Drift,-.65,.65)-Sway)*(1-std::exp(-Dt/65.));
    // Head seas cost more than following seas. Keep swell and local sea independent.
    auto Waves=[&](double H,double From){
        return H*H*(.72+.48*Dot(F,AxisOf(From)));
    };
    WaveKN=.5*1025*290*56*.86*Speed*Speed*.000023/1000*
        (Waves(Air.SwellHs,Air.SwellFrom)+Waves(Air.WindSeaHs,Air.Values.WaveFrom));
    const double Resistance=Hull(Speed)+1000*(AirKN+WaveKN)+std::abs(Side*Sway)/std::max(Speed,1.);
    // Governor with finite sea margin, shaft ramp and effective surge mass.
    const double Nominal=Hull(Command)*Command/.68e6;
    const double Target=std::clamp((Resistance+410000*(Command-Speed))*Speed/.68e6,0.,std::min(32.,std::max(.4,1.14*Nominal)));
    MW+=(Target-MW)*(1-std::exp(-Dt/25.));
    const double Thrust=std::min(2.e6,MW*.68e6/std::max(.45,Speed));
    Speed=std::clamp(Speed+(Thrust-Resistance)*Dt/97000000,.05,15.);
    const double Load=MW/32.;
    // g/kWh times MW equals kg/h. Auxiliary generators stay on at low load.
    KgHour=MW*(174+55*std::pow(Load-.78,2)+12*std::exp(-12*Load))+.72*205;
    Fuel+=KgHour*Dt/3600;
    Ground=F*Speed+R*Sway+Set;
    Apparent=*Air.Wind-Ground;
}

void Simulation::StartHelm()
{
    Nav={};
    Nav.Fix=Position(DistanceM());
    Nav.Heading=Nav.Order=BearingOf(Delta(Position(DistanceM()-10),Position(DistanceM()+10)));
    Nav.Speed=Speed*Knot;
    Nav.MW=Hull(Nav.Speed)*Nav.Speed/.68e6;
    const auto S=At(Nav.Fix,Seconds);
    if(S.Valid())Nav.Drive(S,Nav.Heading,Nav.Speed,0);
}

bool Simulation::Navigate(int Dt)
{
    const double M=DistanceM(),End=Route.back().Metres;
    const GeoPoint Anchor=Position(M);
    const Flow Leg=Delta(Anchor,Position(M+10));
    const auto S=At(Nav.Fix,Seconds);
    if(!S.Valid()||Length(Leg)<1.e-7)return false;
    const Flow Tangent=Leg*(1/Length(Leg));
    const double Course=BearingOf(Tangent);
    // Roll back the small dynamic state on an unsafe step, without copying the wake.
    std::deque<Flow> History;
    History.swap(Nav.Wake);
    Helm Next=Nav;
    History.swap(Nav.Wake);
    Next.Drive(S,Course,Speed*Knot,Dt);
    if(!Dt){
        Next.Wake.swap(Nav.Wake);
        Nav=std::move(Next);
        return true;
    }
    Next.Fix=Move(Nav.Fix,Next.Ground*Dt);
    const Flow OffsetM=Delta(Anchor,Next.Fix);
    const double Progress=M+Dot(OffsetM,Tangent);
    Next.Cross=Dot(OffsetM,Starboard(Tangent));
    // Reject crossing a major course change outside its capture radius.
    if(std::abs(Next.Cross)>500 && Progress>M){
        const auto Gate=std::upper_bound(Route.begin(),Route.end(),M,
            [](double AtM,const Waypoint& W){return AtM<W.Metres;});
        if(Gate!=Route.end()&&Gate->Metres<=Progress && Gate+1!=Route.end()){
            const auto NewLeg=Delta(Gate->Position,(Gate+1)->Position);
            if(Dot(NewLeg,Tangent)<.995*Length(NewLeg))return false;
        }
    }
    if(Progress<0||std::abs(Next.Cross)>18520||!At(Next.Fix,Seconds+Dt).Valid()||
       (Progress>=End && std::abs(Next.Cross)>200))return false;
    Next.WaterPath=Nav.WaterPath+(Next.Ground-Next.Set)*Dt;
    Next.Wake.swap(Nav.Wake);
    if(Dt==1 && Seconds%5==0){
        Next.Wake.push_back(Nav.WaterPath);
        if(Next.Wake.size()>1200)Next.Wake.pop_front();
    }
    Nav=std::move(Next);
    Units=Progress>=End?int64_t(std::ceil(End*3600000/1852)):std::llround(Progress*3600000/1852);
    return true;
}

int Simulation::Forecast(int PreviewHour,GeoPoint& Point,double& FuelKg) const
{
    Point=Nav.Fix;
    if(Nav.Manual||Nav.Blocked)return -1;
    Simulation Copy=*this;
    const double End=Route.back().Metres;
    for(int I=0;I<43200;I++){
        if(Copy.DistanceM()>=End){FuelKg=Copy.Nav.Fuel;return Copy.Seconds;}
        const int Dt=End-Copy.DistanceM()<500?1:20;
        if(!Copy.Navigate(Dt)||Copy.Nav.Blocked)return -1;
        Copy.Seconds+=Dt;
        if(Copy.Seconds<=Seconds+PreviewHour*3600)Point=Copy.Nav.Fix;
    }
    return -1;
}

std::string Helm::Encode() const
{
    std::ostringstream Out;
    Out<<std::setprecision(17);
    for(double V:{Fix.Longitude,Fix.Latitude,WaterPath.East,WaterPath.North,Ground.East,Ground.North,
        Apparent.East,Apparent.North,Set.East,Set.North,Heading,Order,Speed,Sway,Cross,Along,MW,KgHour,Fuel,WaveKN,AirKN})Out<<V<<' ';
    Out<<Manual<<' '<<Blocked<<' '<<Wake.size();
    for(auto P:Wake)Out<<' '<<P.East<<' '<<P.North;
    return Out.str();
}
bool Helm::Decode(const std::string& Text)
{
    std::istringstream In(Text);
    for(double* V:{&Fix.Longitude,&Fix.Latitude,&WaterPath.East,&WaterPath.North,&Ground.East,&Ground.North,
        &Apparent.East,&Apparent.North,&Set.East,&Set.North,&Heading,&Order,&Speed,&Sway,&Cross,&Along,&MW,&KgHour,&Fuel,&WaveKN,&AirKN})
        if(!(In>>*V)||!std::isfinite(*V)||std::abs(*V)>1.e8)return false;
    int Count;
    if(!(In>>Manual>>Blocked>>Count)||Count<0||Count>1200||Speed<=0||Speed>15||MW<0||MW>32||Fuel<0)return false;
    Wake.resize(Count);
    for(auto& P:Wake)if(!(In>>P.East>>P.North)||std::abs(P.East)>1.e8||std::abs(P.North)>1.e8)return false;
    return Encode()==Text;
}
}
