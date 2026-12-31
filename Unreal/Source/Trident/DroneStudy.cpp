#include "Watch.h"
#include "Engine/Canvas.h"

namespace {
// X forward, Y starboard, Z up. Build in metres, project only after assembly.
struct FFacet {FVector A,B,C;FLinearColor Color;};
struct FStudyMesh
{
    TArray<FFacet> Faces;
    void Panel(FVector A,FVector B,FVector C,FVector D,FLinearColor Paint){
        Faces.Add({A,B,C,Paint});Faces.Add({C,D,A,Paint});
    }
    void Box(FVector P,FVector Size,FLinearColor Paint,double Yaw=0,double Top=1){
        FVector V[8];
        for(int I=0;I<8;I++){
            const double Scale=I<4?1.:Top;
            V[I]=P+FRotator(0,Yaw,0).RotateVector(Size*FVector((I&1?.5:-.5)*Scale,(I&2?.5:-.5)*Scale,I&4?.5:-.5));
        }
        for(auto Q:{FIntVector4(0,1,3,2),FIntVector4(4,6,7,5),FIntVector4(0,4,5,1),FIntVector4(1,5,7,3),FIntVector4(3,7,6,2),FIntVector4(2,6,4,0)})
            Panel(V[Q.X],V[Q.Y],V[Q.Z],V[Q.W],Paint);
    }
    void Pod(FVector P,FVector Size,FLinearColor Paint){
        auto Point=[&](double U,double V){
            return P+Size*FVector(sin(U),cos(U)*cos(V),cos(U)*sin(V))*.5;
        };
        for(int I=-8;I<8;I++)for(int J=0;J<24;J++){
            const double A=I*PI/16,B=J*PI/12;
            Panel(Point(A,B),Point(A+PI/16,B),Point(A+PI/16,B+PI/12),Point(A,B+PI/12),Paint);
        }
    }
    void Build(const FDroneCard& D){
        const FLinearColor Hull(.64,.75,.78),Dark(.034,.075,.098),Signal(1,.31,.065),Glass(.035,.32,.38),Metal(.23,.37,.42);
        const double L=D.Length,B=D.Width;
        const auto& S=D.Shape;
        auto Rotor=[&](FVector P,double Span){
            for(int I=0;I<2;I++){
                const double Angle=26+I*90;
                Box(P,{Span,.05*Span,.012*Span},Dark,Angle);
                for(double Sign:{-1.,1.})Box(P+FRotator(0,Angle,0).RotateVector({Sign*.45*Span,0,.008*Span}),{.082*Span,.05*Span,.014*Span},Signal,Angle);
            }
            Pod(P,{.15*Span,.15*Span,.09*Span},Metal);
        };
        if(S==TEXT("Quad")||S==TEXT("Hex")){
            const int N=S==TEXT("Quad")?4:6;
            Pod({0,0,0},{.47*L,.28*B,.19*L},Hull);
            Box({-.06*L,0,.095*L},{.21*L,.145*B,.035*L},Signal);
            for(int I=0;I<N;I++){
                const double A=(I+.5)*360/N;
                const auto Tip=FRotator(0,A,0).RotateVector(FVector(.36*B,0,0));
                Box(Tip*.5,{.36*B,.046*B,.045*B},Metal,A);
                Pod(Tip,{.092*B,.092*B,.16*B},Dark);
                Rotor(Tip+FVector(0,0,.08*B),.34*B);
            }
            Pod({.16*L,0,-.105*L},{.15*L,.15*L,.15*L},Dark);
            Pod({.218*L,0,-.105*L},{.055*L,.1*L,.1*L},Glass);
            for(double Y:{-.128,.128}){
                Box({0,Y*B,-.12*L},{.036*L,.02*B,.24*L},Dark);
                Box({0,Y*B,-.23*L},{.38*L,.023*B,.032*L},Metal);
            }
        }else if(D.Family==TEXT("UAV")){
            const bool Heli=S==TEXT("Rotor");
            Pod({.15*L,0,0},{.7*L,.19*L,(Heli?.24:.17)*L},Hull);
            Pod({.31*L,0,.04*L},{.32*L,.165*L,.13*L},Glass);
            Box({-.24*L,0,.025*L},{.52*L,.055*L,.05*L},Metal);
            Box({-.45*L,0,.105*L},{.105*L,.02*L,.22*L},Signal,0,.38);
            Box({-.4*L,0,.04*L},{.105*L,.4*L,.02*L},Hull);
            Pod({.29*L,0,-.09*L},{.115*L,.112*L,.12*L},Dark);
            Pod({.337*L,0,-.1*L},{.048*L,.068*L,.07*L},Glass);
            if(Heli){
                Pod({-.45*L,0,.17*L},{.045*L,.044*L,.045*L},Metal);
                Box({-.45*L,0,.17*L},{.02*L,.015*L,.19*L},Dark);
                Box({.09*L,0,.15*L},{.04*L,.04*L,.13*L},Metal);
                Rotor({.09*L,0,.22*L},B);
            }
            for(double Side:{-1.,1.}){
                if(Heli){
                    Box({.15*L,Side*.12*L,-.155*L},{.44*L,.021*L,.021*L},Dark);
                    for(double X:{.02,.25})Box({X*L,Side*.11*L,-.076*L},{.018*L,.022*L,.15*L},Metal);
                }else{
                    Box({.016*L,Side*.25*B,.026*L},{.19*L,.5*B,.028*L},Hull,Side*10);
                    Box({-.045*L,Side*.47*B,.026*L},{.19*L,.049*B,.032*L},Signal,Side*10);
                    if(S==TEXT("Tilt"))Rotor({.035*L,Side*.365*B,.078*L},.25*B);
                }
            }
        }else if(D.Family==TEXT("USV")){
            const bool Cat=S==TEXT("Cat");
            const double H=L*.105;
            for(int I=0;I<(Cat?2:1);I++){
                const double Y=Cat?(I?.37:-.37)*B:0,W=Cat?.26*B:B;
                // Loft a flared chine, stripe and deck between shared hull stations.
                auto Station=[&](int J,double Side,double Height,double Beam){
                    const double U=J/24.;
                    const double T=FMath::Max(0.,(U-.54)/.46);
                    const double Width=.5*W*(1-.985*T*T-.11*pow(1-U,6));
                    return FVector((U-.5)*L,Y+Side*Width*Beam,H*(Height+.22*T*T));
                };
                for(double Side:{-1.,1.})for(int J=0;J<24;J++){
                    auto Strip=[&](double Z,double A,double Top,double C,FLinearColor Paint){
                        Panel(Station(J,Side,Z,A),Station(J+1,Side,Z,A),Station(J+1,Side,Top,C),Station(J,Side,Top,C),Paint);
                    };
                    Strip(-.65,0,-.24,.84,Dark);Strip(-.24,.84,.18,.96,Hull);
                    Strip(.18,.96,.32,1,Signal);Strip(.32,1,.54,1,Hull);Strip(.54,1,.54,0,Metal);
                    if(!J)Panel(Station(0,Side,-.65,0),Station(0,Side,-.24,.84),Station(0,Side,.54,1),Station(0,Side,.54,0),Hull);
                }
                Pod({-.495*L,Y,-.39*H},{.084*L,.31*W,.61*H},Dark);
                for(double Side:{-.41,.41}){
                    for(double X:{-.39,-.31,-.23,.16,.24})Box({X*L,Y+Side*W,.8*H},{.007*L,.007*L,.53*H},Hull);
                    Box({-.075*L,Y+Side*W,1.05*H},{.64*L,.008*L,.009*L},Hull);
                }
            }
            if(D.Sensor==TEXT("Flotation kit"))for(double Y:{-.32,.32})
                Pod({-.335*L,Y*B,.89*H},{.21*L,.17*B,.48*H},Signal);
            if(D.Sensor==TEXT("Collection basket"))for(int I=0;I<11;I++)
                Box({.34*L,(I-5)*.047*B,.03*H},{.31*L,.012*B,.04*H},Metal);
            Box({-.08*L,0,H*.55},{.61*L,.86*B,.23*H},Metal);
            Box({-.08*L,0,H},{.29*L,.54*B,H},Hull,0,.68);
            Box({-.08*L,0,1.34*H},{.23*L,.42*B,.26*H},Glass);
            Box({-.12*L,0,2.1*H},{.025*L,.028*L,1.55*H},Dark);
            Box({-.12*L,0,2.65*H},{.04*L,.55*B,.045*L},Signal);
            if(S==TEXT("Sail"))Box({.11*L,0,.45*L},{.25*L,.045*L,.84*L},Signal,19,.61);
            else Pod({-.12*L,0,3*H},{.087*L,.087*L,.105*L},Hull);
        }else if(S==TEXT("ROV")){
            for(double Side:{-.44,.44}){
                for(double Z:{-.27,.27})Box({0,B*Side,B*Z},{L,.09*B,.08*B},Signal);
                for(double X:{-.42,.42})Box({X*L,Side*B,0},{.065*L,.08*B,.58*B},Metal);
                Pod({-.2*L,Side*.82*B,0},{.33*L,.28*B,.28*B},Dark);
            }
            Box({0,0,.22*B},{.84*L,.81*B,.2*B},Hull);
            Pod({.11*L,0,0},{.68*L,.5*B,.35*B},Dark);
            for(double Side:{-.32,.32}){
                Pod({.41*L,Side*B,.16*B},{.105*L,.12*B,.12*B},Hull);
                Pod({.46*L,Side*B,.16*B},{.04*L,.085*B,.085*B},Glass);
                Box({0,0,Side*.79*B},{.07*L,.94*B,.06*B},Metal);
            }
            if(D.Sensor==TEXT("Manipulator")){
                Box({.46*L,0,-.21*B},{.42*L,.09*B,.09*B},Signal);
                Pod({.64*L,0,-.21*B},{.12*L,.18*B,.18*B},Metal);
                for(double Sign:{-1.,1.})Box({.74*L,Sign*.08*B,-.21*B},{.16*L,.04*B,.08*B},Dark,Sign*19);
            }
            Pod({.41*L,0,0},{.16*L,.32*B,.29*B},Glass);
        }else{
            const bool Glider=S==TEXT("Glider");
            const double Dia=Glider?L*.14:B;
            Pod({0,0,0},{L,Dia,Dia},Signal);
            for(double X:{-.22,.22})Box({X*L,0,0},{.04*L,Dia*.9,Dia*.9},Dark);
            Box({-.36*L,0,.1*L},{.15*L,.02*L,.19*L},Metal,0,.45);
            Box({Glider?0:-.36*L,0,0},{.135*L,Glider?B:.33*L,.018*L},Hull);
            for(int I=0;I<7;I++)
                Box({(.04-I*.032)*L,0,.486*Dia},{.024*L,.34*Dia,.044*Dia},Dark);
            if(!Glider){
                Pod({-.475*L,0,0},{.15*L,.36*Dia,.36*Dia},Metal);
                for(double Sign:{-1.,1.})Box({0,Sign*.474*Dia,0},{.36*L,.06*Dia,.14*Dia},Dark);
                Box({-.5*L,0,0},{.014*L,.87*Dia,.08*Dia},Dark);
            }
            Pod({.43*L,0,0},{.15*L,.58*Dia,.58*Dia},Glass);
        }
    }
};
}
void DrawDroneStudy(UCanvas* Canvas,const FDroneCard& Card,FVector2D Center,double Span,double Yaw)
{
    FStudyMesh Mesh;Mesh.Build(Card);
    const auto Rotation=FRotator(-25,Yaw,0).Quaternion();
    double Extent=0;
    for(auto& F:Mesh.Faces){
        for(auto* V:{&F.A,&F.B,&F.C}){
            *V=Rotation.RotateVector(*V);
            Extent=FMath::Max(Extent,FMath::Max(fabs(V->Y),1.6*fabs(V->Z)));
        }
    }
    Mesh.Faces.Sort([](const auto& A,const auto& B){return A.A.X+A.B.X+A.C.X<B.A.X+B.B.X+B.C.X;});
    TArray<FCanvasUVTri> Batch;
    auto Point=[&](FVector V){return Center+FVector2D(V.Y,-V.Z)*(.48*Span/Extent);};
    for(const auto& F:Mesh.Faces){
        const auto N=((F.B-F.A)^(F.C-F.A)).GetSafeNormal();
        const double Shade=.42+.58*fabs(N|FVector(.46,-.46,.76));
        auto& T=Batch.AddDefaulted_GetRef();
        T.V0_Pos=Point(F.A);T.V1_Pos=Point(F.B);T.V2_Pos=Point(F.C);
        T.V0_Color=T.V1_Color=T.V2_Color=F.Color*float(Shade);
        T.V0_Color.A=T.V1_Color.A=T.V2_Color.A=1;
    }
    Canvas->K2_DrawTriangle(nullptr,MoveTemp(Batch));
}
