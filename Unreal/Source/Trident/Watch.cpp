#include "Watch.h"
#include "Misc/Base64.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

void FSightPath::Segment(const Trident::Sample& A,const Trident::Sample& B,double Metres)
{
    for(const auto* S:{&A,&B}){
        if(S->Water && !*S->Water)Land=true;
        else if(!S->Valid()||!S->Water||!S->Visibility)Missing=true;
        else Depth+=1.956*Metres/FMath::Max(1.,*S->Visibility);
    }
}
namespace {
double Horizon(double Height,double Target)
{
    return 3570*(sqrt(Height)+sqrt(Target));
}
double Noise(int Id,int Time,int Salt)
{
    FRandomStream Random(Trident::Seed+Id*91+Time*7+Salt);
    return 2.*Random.FRand()-1.;
}
bool Transmitting(int Id,int Time)
{
    return Id==400001?Time%480<120:(Time+Id%599)%600<330;
}
FString Channel(EReport S)
{
    return S==EReport::Sight?TEXT("Visual"):S==EReport::Intercept?TEXT("Passive"):TEXT("AIS");
}
}
void FWatch::Log(int Time,const FString& Text)
{
    Journal.Insert(FDateTime::FromUnixTimestamp(Trident::Epoch+Time).ToString(TEXT("%H:%M:%S"))+TEXT("   ")+Text,0);
    if(Journal.Num()>48)Journal.Pop();
}
bool FWatch::Seen(int Id,int Time) const
{
    return Lookout&&Reports.ContainsByPredicate([&](const auto& R){return R.Key==Id&&R.Source==EReport::Sight&&Time-R.Time<15;});
}
void FWatch::Scan(const Trident::Simulation& Sim,const FCivilTraffic& Fleet)
{
    const int T=Sim.Seconds;
    if(LastScan==T||Sim.SeaMode<Trident::Front)return;
    LastScan=T;
    const auto Own=Sim.Nav.Fix;
    const FVector2D Origin(Own.Longitude,Own.Latitude);
    const auto Local=Sim.At(Own,T);
    const bool Ready=Receiver&&Antenna;
    auto Candidates=Fleet.Nearby(Origin,40000);
    Candidates.Sort([&](int A,int B){return Fleet.Trips[Fleet.Active[A].Trip].Id<Fleet.Trips[Fleet.Active[B].Trip].Id;});
    for(int I:Candidates){
        const auto& C=Fleet.Active[I];
        const auto& Trip=Fleet.Trips[C.Trip];
        const int Id=Trip.Id;
        const Trident::Flow To{(C.LL.X-Origin.X)*111320*cos(Origin.Y*PI/180),(C.LL.Y-Origin.Y)*110630};
        const double D=FMath::Max(1.,Trident::Length(To)),Az=Trident::BearingOf(To);
        const double Mast=FMath::Clamp(Trip.LengthM*.11,5.,32.);
        if(D>Horizon(27,Mast))continue;
        FSightPath Path;
        auto A=Local;
        const int Steps=FMath::Max(2,FMath::CeilToInt(D/650.));
        for(int J=1;J<=Steps;J++){
            const auto P=FMath::Lerp(Origin,C.LL,double(J)/Steps);
            const auto B=Sim.At({P.X,P.Y},T);
            Path.Segment(A,B,D/Steps);A=B;
        }
        if(Path.Land||Path.Missing)continue;
        auto Record=[&](EReport Source,double Error,double Quality,const FString& Info){
            auto* R=Reports.FindByPredicate([&](const auto& Row){return Row.Key==Id&&Row.Source==Source;});
            if(!R){
                R=&Reports.AddDefaulted_GetRef();
                R->Number=Next++;R->Key=Id;R->Source=Source;
                Log(T,FString::Printf(TEXT("%s %03d  + %s"),*Channel(Source),R->Number,*Info));
            }else if(T-R->Time>15)Log(T,FString::Printf(TEXT("%s %03d reacquired"),*Channel(Source),R->Number));
            else if(Info!=R->Description)Log(T,FString::Printf(TEXT("Report %03d classification changed"),R->Number));
            else if(Quality+.2<R->Quality)Log(T,FString::Printf(TEXT("Report %03d quality falling"),R->Number));
            R->Description=Info;R->Error=Error;R->Origin=Origin;R->Quality=Quality;R->Time=T;
            R->Bearing=fmod(360+Az+Error*Noise(Id,T,int(Source)),360.);
            R->RangeM=Source==EReport::Intercept?-1:D+(Source==EReport::Beacon?30.:D*(.07+.19*(1-Quality)))*Noise(Id,T,19);
            if(!Selected)Selected=R->Number;
            if(Selected==R->Number&&T%60==0)Log(T,FString::Printf(TEXT("%s %03d bearing %03.0f +/- %.1f deg"),*Channel(Source),R->Number,R->Bearing,Error));
        };
        // Precipitation is already included in optical depth. Spray is local.
        const double Aspect=fabs(sin((Az-C.Course)*PI/180));
        const double Size=FMath::Min(1.,(Trip.BeamM+.65*Trip.LengthM*Aspect)*240/D);
        const double Spray=FMath::Clamp((Local.Values.Hs-1)*.045*Sim.Nav.Speed/9.,0.,.55);
        const double Contrast=exp(-Path.Depth)*(.34+.66*Local.Daylight)*(1-Spray);
        const double Sight=FMath::Clamp(Contrast*sqrt(Size)*1.65,0.,1.);
        if(Lookout&&D<Horizon(18,Mast*.72)&&Sight>.105)
            Record(EReport::Sight,.55+3*(1-Sight),Sight,Sight>.65&&D<6500?Trip.Kind:Sight>.34?TEXT("Vessel silhouette"):TEXT("Unclassified sighting"));
        // Civilian signal families are scenario constructs. No radio range is displayed.
        const bool Compatible=Trip.Kind!=TEXT("Fishing")&&Trip.Kind!=TEXT("Tug");
        if(Ready&&Compatible&&Transmitting(Id,T)){
            const double Motion=FMath::Clamp(Local.Values.Hs*.022,0.,.2);
            const double Q=.86-Motion-(Interference?.35:0);
            Record(EReport::Intercept,3.+Motion*25+(Interference?9:0),Q,TEXT("Navigation pulses"));
        }
        if(AIS&&T%60==0&&(Id%3==0||Id==400000)&&D<Horizon(21,Mast))
            Record(EReport::Beacon,.12,.94,FString::Printf(TEXT("Declared   Sea %03d"),Trip.Hull%1000));
    }
    for(int I=Reports.Num()-1;I>=0;--I){
        const auto& R=Reports[I];
        const int Age=T-R.Time;
        if(Age==15&&R.Source!=EReport::Beacon){
            const FString Why=R.Source==EReport::Sight?(!Lookout?TEXT("lookout off"):Local.Visibility.value_or(0)<1500?TEXT("lost in low visibility"):Local.Daylight<.3?TEXT("sight lost in low light"):TEXT("no visual confirmation")):
                !Receiver?TEXT("receiver off"):!Antenna?TEXT("antenna down"):TEXT("no new signal");
            Log(T,FString::Printf(TEXT("%03d   %s"),R.Number,*Why));
        }
        if(Age==75)Log(T,FString::Printf(TEXT("Report %03d stale"),R.Number));
        if(Age>=300){
            Log(T,FString::Printf(TEXT("Report %03d expired"),R.Number));
            if(Selected==R.Number)Selected=0;
            Reports.RemoveAt(I);
        }
    }
    if(!Selected&&Reports.Num())Selected=Reports[0].Number;
}

