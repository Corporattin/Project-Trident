#include "WorldStudy.h"
#include "Engine/Canvas.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"

bool AStudyPawn::LoadEnvironment()
{
    Problem=TEXT("Missing or invalid NOAA replay - check Content/Buoy42058.csv");
    TArray<uint8> Data;
    if(!FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("Buoy42058.csv")))||Data.IsEmpty())return false;
    const FSHAHash Digest=FSHA1::HashBuffer(Data.GetData(),Data.Num());
    if(!Digest.ToString().Equals(TEXT("0c01e55da498a27d5839f624aeb4c850dd620b28"),ESearchCase::IgnoreCase))return false;
    Data.Add(0);
    const FString Text=UTF8_TO_TCHAR(reinterpret_cast<const char*>(Data.GetData()));
    TArray<FString> Lines;
    Text.ParseIntoArrayLines(Lines);
    if(Lines.Num()!=240)return false;
    std::array<Trident::Record,240> Rows;
    for(int I=0;I<240;I++){
        TArray<FString> Fields;
        if(Lines[I].ParseIntoArray(Fields,TEXT(","),false)!=5)return false;
        Rows[I]={FCString::Atod(*Fields[0]),FCString::Atod(*Fields[1]),FCString::Atod(*Fields[2]),
                 FCString::Atod(*Fields[3]),FCString::Atod(*Fields[4])};
    }
    if(!Sim->Weather.Install(Rows))return false;
    Problem=TEXT("Missing or invalid Caribbean.mask");
    if(!FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("Caribbean.mask")))||Data.Num()!=64800||
        !FSHA1::HashBuffer(Data.GetData(),Data.Num()).ToString().Equals(TEXT("ed11413cd3868438ef5bc68d1c8ec75462c6360e"),ESearchCase::IgnoreCase))return false;
    Sim->Weather.InstallRegion(Data.GetData());
    Problem.Empty();
    return true;
}

void AStudyPawn::SelectWeather(int Mode,int Elapsed)
{
    Sim->Running=false;
    if(Bridge)Watch.LastScan=-1;
    const bool Init=Sim->SeaMode<Trident::Front||Sim->Seconds==0;
    LastForecast=-1; Preview=0;
    Sim->SeaMode=Mode;
    Sim->Offset=Elapsed-Sim->Seconds;
    if(Mode>=Trident::Front && !Init){
        const auto Air=Sim->At(Sim->Nav.Fix,Sim->Seconds);
        if(Air.Valid()&&Sim->DistanceM()<Track.Last().Z)Sim->Navigate(0);
    }
    if(Elapsed==239*3600)Sim->Fraction=0;
    if(Mode>=Trident::Front && Init)Sim->StartHelm();
    Probe=true;
    Notice=TEXT("Weather set   /   Space to continue");
}

Trident::Sample AStudyPawn::ProbeSample() const
{
    const FVector Point=Follow?ShipLLH:Eye;
    if(!Follow&&Preview&&Sim->SeaMode>=Trident::Front)return Sim->At(PreviewPoint,Sim->Seconds+Preview*3600);
    return Sim->At({Point.X,Point.Y},Sim->Seconds+Sim->Fraction);
}

