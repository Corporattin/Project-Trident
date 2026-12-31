#include "WorldStudy.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"
void DrawDroneStudy(UCanvas*,const FDroneCard&,FVector2D,double,double);

void AStudyHUD::DrawWatch(AStudyPawn* View)
{
    const auto& W=View->Watch;
    const auto& Sim=*View->Sim;
    const int Now=Sim.Seconds,Desk=View->Desk;
    const auto& Nav=Sim.Nav;
    const auto Weather=Sim.At(Nav.Fix,Now);
    const float S=FMath::Min(Canvas->SizeX/1200.f,Canvas->SizeY/750.f);
    const float Width=Canvas->SizeX/S,Height=Canvas->SizeY/S;
    const float Dock=Width-325;
    const FLinearColor Base(.006,.012,.022,.978),Plate(.015,.032,.049,.98),Edge(.055,.108,.137),
        Paper(.88,.93,.91),Muted(.42,.57,.63),Sea(.1,.87,.69),Amber(1,.59,.19),Pink(1,.29,.24),Black(.004,.009,.015);
    auto Box=[&](float X,float Y,float L,float H,FLinearColor C){DrawRect(C,X*S,Y*S,L*S,H*S);};
    auto Label=[&](float X,float Y,const FString& Text,FLinearColor C=FLinearColor::White,float Size=1.f){
        DrawText(Text,C,X*S,Y*S,nullptr,Size*S);
    };
    auto Line=[&](float X,float Y,float U,float V,FLinearColor C,float Weight=1.f){DrawLine(X*S,Y*S,U*S,V*S,C,Weight*S);};
    View->Buttons.Reset();
    float MX=-1,MY=-1;
    if(auto* PC=View->GetWorld()->GetFirstPlayerController())PC->GetMousePosition(MX,MY);
    auto Area=[&](float X,float Y,float L,float H,int Code){View->Buttons.Add({{X*S,Y*S},{(X+L)*S,(Y+H)*S},Code});};
    auto Button=[&](float X,float Y,float L,const FString& Text,int Code,bool On=false){
        const bool Hover=MX>=X*S&&MY>=Y*S&&MX<(X+L)*S&&MY<(Y+29)*S;
        Box(X,Y,L,29,On?Sea:Hover?Edge:Plate);Label(X+10,Y+5,Text,On?Black:Paper,.95);
        Area(X,Y,L,29,Code);
    };
    auto Stamp=[](int T){return FDateTime::FromUnixTimestamp(Trident::Epoch+T).ToString(TEXT("%H:%M:%S"));};
    auto Kind=[](EReport Type){return Type==EReport::Sight?TEXT("VIS"):Type==EReport::Intercept?TEXT("ESM"):TEXT("AIS");};
    auto Ink=[&](const auto& R){return R.Stale(Now)?Muted:R.Source==EReport::Sight?Sea:R.Source==EReport::Beacon?FLinearColor(.47,.68,1):Amber;};
    const auto* Pick=W.Reports.FindByPredicate([&](const auto& R){return R.Number==W.Selected;});
    if(!View->Follow&&Desk<2){
        Box(0,0,Width,Height,FLinearColor(.002,.014,.028,.41));
        auto Chart=[&](Trident::GeoPoint P){
            const auto Pos=Project(View->WorldPoint({P.Longitude,P.Latitude,0}));
            return FVector2D(Pos.X/S,Pos.Y/S);
        };
        auto Ray=[&](Trident::GeoPoint P,double Az,double M){return Chart(Trident::Move(P,Trident::AxisOf(Az)*M));};
        auto Stroke=[&](FVector2D A,FVector2D B,FLinearColor C,float Thickness=1.f){Line(A.X,A.Y,B.X,B.Y,C,Thickness);};
        const auto Center=Chart(Nav.Fix);
        for(int Ring:{2,5,10,20}){
            const double Radius=(Ray(Nav.Fix,90,Ring*1852)-Center).Size();
            if(Radius<40||Radius>Width)continue;
            for(int A=0;A<360;A+=4)Stroke(Ray(Nav.Fix,A,Ring*1852),Ray(Nav.Fix,A+3,Ring*1852),FLinearColor(.51,.79,.83,.45));
            const auto At=Ray(Nav.Fix,305,Ring*1852);
            Box(At.X-6,At.Y-2,49,19,Plate);Label(At.X,At.Y,FString::Printf(TEXT("%d NM"),Ring),Paper,.8);
        }
        for(int A=0;A<360;A+=10)Stroke(Ray(Nav.Fix,A,8990),Ray(Nav.Fix,A,9260),FLinearColor(.79,.83,.74,.82));
        for(int I=1;I<View->Track.Num();I+=40){
            const auto& A=View->Track[I-1];const auto& B=View->Track[FMath::Min(I+39,View->Track.Num()-1)];
            const auto X=Chart({A.X,A.Y}),Y=Chart({B.X,B.Y});
            if(FMath::Abs(X.X)<Width*3&&FMath::Abs(X.Y)<Height*3)Stroke(X,Y,FLinearColor(.97,.89,.72,.6),1.4);
        }
        struct FLabelAnchor {FVector2D Pt;const FObservation* Report;};
        TArray<FLabelAnchor> Labels;
        for(const auto& R:W.Reports){
            const bool Selected=R.Number==W.Selected;
            const Trident::GeoPoint Fix{R.Origin.X,R.Origin.Y};
            auto C=Ink(R);
            C.A=Selected?1:.76;
            const double Angle=R.Spread(Now);
            const bool BearingOnly=R.Source==EReport::Intercept;
            const double Max=BearingOnly?View->Eye.Z*2:R.RangeM+R.Radius(Now);
            const double Min=BearingOnly?0:FMath::Max(0.,R.RangeM-R.Radius(Now));
            for(int Side:{-1,1}){
                const double A=R.Bearing+Side*Angle;
                Stroke(Ray(Fix,A,Min),Ray(Fix,A,Max),C,Selected?1.8:1.);
            }
            if(Selected){
                // Thin crossbars leave overlapping observations visible.
                for(int I=1;I<24;I++){
                    const double M=FMath::Lerp(Min,Max,I/24.);
                    if(!BearingOnly&&I%4)continue;
                    for(int J=-4;J<4;J++)
                        Stroke(Ray(Fix,R.Bearing+Angle*J/4,M),Ray(Fix,R.Bearing+Angle*(J+1)/4,M),C*.65);
                }
            }
            if(!BearingOnly)for(double M:{Min,Max})for(int I=-8;I<8;I++)
                Stroke(Ray(Fix,R.Bearing+Angle*I/8,M),Ray(Fix,R.Bearing+Angle*(I+1)/8,M),C);
            const auto Pt=Ray(Fix,R.Bearing,BearingOnly?View->Eye.Z*.225:R.RangeM);
            if(Pt.X<5||Pt.X>Dock-12||Pt.Y<72||Pt.Y>Height-90)continue;
            if(!BearingOnly){
                Box(Pt.X-5,Pt.Y-5,10,10,Black);Box(Pt.X-3,Pt.Y-3,6,6,C);
            }
            Labels.Add({Pt,&R});
        }
        Labels.Sort([](const auto& A,const auto& B){return A.Pt.Y<B.Pt.Y;});
        TArray<FVector2D> Positions;
        for(const auto& Tag:Labels){
            const auto& R=*Tag.Report;
            const bool Chosen=R.Number==W.Selected;
            const auto Color=Ink(R);
            const float TagX=FMath::Clamp(float(Tag.Pt.X+18),5.f,Dock-84);
            float TagY=Tag.Pt.Y-11;
            for(const auto& Other:Positions)
                if(fabs(Other.X-TagX)<75&&fabs(Other.Y-TagY)<25)TagY=Other.Y+25;
            if(TagY>Height-111)continue;
            Positions.Add({TagX,TagY});
            Line(Tag.Pt.X,Tag.Pt.Y,TagX,TagY+11,Color);
            Box(TagX,TagY,68,22,Chosen?Color:Base);
            Label(TagX+6,TagY+3,FString::Printf(TEXT("%s %03d"),Kind(R.Source),R.Number),Chosen?Black:Color,.87);
            Area(TagX,TagY,68,23,1000+R.Number);
            Area(Tag.Pt.X-6,Tag.Pt.Y-6,12,12,1000+R.Number);
        }
        const auto Heading=Ray(Nav.Fix,Nav.Heading,1000);
        const auto D=(Heading-Center).GetSafeNormal();
        const FVector2D Side(-D.Y,D.X);
        Stroke(Center,Center+D*57,Paper,1.7);
        for(double K:{-1.,1.}){
            const auto Tail=Center-D*11+Side*K*7;
            Stroke(Center+D*13,Tail,Paper,3);Stroke(Tail,Center-D*6,Paper,2);
        }
        Box(Center.X-42,Center.Y-38,84,20,Plate);Label(Center.X-35,Center.Y-36,TEXT("MERIDIAN"),Paper,.87);
        Label(23,85,TEXT("N   /   TRUE"),Paper,.86);
        Line(32,114,32,162,Paper,2);Line(26,126,32,114,Paper,2);Line(38,126,32,114,Paper,2);
    }
    if(Desk==3){
        Button(426,18,145,TEXT("F1   Return to watch"),1);
        return;
    }
    Box(0,0,Width,66,Base);Box(0,65,Width,1,Edge);
    for(int I=0;I<3;I++)Line(20+I*7,18+I*5,29+I*7,43-I*3,Sea,3);
    Label(58,13,TEXT("TRIDENT"),Paper,1.35);Label(59,38,TEXT("WATCH  /  01"),Sea,.76);
    const TCHAR* Tabs[]={TEXT("F1   Contacts"),TEXT("F2   Log"),TEXT("F3   Uncrewed"),TEXT("F4   Instruments")};
    for(int I=0;I<4;I++)Button(190+I*127,18,120,Tabs[I],I+1,Desk==I);
    Label(Width-441,15,Stamp(Now)+TEXT("  VOY"),Paper,1.05);
    Label(Width-440,37,Sim.Running?TEXT("UNDERWAY"):TEXT("PAUSED"),Sim.Running?Sea:Amber,.78);
    Button(Width-300,18,91,Sim.Running?TEXT("Pause"):TEXT("Resume"),5);
    Button(Width-201,18,80,FString::Printf(TEXT("%dx   +"),Trident::Rates[Sim.Rate]),6);
    Button(Width-113,18,94,View->Follow?TEXT("V   Chart"):TEXT("V   Ship"),7);
    const float Bottom=Height-82;
    if(Desk==2){
        Box(0,66,Width,Bottom-66,Base);
        const auto& D=View->Drones[View->Drone];
        Box(20,89,260,Bottom-108,Plate);
        Label(38,105,TEXT("DESIGN LIBRARY"),Muted,.88);
        Label(38,128,TEXT("Uncrewed systems"),Paper,1.26);
        const TCHAR* Families[]={TEXT("UAV"),TEXT("USV"),TEXT("UUV")};
        for(int J=0;J<3;J++)Button(35+J*78,178,72,Families[J],100+8*J,View->Drone/8==J);
        for(int J=0;J<8;J++){
            const int Id=View->Drone/8*8+J;
            const float Y=226+J*44;
            if(Id==View->Drone)Box(35,Y,230,38,Edge);
            Label(47,Y+8,FString::Printf(TEXT("%02d"),Id+1),Sea,.82);
            Label(82,Y+6,View->Drones[Id].Name,Paper,1.06);Area(35,Y,230,38,100+Id);
        }
        Label(36,Bottom-62,TEXT("PgUp / PgDn    Browse all 24"),Muted,.87);
        const float Left=300,L=Width-632,MidY=(Bottom+70)*.5;
        Box(Left,89,L,Bottom-108,FLinearColor(.012,.035,.052));
        for(int I=-6;I<=6;I++){
            Line(Left+L*.5+I*L/14,106,Left+L*.5+I*L/14,Bottom-35,FLinearColor(.04,.09,.11));
            Line(Left+12,MidY+I*36,Left+L-12,MidY+I*36,FLinearColor(.04,.09,.11));
        }
        Label(Left+24,113,D.Family+TEXT("    /    ")+D.Shape.ToUpper(),Sea,.94);
        Label(Left+24,140,D.Name,Paper,1.7);
        DrawDroneStudy(Canvas,D,FVector2D(Left+L*.5,MidY+14)*S,FMath::Min(L-44,600.f)*S,View->Turntable);
        Button(Left+20,Bottom-70,116,TEXT("Rotate   +35"),18);
        Label(Left+L-204,Bottom-65,TEXT("3D STUDY    /    FIT TO VIEW"),Muted,.8);
        const float X=Width-290;
        Label(X,116,TEXT("ROLE & HANDLING"),Sea,.88);
        Label(X,145,D.Job,Paper,1.26);
        const FString Keys[]={TEXT("Payload"),TEXT("Recovery"),TEXT("Power"),TEXT("Length"),TEXT("Width / span"),TEXT("Endurance"),TEXT("Cruise"),TEXT("Storage")};
        const FString Values[]={D.Sensor,D.Handling,D.Energy,FString::Printf(TEXT("%.2f m"),D.Length),FString::Printf(TEXT("%.2f m"),D.Width),
            FString::Printf(TEXT("%.1f h"),D.Hours),FString::Printf(TEXT("%.1f kn"),D.Knots),FString::Printf(TEXT("%d   %s"),D.Slots,D.Family==TEXT("UAV")?TEXT("air"):TEXT("wet"))};
        for(int J=0;J<8;J++){
            Box(X,203+J*44,265,1,Edge);Label(X,214+J*44,Keys[J],Muted,.88);Label(X+102,213+J*44,Values[J],Paper,.94);
        }
        Label(X,Bottom-83,TEXT("FICTIONAL   /   DESIGN STUDY"),Amber,.85);
        Label(X,Bottom-57,TEXT("Deployment unavailable"),Muted,.9);
    }else{
        Box(Dock,66,325,Bottom-66,Base);
        const float X=Dock+17;
        if(Desk==1){
            Label(X,86,TEXT("Watch log"),Paper,1.35);
            const int Rows=FMath::FloorToInt((Bottom-196)/28);
            View->Page=FMath::Min(View->Page,FMath::Max(0,(W.Journal.Num()-1)/Rows));
            for(int J=0;J<Rows&&W.Journal.IsValidIndex(J+View->Page*Rows);J++){
                Box(X,138+J*28,290,1,Edge);
                Label(X,142+J*28,W.Journal[J+View->Page*Rows],J?Paper:Sea,.74);
            }
            Button(X,Bottom-50,130,TEXT("Newer"),17);Button(X+145,Bottom-50,130,TEXT("Older"),16);
        }else{
            Label(X,84,TEXT("Contact reports"),Paper,1.28);
            Label(X+246,87,FString::FromInt(W.Reports.Num()),Sea,1.12);
            Label(X,119,TEXT("SOURCE             TRUE BRG       AGE       QUALITY"),Muted,.76);
            const int Rows=FMath::Max(3,FMath::FloorToInt((Bottom-461)/34));
            View->Page=FMath::Min(View->Page,FMath::Max(0,(W.Reports.Num()-1)/Rows));
            for(int J=0;J<Rows&&W.Reports.IsValidIndex(J+View->Page*Rows);J++){
                const auto& R=W.Reports[J+View->Page*Rows];
                const float Y=144+J*34;
                Box(X,Y,290,31,W.Selected==R.Number?Edge:Plate);Box(X,Y,3,31,Ink(R));
                Label(X+11,Y+6,FString::Printf(TEXT("%s  %03d"),Kind(R.Source),R.Number),Ink(R),.94);
                Label(X+111,Y+6,FString::Printf(TEXT("%03.0f"),R.Bearing),Paper,.95);
                Label(X+175,Y+6,FString::Printf(TEXT("%ds"),Now-R.Time),Muted,.93);
                Box(X+231,Y+13,46,5,Black);Box(X+231,Y+13,46*R.Confidence(Now),5,Ink(R));
                Area(X,Y,290,31,1000+R.Number);
            }
            if(!W.Reports.Num())Label(X,163,TEXT("No observations in the last 5 minutes"),Muted,.89);
            const float Y=Bottom-308;
            Button(X,Y,67,TEXT("Prev"),17);Button(X+74,Y,67,TEXT("Next"),16);
            Label(X+170,Y+6,TEXT("I   Cycle source"),Muted,.85);
            if(Pick){
                const auto& R=*Pick;
                Label(X,Y+44,FString::Printf(TEXT("%s  %03d     /     %s"),Kind(R.Source),R.Number,R.Stale(Now)?TEXT("STALE"):Now==R.Time?TEXT("FRESH"):TEXT("LAST REPORT")),Ink(R),.89);
                Label(X,Y+71,R.Description,Paper,1.21);
                Label(X,Y+103,FString::Printf(TEXT("%05.1f T    +/- %.1f deg     %.0f%%"),R.Bearing,R.Spread(Now),100*R.Confidence(Now)),Paper,1.03);
                Label(X,Y+128,R.RangeM<0?FString(TEXT("Bearing only   /   Range unknown")):FString::Printf(TEXT("%.2f NM    +/- %.2f NM"),R.RangeM/1852,R.Radius(Now)/1852),Muted,.98);
                Label(X,Y+152,TEXT("Observed   ")+Stamp(R.Time)+TEXT(" voyage"),Muted,.89);
            }
            Button(X,Bottom-106,94,TEXT("O   Visual"),11,W.Lookout);
            Button(X+99,Bottom-106,99,TEXT("R   Passive"),10,W.Receiver);
            Button(X+203,Bottom-106,87,TEXT("Z   AIS"),12,W.AIS);
            Button(X,Bottom-68,140,W.Antenna?TEXT("Antenna   up"):TEXT("Antenna   down"),8);
            Button(X+146,Bottom-68,144,W.Interference?TEXT("Noise   high"):TEXT("Noise   normal"),9);
            Label(X,Bottom-31,TEXT("Separate observations   /   No automatic fusion"),Muted,.79);
        }
        if(!View->Follow){
            Button(20,Bottom-49,122,TEXT("U   Own ship"),14);
            Button(149,Bottom-49,144,Nav.Manual?TEXT("T   Resume track"):TEXT("T   Hold heading"),19);
            Box(300,Bottom-49,224,29,Base);
            Label(312,Bottom-44,TEXT("Right click   /   Order heading"),Paper,.94);
        }
    }
    Box(0,Bottom,Width,82,Base);Box(0,Bottom,Width,1,Edge);
    Label(20,Bottom+13,TEXT("MV MERIDIAN"),Sea,.86);
    Label(20,Bottom+37,Nav.Manual?TEXT("Hold heading"):TEXT("Hold track"),Paper,1.14);
    Area(10,Bottom+6,145,70,19);
    Label(172,Bottom+13,TEXT("HEADING   /   COG"),Muted,.8);
    Label(172,Bottom+37,FString::Printf(TEXT("%05.1f   /   %05.1f T"),Nav.Heading,Trident::BearingOf(Nav.Ground)),Paper,1.06);
    Label(356,Bottom+13,TEXT("SOG    /    ORDER"),Muted,.8);
    Label(356,Bottom+37,FString::Printf(TEXT("%.1f   /   %d kn"),Trident::Length(Nav.Ground)/Trident::Knot,Sim.Speed),Paper,1.06);
    Button(483,Bottom+29,31,TEXT("-"),20);Button(520,Bottom+29,31,TEXT("+"),21);
    Label(587,Bottom+13,TEXT("WIND    /    SEA    /    VISIBILITY"),Muted,.8);
    Label(587,Bottom+37,FString::Printf(TEXT("%.1f kn     %.1f m     %.1f km"),Weather.Values.Wind/Trident::Knot,Weather.Values.Hs,Weather.Visibility.value_or(0)/1000),Paper,1.06);
    Label(Dock+17,Bottom+13,TEXT("STATUS    /    F5 SAVE    F9 RESTORE"),Muted,.78);
    Label(Dock+17,Bottom+37,View->Notice,Paper,.92);
}