static void ArchiveWatch(FArchive& Ar,FWatch& W)
{
    Ar<<W.Next<<W.Selected<<W.LastScan<<W.Receiver<<W.Antenna<<W.Interference<<W.AIS<<W.Lookout;
    int Count=W.Reports.Num();
    Ar<<Count;
    if(Count<0||Count>500){Ar.SetError();return;}
    if(Ar.IsLoading())W.Reports.SetNum(Count);
    for(auto& R:W.Reports){
        uint8 Source=uint8(R.Source);
        Ar<<Source<<R.Number<<R.Key<<R.Time<<R.Origin<<R.Bearing<<R.Error<<R.RangeM<<R.Quality<<R.Description;
        if(Source>2||!FMath::IsFinite(R.Bearing+R.Error+R.RangeM+R.Quality)||R.Origin.ContainsNaN()){Ar.SetError();return;}
        R.Source=EReport(Source);
    }
    Count=W.Journal.Num();Ar<<Count;
    if(Count<0||Count>48){Ar.SetError();return;}
    if(Ar.IsLoading())W.Journal.SetNum(Count);
    for(auto& Line:W.Journal)Ar<<Line;
}
FString FWatch::Encode() const
{
    FWatch Copy=*this;
    TArray<uint8> Data;FMemoryWriter Ar(Data);
    ArchiveWatch(Ar,Copy);
    return FBase64::Encode(Data);
}
bool FWatch::Decode(const FString& Text)
{
    TArray<uint8> Data;
    if(Text.Len()>262144||!FBase64::Decode(Text,Data))return false;
    struct FBoundedReader : FMemoryReader { explicit FBoundedReader(TArray<uint8>& Bytes):FMemoryReader(Bytes){ArMaxSerializeSize=4096;} } Ar(Data);
    ArchiveWatch(Ar,*this);
    return !Ar.IsError()&&Ar.AtEnd();
}
bool FWatch::Verify()
{
    Trident::Sample Clear;
    Clear.Source=Trident::Quality::Authored;Clear.Water=true;Clear.Visibility=40000;
    auto Rain=Clear;Rain.Visibility=200;
    FSightPath Open,Band,Land,Unknown;
    Open.Segment(Clear,Clear,10000);
    Band.Segment(Clear,Rain,5000);Band.Segment(Rain,Clear,5000);
    Rain.Water=false;Land.Segment(Clear,Rain,100);
    Unknown.Segment(Clear,{},100);
    return Open.Depth<1&&Band.Depth>20&&Land.Land&&Unknown.Missing&&Horizon(30,10)>Horizon(10,10);
}
