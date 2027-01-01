#pragma once
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

// Route-distance schematic. Receives no timetable, traffic identities or target position.
class SRouteStrip final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SRouteStrip) {}
        SLATE_ARGUMENT(TArray<double>, Legs)
        SLATE_ARGUMENT(double, Lead)
        SLATE_ARGUMENT(double, Relief)
        SLATE_ARGUMENT(FString, LeadName)
        SLATE_ARGUMENT(FString, ReliefName)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Names[0]=Args._LeadName;Names[1]=Args._ReliefName;Markers=Args._Legs; Posted=Args._Lead; Spare=Args._Relief;
    }
    virtual FVector2D ComputeDesiredSize(float) const override {return {350,108};}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        if(Markers.IsEmpty()||Markers.Last()<=0)return Layer;
        const float Width=G.GetLocalSize().X;
        const FLinearColor Water(.007,.045,.073),Grid(.05,.19,.24),Ink(.67,.86,.93),Teal(.17,.89,.74),Gold(1,.68,.2);
        auto Box=[&](float X,float Y,float W,float H,FLinearColor Color){
            FSlateDrawElement::MakeBox(Out,Layer++,G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(FVector2f(X,Y))),
                FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Color);
        };
        auto Text=[&](float X,float Y,const FString& Word,FLinearColor Color){
            FSlateDrawElement::MakeText(Out,Layer++,G.ToPaintGeometry(FVector2f(Width,24),FSlateLayoutTransform(FVector2f(X,Y))),
                Word,FCoreStyle::GetDefaultFontStyle("Bold",15),ESlateDrawEffect::None,Color);
        };
        const float Start=176,End=Width-46;
        auto At=[&](double M){return float(Start+(End-Start)*M/Markers.Last());};
        Box(0,0,Width,108,Water);
        Text(16,8,TEXT("OFFSHORE"),Ink);
        Text(Start,8,TEXT("East Haven"),Ink);
        Text(End-222,8,FString::Printf(TEXT("Lydon Roads   /   %.1f nm"),Markers.Last()),Ink);
        for(double M:Markers)Box(At(M),35,1,62,Grid);
        for(int I=0;I<2;++I){
            const float Y=50+32*I;
            const float X=At(I?Spare:Posted);
            const auto Color=I?Gold:Teal;
            Text(16,Y-11,Names[I].Left(13),Color);
            Box(Start,Y,End-Start,2,Grid);
            if(X>Start)Box(Start,Y,X-Start,3,Color);
            Box(X-6,Y-5,12,12,Color);
        }
        return Layer;
    }
private:
    TArray<double> Markers;
    FString Names[2];
    double Posted=0,Spare=0;
};
