#pragma once
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

// Unrolled longitude keeps the two halves of the chart adjacent.
// Vertical magnification reveals the great-circle curvature on this narrow strip.
class SPassageChart final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SPassageChart) {}
        SLATE_ARGUMENT(TArray<FVector2D>, Track)
        SLATE_ARGUMENT(FVector2D, Vessel)
        SLATE_ARGUMENT(bool, West)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Points=Args._Track; Ship=Args._Vessel; West=Args._West;
    }
    virtual FVector2D ComputeDesiredSize(float) const override {return {480,144};}
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,
        FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle&,bool) const override
    {
        const float Width=G.GetLocalSize().X;
        if(Width<360||Points.Num()<3)return Layer;
        const auto Brush=FCoreStyle::Get().GetBrush("WhiteBrush");
        auto Box=[&](float X,float Y,float W,float H,FLinearColor Tint){
            FSlateDrawElement::MakeBox(Out,Layer++,G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(FVector2f(X,Y))),
                Brush,ESlateDrawEffect::None,Tint);
        };
        auto Text=[&](float X,float Y,const TCHAR* Word){
            FSlateDrawElement::MakeText(Out,Layer++,G.ToPaintGeometry(FVector2f(170,22),FSlateLayoutTransform(FVector2f(X,Y))),
                Word,FCoreStyle::GetDefaultFontStyle("Bold",14),ESlateDrawEffect::None,FLinearColor(.69,.88,.96));
        };
        auto Map=[&](const FVector2D& P){
            return FVector2f(float(35+(Width-70)*(P.X-170)/20),float(102-(P.Y-30)*154));
        };
        Box(0,0,Width/2,144,{.009,.063,.096});
        Box(Width/2,0,Width/2,144,{.012,.047,.084});
        for(int J=0;J<=10;++J)Box(35+(Width-70)*J/10,34,1,80,{.042,.15,.19});
        for(int J=0;J<=2;++J)Box(35,102-J*30.8f,Width-70,1,{.042,.15,.19});
        Box(Width/2-1,28,2,88,{.53,.72,.79});
        Text(15,6,TEXT("170 E"));Text(Width/2-53,6,TEXT("Date line"));Text(Width-81,6,TEXT("170 W"));
        Text(15,117,TEXT("West station"));Text(Width-141,117,TEXT("East station"));
        for(int Side=0;Side<2;++Side){
            TArray<FVector2f> Line;
            for(int I=Side*(Points.Num()-1)/2;I<=(Side+1)*(Points.Num()-1)/2;++I)Line.Add(Map(Points[I]));
            FSlateDrawElement::MakeLines(Out,Layer++,G.ToPaintGeometry(),Line,ESlateDrawEffect::None,{.12,.8,.73},true,3);
        }
        const FVector2f P=Map(Ship);
        const float Sign=West?-1:1;
        const TArray<FVector2f> Arrow={P+FVector2f(-10*Sign,-8),P+FVector2f(11*Sign,0),P+FVector2f(-10*Sign,8)};
        Box(P.X-5,P.Y-5,10,10,{.008,.021,.032});
        FSlateDrawElement::MakeLines(Out,Layer++,G.ToPaintGeometry(),Arrow,ESlateDrawEffect::None,{1,.67,.18},true,5);
        return Layer;
    }
private:
    TArray<FVector2D> Points;
    FVector2D Ship;
    bool West=false;
};
