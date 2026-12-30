#include "WorldStudy.h"
#include "Cesium3DTileset.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

namespace
{
struct Band
{
    double X,Y,Phase,A;
};
constexpr int Edge=120;
constexpr int Width=Edge*2+1;
double Axis(int I)
{
    const double D=FMath::Abs(I-Edge);
    return FMath::Sign(I-Edge)*(1.85*D+360*FMath::Pow(D/Edge,5.)+5000*FMath::Pow(D/Edge,32.));
}
}

void AStudyPawn::UpdateOcean(FVector P,FVector F,FVector Up)
{
    const double Time=Seconds+Fraction;
    const double Metres=DistanceM()+Fraction*Speed*1852/3600;
    const double Storm=FMath::Exp(-FMath::Square((Time/3600.-16.)/4.5));
    const double Heights[]={1.25+4.65*Storm,.38,2.7,6.4};
    Hs=Heights[SeaMode];
    const double Knots=DistanceM()>=Track.Last().Z?0.:Speed;
    const double Velocity=Knots*1852/3600;
    // Independent deep-water swell and wind sea. Normalize total variance to (Hs/4)^2.
    Band Waves[20];
    double Power=0;
    for(int J=0;J<20;J++)
    {
        const bool Long=J<9;
        const double Period=Long?10.4+.71*J:3.7+.46*(J-9);
        const double W=2*PI/Period;
        const double K=W*W/9.81;
        const double Angle=(Long?1.01:2.33)+.55*sin(J*11.36);
        const double Weight=Long?exp(-FMath::Square((J-4.)/3.)):.69*exp(-FMath::Square((J-16.)/3.6));
        Waves[J]={K*cos(Angle),K*sin(Angle),K*cos(Angle)*Metres-W*Time+J*J*1.79,Weight};
        Power+=Weight*Weight;
    }
    // Fit a waterplane over the hull. Frequency response suppresses short chop.
    Heave=0; double LongSlope=0,BeamSlope=0;
    for(Band& B:Waves)
    {
        B.A*=Hs/sqrt(8*Power);
        const double K=FMath::Sqrt(B.X*B.X+B.Y*B.Y);
        const double Encounter=sqrt(9.81*K)-Velocity*B.X;
        const double R=Encounter/.41;
        const double Lag=atan2(.65*R,1-R*R);
        const double Gain=1/sqrt(FMath::Square(1-R*R)+.4225*R*R);
        for(int I=-4;I<=4;I++)
        {
            const double Phase=B.Phase+B.X*I*30;
            const double Z=B.A*sin(Phase)*cos(12*B.Y);
            Heave+=Z/9;
            LongSlope+=Z*I/1800;
            BeamSlope+=B.A*cos(Phase+Lag)*sin(12*B.Y)*Gain/108;
        }
    }
    SurfaceZ=0;
    for(const Band& B:Waves)SurfaceZ+=B.A*sin(B.Phase);
    Roll=FMath::RadiansToDegrees(atan(BeamSlope));
    Pitch=FMath::RadiansToDegrees(atan(LongSlope));
    const FQuat Basis=FRotationMatrix::MakeFromXZ(F,Up).ToQuat();
    Ship->SetWorldLocationAndRotation(P+100*Heave*Up,Basis*FRotator(Pitch,0,-Roll).Quaternion());
    Terrain->SetActorHiddenInGame(Follow);
    if(Ocean)Ocean->SetVisibility(Follow);
    if(!Follow)return;
    const bool First=!Ocean;
    // A paused frame still needs the camera transform, but the sea is unchanged.
    if(!First && LastOceanTime==Time && LastMode==SeaMode && LastUnits==Units && LastSpeed==Speed)return;
    LastOceanTime=Time; LastMode=SeaMode; LastUnits=Units; LastSpeed=Speed;
    if(First)
    {
        auto* SeaMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M_TridentSea.M_TridentSea"));
        if(!SeaMaterial){Problem=TEXT("Missing ocean material");return;}
        Ocean=NewObject<UProceduralMeshComponent>(this);
        Ocean->SetAbsolute(true,true,true);
        Ocean->RegisterComponent();
        Ocean->SetMaterial(0,SeaMaterial);
        Ocean->SetCastShadow(false);
        for(int J=0;J<Width;J++)
        for(int I=0;I<Width;I++)
        {
            const int A=XY.Add(FVector2D(Axis(I),Axis(J)));
            if(I&&J)Faces.Append({A-Width-1,A-1,A,A-Width-1,A,A-Width});
        }
        Grid.SetNum(XY.Num()); State.SetNum(XY.Num()); Motion.SetNum(XY.Num());
    }
    Ocean->SetWorldLocationAndRotation(P,Basis);
    // Separable phase expansion avoids evaluating 20 trigonometric functions per vertex.
    Slope.SetNumZeroed(XY.Num());
    for(int I=0;I<XY.Num();I++){Grid[I]=FVector(XY[I].X,XY[I].Y,0);Slope[I]=FVector2D::ZeroVector;}
    for(const Band& B:Waves)
    {
        double S[Width],C[Width];
        for(int I=0;I<Width;I++)
        {
            const double A=B.X*XY[I].X+B.Phase;
            S[I]=sin(A)*B.A; C[I]=cos(A)*B.A;
        }
        for(int J=0;J<Width;J++)
        {
            const double A=B.Y*XY[J*Width].Y;
            const double Sy=sin(A),Cy=cos(A);
            for(int I=0;I<Width;I++)
            {
                const int N=J*Width+I;
                Grid[N].Z+=S[I]*Cy+C[I]*Sy;
                const double D=C[I]*Cy-S[I]*Sy;
                Slope[N]+=FVector2D(B.X*D,B.Y*D);
            }
        }
    }
    for(int I=0;I<Grid.Num();I++)
    {
        FVector& Q=Grid[I];
        const double Aft=FMath::Max(0.,140-Q.X);
        const double Side=FMath::Abs(Q.Y);
        const double Crest=Side-.34*Aft-8;
        const double Amplitude=.006*Velocity*Velocity*exp(-Aft/400.-FMath::Abs(Crest)/18.)*FMath::Min(1.,Aft/20.);
        Q.Z+=Amplitude*cos(.47*Crest);
        Slope[I].Y-=.47*Amplitude*sin(.47*Crest)*FMath::Sign(Q.Y);
        if(I<Width||I>=Grid.Num()-Width||I%Width==0||I%Width==Width-1)Q.Z=4200;
        State[I]=FVector2D(Hs,Q.Z);
        Motion[I]=FVector2D(fmod(Metres,2048.),Velocity);
        Q*=100;
    }
    if(First) Ocean->CreateMeshSection(0,Grid,Faces,{},XY,Slope,State,Motion,{},{},false);
    else Ocean->UpdateMeshSection(0,Grid,{},XY,Slope,State,Motion,{},{});
}
