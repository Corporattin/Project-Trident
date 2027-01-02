#include "Crossing.h"
#include "Campaign.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "Misc/Crc.h"

namespace Passage {
FString Voyage::Receipt() const
{
    return FString::Printf(TEXT("PS1|%d|%d|Northlight|%d|%d|%d|%lld|%lld|%lld|%lld|%.9f|%.9f|%.9f|%.9f|%u"),
        Seed,Time,Leg,Until,Mark,Mm,Fuel,Burn,Loaded,Wind,Wave,Current,Visibility,Digest);
}

void Voyage::Advance(int Seconds,int Limit,bool Stop)
{
    if(Seconds<=0||Time>=End)return;
    const int Target=FMath::Min(Time+FMath::Min(Seconds,End-Time),Limit);
    while(Time<Target){
        ++Time;
        const double P=Time*(2*UE_PI/172800.)+Seed*.1;
        Wind=9+5*sin(P)+2*sin(P*.33);
        Wave+=(.21*Wind-Wave)/14400.;
        Current=.4*sin(P*3.9);
        Visibility=19-8*sin(P*.7);
        const int Cost=Until?12:110+int(Wave*6);
        Fuel-=Cost;Burn+=Cost;
        const TCHAR* Event=nullptr;
        if(Until){
            if(Time==Until){
                Loaded+=460000000-Fuel;Fuel=460000000;
                Until=0;++Leg;Mark=0;Mm=0;
                Event=TEXT("released");
            }
        }else{
            Mm=FMath::Min(Length,Mm+int64(8500-120*Wave+1000*(Leg%2?-Current:Current)));
            // 179.9 degrees on the unrolled WGS84 line, within one tick.
            if(!Mark&&Mm>=Length/2-9611000){Mark=1;Event=TEXT("approach");}
            else if(Mark==1&&Mm>=Length/2+9611000){Mark=2;Event=TEXT("clear");}
            else if(Mm==Length){
                Until=Time+10800+(Leg%2?0:7200);
                Event=TEXT("reserved");
            }
        }
        if(Event||Time%86400==0){
            const auto Row=FString(Event?Event:TEXT("daily"))+TEXT("|")+Receipt();
            Digest=FCrc::StrCrc32(*Row,Digest);Events.Add(Row);
            if(Event&&Stop)return;
        }
    }
}

bool Desk::Load(const FString& Folder,int Seed)
{
    Open=false;
    TArray<uint8> Raw;
    Message=TEXT("Restore the matching Seam.csv strategic pack and retry. Time held.");
    if(!FFileHelper::LoadFileToArray(Raw,*(FPaths::ProjectContentDir()/TEXT("Campaigns/Seam.csv")))||Raw.Num()!=110883)return false;
    uint8 Hash[20];FSHA1::HashBuffer(Raw.GetData(),Raw.Num(),Hash);
    if(BytesToHex(Hash,20)!=TEXT("C5AD3CA593D92ABA87A6397093C06CF114C7D85D"))return false;
    Raw.Add(0);TArray<FString> Rows;
    FString(UTF8_TO_TCHAR(reinterpret_cast<const char*>(Raw.GetData()))).ParseIntoArrayLines(Rows);
    if(Rows.Num()!=2001)return false;
    Route.Reset();
    for(auto& Row:Rows){
        TArray<FString> C;Row.ParseIntoArray(C,TEXT(","));
        if(C.Num()!=5||FCString::Atoi(*C[4])>=-100)return false;
        Route.Emplace(FCString::Atod(*C[1]),FCString::Atod(*C[2]),FCString::Atod(*C[3]));
    }
    Path=Folder/TEXT("Northlight.ps1save");
    Prior=Wake::Read(Path);
    Ship=Voyage();Ship.Seed=Seed;
    if(IFileManager::Get().FileExists(*Path)){
        Message=TEXT("Passage checkpoint incompatible. Restore the original file or seed.");
        TArray<FString> Parts;Prior.ParseIntoArray(Parts,TEXT("|"));
        if(Parts.Num()!=16)return false;
        int Elapsed=0;
        if(!LexTryParseString(Elapsed,*Parts[2])||Elapsed<0||Elapsed>Voyage::End)return false;
        Ship.Advance(Elapsed);
        if(Ship.Receipt()!=Prior)return false;
    }
    Open=true;Message=TEXT("Paused. Each jump saves. East station occupied for two hours on arrival.");
    return true;
}
FVector Desk::Position() const
{
    const double F=2000.*Ship.Mm/Voyage::Length;
    const double K=Ship.Leg%2?2000-F:F;
    const int I=FMath::Clamp(int(K),0,1999);
    auto Point=FMath::Lerp(Route[I],Route[I+1],K-I);
    if(Point.X>=180)Point.X-=360;
    if(Ship.Leg%2)Point.Z+=180;
    return Point;
}
void Desk::Jump(bool Hour)
{
    if(Ship.Time==Voyage::End){Message=TEXT("End of synthetic coverage. Clock held.");return;}
    Voyage Next=Ship;Next.Advance(Hour?3600:Voyage::End,Voyage::End,!Hour);
    const auto Data=Next.Receipt(),Tmp=Path+TEXT(".pending");
    auto& Files=IFileManager::Get();
    if(Files.FileExists(*Path)!=!Prior.IsEmpty()||Wake::Read(Path)!=Prior||
        !Files.MakeDirectory(*FPaths::GetPath(Path),true)||
        !FFileHelper::SaveStringToFile(Data,*Tmp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
        ||Wake::Read(Tmp)!=Data||!Files.Move(*Path,*Tmp,true,false,false,true)||Wake::Read(Path)!=Data){
        Message=TEXT("Storage unavailable or changed. Time held. Reopen the exercise.");return;
    }
    Ship=MoveTemp(Next);Prior=Data;
    Message=Ship.Until?TEXT("Berth booked. Fuel transferred only at release."):TEXT("Saved. Exercise paused.");
}

bool Desk::Verify() const
{
    Desk Test=*this;
    Test.Ship=Voyage();
    Test.Ship.Seed=Ship.Seed;
    for(int Leg=0;Leg<2;++Leg){
        Test.Ship.Advance(Voyage::End,Voyage::End,true);
        const auto A=Test.Position();
        Test.Ship.Advance(Voyage::End,Voyage::End,true);
        const auto B=Test.Position();
        const double East=Leg?-1.:1.;
        if(FMath::Abs(A.X*East-179.9)>.0001||FMath::Abs(B.X*East+179.9)>.0001||
            FMath::Abs(A.Y-B.Y)>.0001||FMath::Abs(A.Z-B.Z)>.2)return false;
        Test.Ship.Advance(Voyage::End,Voyage::End,true);
        const int Release=Test.Ship.Until;
        const auto Loaded=Test.Ship.Loaded;
        Test.Ship.Advance(Release-Test.Ship.Time-1);
        if(Test.Ship.Loaded!=Loaded||Release<=0)return false;
        Test.Ship.Advance(1);
        if(Test.Ship.Loaded<=Loaded||Test.Ship.Leg!=Leg+1||Test.Ship.Until)return false;
    }
    Voyage Reference;
    for(int Batch:{1,60,7200}){
        const double Start=FPlatformTime::Seconds();
        Voyage V;V.Seed=Ship.Seed;
        while(V.Time<Voyage::End)V.Advance(Batch);
        UE_LOG(LogTemp,Display,TEXT("PASSAGE batch=%d wall=%.6f events=%d %s"),Batch,FPlatformTime::Seconds()-Start,V.Events.Num(),*V.Receipt());
        if(Batch==1)Reference=V;
        if(V.Leg<8||V.Fuel!=460000000+V.Loaded-V.Burn||V.Events!=Reference.Events||V.Receipt()!=Reference.Receipt())return false;
    }
    Voyage Gap;Gap.Seed=Ship.Seed;Gap.Advance(7200,7199);
    const auto Before=Gap.Receipt();Gap.Advance(1,7199);
    if(Gap.Time!=7199||Gap.Receipt()!=Before)return false;
    Gap.Advance(Voyage::End);Gap.Advance(1);
    return Gap.Receipt()==Reference.Receipt();
}
}
