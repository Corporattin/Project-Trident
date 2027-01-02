#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstdint>

// All times are seconds since campaign start. A report's time is never its relay time.
namespace Station
{
enum class Source { Radio, Bearing, Visual };
struct Observation {
    int Lineage, Observer, Seen, Delivered;
    Source Kind;
    bool Match;
    double ErrorM;
    bool Eligible(int Open,int Deadline,int Age) const {
        return Kind==Source::Visual&&Match&&Seen>=Open&&Seen<=Delivered&&Delivered<=Deadline&&Deadline-Seen<=Age;
    }
};
struct Window {
    int Open,Deadline,Release,Age,Reserve,Passengers,Trip;
};
struct Hull {
    double Miles=0,Knots=0,ThroughWater=0,AlongSet=0,Course=0;
    int Free=0;
    int64_t Initial=0,Supply=0,Burn=0; // kg * 3600, including fractional burn
    int Hotel=0,Drive=0,Capacity=0;
    bool Lost=false;
    double Fuel() const {return (Initial+Supply-Burn)/3600.;}
    bool Available(int T,int Reserve) const {return !Lost&&Free<=T&&Fuel()>=Reserve;}
    int Rate(double Speed,double Waves) const {
        return Hotel+int(std::round(Drive*std::pow(Speed/16.,3)*(1+.04*Waves)));
    }
};
struct Result {
    int Unit,Age,Free,Unresolved;
    bool Confirmed,Escorted;
    int64_t Burn;
};
struct State {
    Hull Ships[3];
    int Wing=-1,Joined=-1,HandoffDue=0,LastHandoff=0;
    bool Delegate=false,Tight=false;
    int Time=0,Unit=-1,Request=0,Answer=0,Service=0,Speed=16,OnStation=0;
    bool Fleet=false,Transferred=false,Watching=true,Unsure=false,Accepted=false;
    std::vector<Observation> Reports;
    std::vector<Result> Results;

    int Latest(const Window& W,int T) const {
        int Last=-1;
        for(const auto& R:Reports)
            if(R.Eligible(W.Open,T,W.Age))Last=std::max(Last,R.Seen);
        return Last;
    }
    int Claims(const Window& W) const {
        std::vector<int> Origins;
        for(const auto& R:Reports){
            if(R.Kind!=Source::Radio||R.Seen<W.Open||R.Delivered>Time||R.Seen>R.Delivered)continue;
            if(std::find(Origins.begin(),Origins.end(),R.Lineage)==Origins.end())Origins.push_back(R.Lineage);
        }
        return int(Origins.size());
    }
    // A safe passage requires sustained escort. Recognition alone is insufficient.
    void Close(const Window& W) {
        const int Last=Latest(W,W.Deadline);
        const bool Protected=Accepted&&OnStation>=900;
        Results.push_back({Unit,Last<0?-1:W.Deadline-Last,Unit<0?0:Ships[Unit].Free,
            Protected?0:W.Passengers,Last>=0&&!Unsure,Protected,Unit<0?0:Ships[Unit].Burn});
        Wing=Joined=-1;HandoffDue=0;Delegate=Tight=false;Unit=-1;Request=Answer=OnStation=0;Watching=true;Accepted=Unsure=false;
    }
};
}
