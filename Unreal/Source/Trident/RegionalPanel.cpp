#include "WorldStudy.h"
#include "Engine/Canvas.h"

void AStudyHUD::DrawRegional(const AStudyPawn* View,float X)
{
    const FLinearColor Cyan(.28,.92,.84),White(.9,.96,1),Gold(1,.72,.23),Panel(.005,.019,.034,.94);
    const auto S=View->ProbeSample();
    const bool Future=!View->Follow&&View->Preview>0;
    const FVector P=Future?FVector(View->PreviewPoint.Longitude,View->PreviewPoint.Latitude,View->Eye.Z):View->Follow?View->ShipLLH:View->Eye;
    const FVector CenterOfView=View->Eye;
    const int Layer=View->Overlay;
    const TCHAR* Labels[]={TEXT("WIND   /   m/s"),TEXT("CURRENT   /   kn"),TEXT("RAIN   /   mm/h"),TEXT("VISIBILITY   /   km")};
    if(!View->Follow){
        const FVector Chart=CenterOfView;
        // Project both endpoints in Cesium so local north follows chart orientation.
        const double Stride=Layer>=2?FMath::Max(.025,P.Z/5300000.):FMath::Max(.04,P.Z/1240000.);
        const double South=8.05+Stride*FMath::Max(0.,floor((Chart.Y-P.Z/100000.-8.05)/Stride));
        const double West=-83.95+Stride*FMath::Max(0.,floor((Chart.X-P.Z/90000.+83.95)/Stride));
        for(double Y=South;Y<20&&Y<Chart.Y+P.Z/100000.;Y+=Stride)
        for(double Lon=West;Lon<-72&&Lon<Chart.X+P.Z/90000.;Lon+=Stride){
            if(fabs(Y-Chart.Y)>P.Z/100000||fabs(Lon-Chart.X)>P.Z/90000)continue;
            const FVector Center=Project(View->WorldPoint({Lon,Y,0}));
            if(Center.X<0||Center.X>Canvas->SizeX||Center.Y<0||Center.Y>Canvas->SizeY)continue;
            if((Center.X<435&&Center.Y<242)||(Center.X>X-20&&Center.Y<388))continue;
            const auto Value=View->Sim->Weather.Query({Lon,Y},S.ValidUtc,View->Sim->SeaMode);
            if(!Value.Valid())continue;
            const auto Flow=Layer==1?*Value.Current:*Value.Wind;
            const double Magnitude=hypot(Flow.East,Flow.North);
            const double Level=Layer==0?Magnitude/25:Layer==1?Magnitude:Layer==2?*Value.Rain/36:1-*Value.Visibility/42000;
            const float Weight=FMath::Clamp(Level,0.,1.);
            const FLinearColor Tint=FMath::Lerp(FLinearColor(.14,.96,.94),FLinearColor(1,.23,.045),Weight);
            const FVector North=Project(View->WorldPoint({Lon,Y+Stride,0}))-Center;
            if(Layer>=2){
                const float Side=FMath::Min(65.,North.Size()*1.01);
                const FLinearColor Cell=Weight<.5?FMath::Lerp(FLinearColor(.04,.38,.87),FLinearColor(.14,.96,.48),Weight*2):
                    FMath::Lerp(FLinearColor(1,.87,.12),FLinearColor(1,.07,.025),Weight*2-1);
                DrawRect(FLinearColor(Cell.R,Cell.G,Cell.B,.04+.74*sqrt(Weight)),Center.X-Side*.5,Center.Y-Side*.5,Side,Side);
                continue;
            }
            if(Magnitude<.03)continue;
            const FVector East=Project(View->WorldPoint({Lon+.01,Y,0}))-Center;
            const FVector Dir=(East.GetSafeNormal2D()*Flow.East+North.GetSafeNormal2D()*Flow.North).GetSafeNormal2D();
            const FVector End=Center+Dir*(7+16*Weight),Side(-Dir.Y,Dir.X,0);
            DrawLine(Center.X,Center.Y,End.X,End.Y,FLinearColor::Black,3.4);
            DrawLine(Center.X,Center.Y,End.X,End.Y,Tint,1.7);
            for(int Sign:{-1,1}){
                const FVector Tip=End-Dir*5+Side*(Sign*3);
                DrawLine(End.X,End.Y,Tip.X,Tip.Y,Tint,2);
            }
        }
        const float U=Canvas->SizeX*.5f,V=Canvas->SizeY*.5f;
        DrawLine(U-12,V,U+12,V,Gold,2); DrawLine(U,V-12,U,V+12,Gold,2);
    }
    DrawRect(Panel,X,18,356,View->Follow?298:350);
    DrawRect(Cyan,X,18,356,2);
    auto Line=[&](float Y,const FString& Text,FLinearColor Color){DrawText(Text,Color,X+16,Y);};
    Line(32,Future?FString::Printf(TEXT("PREVIEW  +%d h    /    SIMULATED"),View->Preview):FString(TEXT("CARIBBEAN    /    SIMULATED")),Cyan);
    Line(54,FDateTime::FromUnixTimestamp(int64(S.ValidUtc)).ToString(TEXT("%Y-%m-%d   %H:%M:%S UTC")),White);
    Line(77,FString::Printf(TEXT("%s    %.3f N    %.3f W"),Future?TEXT("FORECAST FIX"):View->Follow?TEXT("SHIP"):TEXT("CHART CENTER"),P.Y,-P.X),Gold);
    if(S.Valid()){
        const auto& R=S.Values;
        const auto Flow=*S.Current;
        const double Bearing=fmod(360+atan2(Flow.East,Flow.North)*180/PI,360.);
        Line(107,FString::Printf(TEXT("Wind 10 m    %.1f m/s   from %03.0f T    gust %.1f"),R.Wind,R.WindFrom,*S.Gust),White);
        Line(130,FString::Printf(TEXT("Surface flow    %.2f kn    toward %03.0f T"),hypot(Flow.East,Flow.North)*3600/1852,Bearing),Cyan);
        Line(153,FString::Printf(TEXT("Visibility   %.2f km      Rain   %.1f mm/h"),*S.Visibility*.001,*S.Rain),Gold);
        Line(176,FString::Printf(TEXT("Cloud   %.0f%%    Base  %.0f m    %.0f hPa"),100 * *S.Cloud,*S.CloudBase,*S.Pressure/100),White);
        Line(199,FString::Printf(TEXT("Air   %.1f C      RH   %.0f%%      Hs   %.2f m"),*S.Temperature-273.15,100 * *S.Humidity,R.Hs),White);
    }else Line(120,S.Water.has_value()&&!*S.Water?TEXT("Land   /   no marine sample"):TEXT("Outside regional coverage"),Gold);
    Line(228,TEXT("M  Front    F  Fog    J  Dry swell    C  Crosswind"),Cyan);
    Line(251,TEXT("Left / Right   Shift weather by one hour"),White);
    Line(274,TEXT("K  16 h    H  Legacy    P  Hide"),White);
    if(!View->Follow){
        Line(302,FString(TEXT("L  Layer     "))+Labels[Layer],Cyan);
        Line(327,Layer<2?TEXT("Arrows point toward flow    /    Red is faster"):Layer==2?TEXT("Red indicates heavier rain"):TEXT("Red indicates poorer visibility"),Gold);
    }
}
