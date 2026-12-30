#pragma once
#include <array>
#include <memory>
#include <vector>
#include <cstdint>
#include <optional>

namespace Trident
{
constexpr int Buoy=4, Squall=5, SpatialFixture=6, Front=7, Fog=8, DrySwell=9, Crosswind=10;
constexpr int64_t Epoch=1705709400; // 2024-01-20 00:10 UTC
constexpr int Revision=1, Seed=78192;
constexpr int Rates[]={1,10,60,600,3600,7200};
struct GeoPoint { double Longitude, Latitude; };
struct Flow { double East,North; };
struct Record { double WindFrom,Wind,Hs,Period,WaveFrom; };
enum class Quality { Missing, Legacy, Station, Authored, Tail, Expired };
struct Sample
{
    Record Values{};
    Flow Background{}, Drift{};
    double Daylight=1;
    Quality Source=Quality::Missing;
    double ValidUtc=0;
    std::optional<Flow> Wind, Current;
    std::optional<double> WindHeight, Visibility, Rain, Gust, Pressure, Temperature, Humidity, Cloud, CloudBase, CurrentDepth;
    std::optional<bool> Water;
    double WindSeaHs=0, SwellHs=0, SwellPeriod=0, SwellFrom=0;
    bool Valid() const {return Source!=Quality::Missing && Source!=Quality::Expired;}
};

class Caribbean;
class ReplayProvider
{
    std::array<Record,240> Station{},Event{};
    bool Loaded=false;
    std::shared_ptr<Caribbean> Region;
public:
    ReplayProvider();
    void InstallRegion(const uint8_t* Mask);
    Sample Local(GeoPoint P,double Utc,int Mode) const;
    bool Install(const std::array<Record,240>& Rows);
    static Record Blend(Record A,Record B,double T);
    Sample Query(GeoPoint Position,double Utc,int Mode,int Version=Revision,bool Tail=false) const;
};

struct Simulation
{
    ReplayProvider Weather;
    struct Waypoint {GeoPoint Position;double Metres;};
    std::vector<Waypoint> Route;
    GeoPoint Position(double Metres) const;
    int Seconds=0,Speed=18,Rate=0,SeaMode=0,Offset=0;
    int64_t Units=0;
    bool Running=false;
    double Fraction=0;
    double DistanceM() const {return Units*1852.0/3600000;}
    double Utc(double Time) const {return Epoch+Offset+Time;}
    Sample At(GeoPoint Point,double Time) const {return Weather.Query(Point,Utc(Time),SeaMode,Revision,true);}
    int MilliKnots() const;
    enum class Stop { None, Arrival, Coverage };
    Stop Advance(double Dt,double EndM);
};
}