void AStudyHUD::DrawWeather(const AStudyPawn* View)
{
    const FLinearColor Aqua(.29f,.92f,.82f),Gold(1,.65,.18),Panel(.004f,.018f,.035f,.94f);
    const float X=Canvas->SizeX-374;
    if(!View->Probe){
        DrawRect(Panel,X,18,356,36);
        DrawText(TEXT("M  Regional    P  Probe    B  Buoy    G  Squall"),Aqua,X+15,27);
        return;
    }
    if(View->Sim->SeaMode>=Trident::Front){DrawRegional(View,X);return;}
    const auto Reading=View->ProbeSample();
    const auto& R=Reading.Values;
    const bool Station=Reading.Source==Trident::Quality::Station;
    const bool Legacy=Reading.Source==Trident::Quality::Legacy;
    const bool Tail=Reading.Source==Trident::Quality::Tail;
    const FVector Point=View->Follow?View->ShipLLH:View->Eye;
    if(!View->Follow){
        const float U=Canvas->SizeX*.5f,V=Canvas->SizeY*.5f;
        DrawLine(U-10,V,U+10,V,Gold,2);
        DrawLine(U,V-10,U,V+10,Gold,2);
    }
    DrawRect(Panel,X,18,356,Legacy?154:398);
    DrawRect(Aqua,X,18,356,2);
    auto Line=[&](float Y,const FString& Text,FLinearColor Color){
        DrawText(Text,Color,X+16,Y);
    };
    Line(31,Station?TEXT("NDBC 42058    /    UNIFORM REPLAY"):Legacy?TEXT("LEGACY    /    SEA PRESET"):
        Tail?TEXT("SQUALL    /    AUTHORED DECAY"):TEXT("SQUALL    /    SIMULATED"),Aqua);
    const FString Stamp=FDateTime::FromUnixTimestamp(int64(Reading.ValidUtc)).ToString(TEXT("%Y-%m-%d   %H:%M:%S"));
    Line(55,Stamp+TEXT(" UTC"),FLinearColor::White);
    Line(77,FString::Printf(TEXT("%s    %.3f N    %.3f W"),View->Follow?TEXT("SHIP"):TEXT("CHART CENTER"),Point.Y,-Point.X),Gold);
    if(Legacy){
        Line(105,FString::Printf(TEXT("Hs %.2f m    /    No wind record"),R.Hs),FLinearColor::White);
        Line(137,TEXT("B  Buoy     G  Squall     P  Hide"),Aqua);
        return;
    }
    Line(106,FString::Printf(TEXT("Wind      %.1f m/s    from %03.0f deg T"),R.Wind,R.WindFrom),FLinearColor::White);
    Line(128,FString::Printf(TEXT("Sea        %.2f m Hs    /    %.1f s"),R.Hs,R.Period),FLinearColor::White);
    Line(150,FString::Printf(TEXT("%s from %03.0f deg T"),Station?TEXT("Dominant waves"):TEXT("Wind sea"),R.WaveFrom),FLinearColor::White);
    Line(173,Station?TEXT("Station-height wind   /   Point data"):TEXT("Swell   1.15 m   /   12 s   /   from 115 deg T"),Gold);
    Line(195,TEXT("No current / visibility data   |   Hs drives sea"),Gold);
    Line(219,TEXT("B  Buoy     G  Squall     H  Legacy"),Aqua);
    Line(241,TEXT("Left / Right   Shift replay one hour"),Aqua);
    Line(263,Station?TEXT("K  Reference time     P  Hide"):TEXT("K  Peak wind     P  Hide"),Aqua);
    // Fixed vertical scales allow comparison across both replays. The graph
    // samples the provider directly, never advancing the vessel or the clock.
    const double Span=239.*(Station?3600:360);
    const double Elapsed=Reading.ValidUtc-Trident::Epoch;
    const double Start=Tail?Elapsed-Span:0.;
    Line(288,Station?TEXT("42058   /   20-29 JAN"):Tail?TEXT("PREVIOUS 23h 54m"):TEXT("SQUALL   /   23h 54m"),FLinearColor::White);
    Line(310,TEXT("Wind  0-25 m/s"),Gold);
    DrawText(TEXT("Hs  0-8 m"),Aqua,X+185,310);
    const float Left=X+16;
    DrawRect(FLinearColor(.014,.065,.092),Left,335,324,62);
    DrawLine(Left,366,Left+324,366,FLinearColor(.06,.16,.19));
    float PrevWind=0,PrevSea=0;
    for(int I=0;I<=162;I++){
        const auto Row=View->Sim->Weather.Query({Point.X,Point.Y},Trident::Epoch+Start+Span*I/162,
            View->Sim->SeaMode,Trident::Revision,true).Values;
        const float WindY=397-62*FMath::Clamp(Row.Wind/25.,0.,1.);
        const float WaveY=397-62*FMath::Clamp(Row.Hs/8.,0.,1.);
        const float At=Left+2*I;
        if(I){
            DrawLine(At-2,PrevWind,At,WindY,Gold,1.6);
            DrawLine(At-2,PrevSea,At,WaveY,Aqua,1.6);
        }
        PrevWind=WindY; PrevSea=WaveY;
    }
    const float Marker=Left+324*FMath::Clamp((Elapsed-Start)/Span,0.,1.);
    DrawLine(Marker,332,Marker,400,FLinearColor::White,1.5);
}
