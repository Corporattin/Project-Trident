#include "WorldStudy.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"

void AStudyPawn::LoadPacific()
{
    const double Start=FPlatformTime::Seconds();
    TArray<uint8> Picture;
    Theatre.Error=Theatre.Data.Install(FPaths::ProjectContentDir()/TEXT("Campaigns"),Picture);
    if(!Theatre.Error.IsEmpty())return;
    Relief=FImageUtils::ImportBufferAsTexture2D(Picture);
    if(!Relief){Theatre.Error=TEXT("Restore the Orra relief texture.");return;}
    Theatre.Select(1);
    UE_LOG(LogTemp,Display,TEXT("ORRA pack ready %d tracks %.1f ms"),Theatre.Data.Voyages.Num(),1000*(FPlatformTime::Seconds()-Start));
}

void AStudyHUD::DrawPacific(const AStudyPawn* View)
{
    const auto& Z=View->Theatre;
    const auto& D=Z.Data;
    const auto& V=D.Voyages[Z.Selected];
    const auto& L=D.Lanes[V.Route];
    const auto P=Z.Focus();
    const double S=FMath::Min(Canvas->SizeX/1260.,Canvas->SizeY/800.);
    const float X=(Canvas->SizeX-S*1260)*.5,Y=(Canvas->SizeY-S*800)*.5;
    const FLinearColor Ink(.004,.013,.023),Paper(1,1,1),Mint(.18,.96,.81),Gold(1,.7,.16);
    const FLinearColor Faint=View->Command.High?Paper:FLinearColor(.54,.7,.8);
    auto Box=[&](double A,double B,double W,double H,FLinearColor C){DrawRect(C,X+A*S,Y+B*S,W*S,H*S);};
    auto Label=[&](double A,double B,const FString& Text,FLinearColor C,double Size=1.12){
        DrawText(Text,C,X+A*S,Y+B*S,nullptr,S*Size);
    };
    auto Line=[&](FVector2D A,FVector2D B,FLinearColor C,double Size=1){
        DrawLine(X+A.X*S,Y+A.Y*S,X+B.X*S,Y+B.Y*S,C,S*Size);
    };
    auto Screen=[&](FVector2D Q){return FVector2D(385+(Q.X-Z.Center.X)*240*Z.Zoom,399-(Q.Y-Z.Center.Y)*283.2*Z.Zoom);};
    auto Inside=[](FVector2D Q){return Q.X>36&&Q.X<734&&Q.Y>55&&Q.Y<742;};
    if(Z.Local){
        Box(22,24,570,79,FLinearColor(.003,.014,.024,.94));
        Label(40,36,FString::Printf(TEXT("ORRA    /    %s    /    %s    /    %s"),*L.Kind.ToUpper(),*L.Destination,Z.Running?TEXT("1x"):TEXT("PAUSED")),Mint,1.16);
        Label(40,71,FString::Printf(TEXT("%.4f N   %.4f E     Waves %.2f m     Current %.2f kn"),P.Y,P.X,View->Hs,Trident::Length(View->LocalHelm.Set)*1.94384),Paper);
        Box(22,734,1212,48,Ink);
        Label(38,748,View->Command.Persistent?TEXT("Enter   Chart     Campaign time locked     Tab   Ship     H   Approach     P   Port     Arrows   Orbit     Q / E   Zoom     F8   Steady"):TEXT("Enter  Chart     Space  Pause / run     Tab  Ship     H  Approach   P  Port   Arrows  Orbit     Q / E  Zoom     F8  Steady     X  Bridge"),Paper);
        return;
    }
    DrawRect(Ink,0,0,Canvas->SizeX,Canvas->SizeY);
    DrawTexture(View->Relief,X+25*S,Y+45*S,720*S,708*S,
        (Z.Center.X-152.5)/3-.5/Z.Zoom,(33.25-Z.Center.Y)/2.5-.5/Z.Zoom,1/Z.Zoom,1/Z.Zoom,Paper,BLEND_Opaque);
    const FLinearColor Grid(.46,.9,1,.16);
    for(int J=1;J<12;++J){
        const double A=Screen({152.5+J*.25,32}).X,B=Screen({154,30.75+J*.25}).Y;
        if(A>26&&A<744)Box(A,45,1,708,Grid);
        if(B>46&&B<752)Box(25,B,720,1,Grid);
    }
    auto Arrow=[&](FVector2D A,FVector2D Dir,double Len,FLinearColor C,double Weight){
        const FVector2D B=A+Dir*Len,Side(-Dir.Y,Dir.X);
        Line(A,B,C,Weight);Line(B,B-Dir*5+Side*3,C,Weight);Line(B,B-Dir*5-Side*3,C,Weight);
    };
    if(Z.Air){
        for(int J=0;J<15;J++)for(int I=0;I<15;I++){
            const FVector2D Q(48+I*48,68+J*47);
            Pacific::Weather W;
            const auto Geo=Z.Center+FVector2D((Q.X-385)/240,(399-Q.Y)/283.2)/Z.Zoom;
            if(!D.At(Geo,Z.Hour,W))continue;
            const int Cell=int((33.25-Geo.Y)*480)*1440+int((Geo.X-152.5)*480);
            if(D.Elevation[Cell]>=0)continue;
            const FVector2D Dir=FVector2D(W.Wind.X,-W.Wind.Y).GetSafeNormal();
            const double Len=5+1.45*W.Wind.Size();
            Arrow(Q-Dir*Len*.5,Dir,Len,W.Hs>3?Gold:Paper,1.25);
        }
    }
    // Clip each route leg against the map rectangle so panning cannot paint over instruments.
    auto Leg=[&](FVector2D A,FVector2D B,FLinearColor C,double Weight){
        double Low=0,High=1;
        for(int Axis=0;Axis<2;Axis++){
            const double U=Axis?45:25,H=Axis?753:745,Delta=B[Axis]-A[Axis];
            if(FMath::Abs(Delta)<1.e-7){if(A[Axis]<U||A[Axis]>H)return;continue;}
            double M=(U-A[Axis])/Delta,N=(H-A[Axis])/Delta;
            if(M>N)Swap(M,N);
            Low=FMath::Max(Low,M);High=FMath::Min(High,N);
        }
        if(Low<High)Line(A+(B-A)*Low,A+(B-A)*High,C,Weight);
    };
    for(int K=0;K<=D.Lanes.Num();K++){
        const bool Chosen=K==D.Lanes.Num();
        if(!Chosen&&(!Z.Routes||K==V.Route))continue;
        const auto& Path=Chosen?L:D.Lanes[K];
        for(int J=1;J<Path.Fix.Num();J++)
            Leg(Screen(Path.Fix[J-1]),Screen(Path.Fix[J]),Chosen?Gold:FLinearColor(.05,.43,.6),Chosen?2:1);
    }
    auto Place=[&](double A,double B,const FString& Name){
        const auto Q=Screen({A,B});
        if(Inside(Q)&&Q.X>106&&Q.X<665&&Q.Y<707){
            Box(Q.X-57,Q.Y-12,114,25,FLinearColor(.002,.01,.018,.8));
            Label(Q.X-43,Q.Y-9,Name,Paper,1.03);
        }
    };
    Place(154.12,32.52,TEXT("V E Y R A"));
    Place(153.77,31.58,TEXT("L Y D O N"));
    Place(154.64,31.76,TEXT("East Haven"));
    Place(153.16,32.24,TEXT("Cape Sora"));
    for(const auto& Route:D.Lanes){
        if(Route.Service<=0)continue;
        const auto Q=Screen(Route.Fix.Last());
        if(!Inside(Q))continue;
        Box(Q.X-5,Q.Y-5,10,10,Paper);Box(Q.X-3,Q.Y-3,6,6,Ink);
    }
    int Active=0;
    for(int I=0;I<D.Voyages.Num();++I){
        const auto& Trip=D.Voyages[I];
        if(!Trip.Active(Z.Hour))continue;
        ++Active;
        FVector2D Dir;
        const auto Q=Screen(Trip.Position(Z.Hour,Dir));
        if(!Inside(Q)||I==Z.Selected)continue;
        const auto U=FVector2D(Dir.X,-1.18*Dir.Y).GetSafeNormal();
        if(Z.Hour>=Trip.Times.Last())Box(Q.X-3,Q.Y-3,6,6,Paper);
        else{
            Line(Q-U*8,Q+U*6,Ink,5);
            Arrow(Q-U*6,U,12,Mint,2);
        }
    }
    const auto Dot=Screen(P);
    if(Inside(Dot)){
        for(int J=0;J<24;J++){
            const double A=J*PI/12,B=(J+1)*PI/12;
            Line(Dot+FVector2D(cos(A),sin(A))*10,Dot+FVector2D(cos(B),sin(B))*10,Gold,2);
        }
        Box(Dot.X-3,Dot.Y-3,6,6,Paper);
    }
    const double NM=Z.Zoom>2?5:20;
    Box(36,702,141,42,Ink);Box(46,731,NM*240*Z.Zoom/51,2,Paper);
    Label(46,708,FString::Printf(TEXT("%.0f NM    /    N up"),NM),Paper,1);
    Label(25,12,TEXT("TRIDENT     /     NORTHWEST PACIFIC                                      ORRA    01     /     OFFSHORE"),Mint);
    auto UTC=[](double Hour){return (FDateTime(2017,10,6)+FTimespan::FromSeconds(FMath::RoundToInt(Hour*3600))).ToString(TEXT("%d Oct   %H:%M"));};
    Label(774,13,UTC(Z.Hour)+TEXT(" UTC"),Paper,1.23);
    Label(1050,13,Z.Hour>=96?TEXT("END OF SURVEY"):Z.Running?FString::Printf(TEXT("%.2g h / sec"),Z.Rate):TEXT("PAUSED"),Gold);
    Box(769,45,469,706,FLinearColor(.008,.029,.045));
    Label(792,64,TEXT("THE LONG WAKE    /    FICTIONAL THEATRE"),Mint,1);
    Label(792,95,TEXT("Orra archipelago"),Paper,2.05);
    Label(792,146,FString::Printf(TEXT("%d active voyages     /     %d routes     /     %.1fx"),Active,D.Lanes.Num(),Z.Zoom),Faint);
    Box(792,181,420,1,Mint);
    Label(792,201,FString::Printf(TEXT("VOYAGE  %d      /      %s"),V.Id,*L.Kind.ToUpper()),Gold);
    Label(792,239,L.Destination,Paper,1.63);
    FVector2D Bearing;
    const auto Next=V.Position(Z.Hour+.001,Bearing);
    const double Knots=FVector2D((Next.X-P.X)*60.1*cos(P.Y*PI/180),(Next.Y-P.Y)*59.88).Size()*1000;
    Label(1087,244,FString::Printf(TEXT("%.1f kn"),Knots),Mint,1.14);
    Label(792,285,FString::Printf(TEXT("%.4f N     %.4f E     /     %.0f m draft"),P.Y,P.X,L.Draft),Faint);
    const bool Sailing=Z.Hour<V.Times.Last();
    Label(792,319,Sailing?TEXT("Arrival"):Z.Hour<V.Dock?TEXT("Queued until"):TEXT("Service ends"),Faint);
    Label(963,319,UTC(Sailing?V.Times.Last():Z.Hour<V.Dock?V.Dock:V.Free)+TEXT(" UTC"),Paper);
    Pacific::Weather W;
    D.Coastal(P,Z.Hour,W);
    const double From=FMath::Fmod(540.+FMath::RadiansToDegrees(atan2(W.Wind.X,W.Wind.Y)),360.);
    Box(792,363,420,1,Mint);
    Label(792,383,FString::Printf(TEXT("COASTAL    /    %.2f kn set    /    %.0f m deep"),W.Current.Size()*1.94384,-D.Height(P)),Mint,1.06);
    Label(792,422,FString::Printf(TEXT("%.1f kn"),W.Wind.Size()*1.94384),Paper,1.7);
    Label(1008,422,FString::Printf(TEXT("%.2f m"),W.Hs),Paper,1.7);
    Label(792,462,FString::Printf(TEXT("Wind from %03.0f deg"),From),Faint);
    Label(1008,462,FString::Printf(TEXT("Waves    /    %.1f s"),W.Period),Faint);
    Label(792,504,FString::Printf(TEXT("%.0f hPa       %.1f mm/h       %.0f%% cloud"),W.Pressure,W.Rain,W.Cloud),Paper);
    Label(792,545,Z.Air?TEXT("Wind flow    /    Gold above 3 m wave height"):FString::Printf(TEXT("Slot delay  %.0f min    /    Squares mark service"),V.Delay*60),Gold,1.02);
    Box(792,587,420,1,Mint);
    Label(792,606,View->Command.Persistent?TEXT("Clock locked    /    M   Return to command"):TEXT("Space   Run / pause      T   Rate      R   Reset"),Paper);
    Label(792,640,TEXT("Tab / click   Select       V   Follow       W   Wind"),Paper);
    Label(792,674,View->Command.Persistent?TEXT("Up / down   Zoom"):TEXT("Up / down   Zoom       Left / right   1 hour"),Paper);
    Label(792,708,TEXT("Enter   3D      L   Routes      F7   Contrast      M   Return"),Paper);
    Label(25,768,TEXT("Simulated routes and depths    /    No harbor entry                     Weather and waves    Copernicus C3S via Open-Meteo"),Faint,1);
}
