#include "WorldStudy.h"
#include "Cesium3DTileset.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/DirectionalLight.h"
#include "Components/LightComponent.h"
#include "Serialization/MemoryReader.h"
#include "Misc/FileHelper.h"

namespace
{
struct Band
{
    double X,Y,Phase,A;
};
constexpr int Edge=156;
constexpr int Width=Edge*2+1;
double Axis(int I)
{
    const double D=FMath::Abs(I-Edge);
    return FMath::Sign(I-Edge)*(1.55*D+520*FMath::Pow(D/Edge,5.)+57000*FMath::Pow(D/Edge,32.));
}
}

void AStudyPawn::BuildCoast()
{
    TArray<uint8> Data;
    if(!FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/TEXT("Coasts.dat"))) ||
       Data.Num()!=4*(8+301*301*2)){Problem=TEXT("Invalid shore grid");return;}
    FMemoryReader Reader(Data);
    Coast=NewObject<UProceduralMeshComponent>(this);
    Coast->SetAbsolute(true,true,true);
    Coast->RegisterComponent();
    Coast->SetCastShadow(false);
    for(int Tile=0;Tile<4;Tile++){
        int32 West,North;
        Reader<<West<<North;
        TArray<int16> Z;
        Z.SetNum(301*301);
        Reader.Serialize(Z.GetData(),Z.Num()*2);
        TMap<int,int> Lookup;
        TArray<FVector> Pos;
        TArray<FVector2D> LL,Shade,Land;
        TArray<int32> Tri;
        auto Vertex=[&](int I){
            if(int* Found=Lookup.Find(I))return *Found;
            FVector2D L((West+I%301+.5)/240,(North-I/301-.5)/240);
            LL.Add(L);
            Land.Emplace(-1,Z[I]);
            Shade.Emplace(FMath::Clamp(.5+(Z[I]-Z[FMath::Max(0,I-1)])/260.,0.,1.),0);
            int N=Pos.Add(WorldPoint(FVector(L,Z[I])));
            Lookup.Add(I,N);
            return N;
        };
        for(int I=0;I<301*300;I++){
            if(I%301==300 || (Z[I]<=0&&Z[I+1]<=0&&Z[I+301]<=0&&Z[I+302]<=0))continue;
            Tri.Append({Vertex(I),Vertex(I+301),Vertex(I+1),Vertex(I+1),Vertex(I+301),Vertex(I+302)});
        }
        Coast->CreateMeshSection(Tile,Pos,Tri,{},LL,Shade,Land,{},{},{},false);
        Coast->SetMaterial(Tile,Water);
    }
}

void AStudyPawn::UpdateOcean(FVector P,FVector F,FVector Up)
{
    const double Time=Seconds+Fraction;
    const double Metres=DistanceM()+Fraction*ThroughWater()*1852/3600;
    Hs=SeaHeight(Time);
    const double Knots=DistanceM()>=Track.Last().Z?0.:ThroughWater();
    const double Velocity=Knots*1852/3600;
    // Independent deep-water swell and wind sea. Normalize total variance to (Hs/4)^2.
    const FVector Right=FVector::CrossProduct(Up,F);
    // Fixed tangent axes in Cesium's east-south-up frame, in metres.
    const FVector Map=P*.01;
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
        const FVector WaveVector(K*cos(Angle),K*sin(Angle),0);
        Waves[J]={WaveVector|F,WaveVector|Right,(WaveVector|Map)-W*Time+J*J*1.79,Weight};
        Power+=Weight*Weight;
    }
    // Fit a waterplane over the hull. Frequency response suppresses short chop.
    // Loaded merchant approximation. SI units, added mass and radii of gyration.
    constexpr double L=290, Beam=32, Draft=12, Rho=1025, GM=2.3;
    const double Mass=Rho*L*Beam*Draft*.79;
    const double Area=.86*Beam*L;
    const double Vertical=sqrt(Rho*9.81*Area/(1.6*Mass));
    const double Trim=sqrt(Rho*9.81*Area*L*L/(15*1.8*Mass*FMath::Square(.25*L)));
    const double Rolling=sqrt(9.81*GM)/(.37*Beam);
    const double Wet=L*(Beam+2*Draft)*.86;
    const double Cf=.075/FMath::Square(log10(FMath::Max(1e5,Velocity*L/1.1e-6))-2);
    const double Resistance=.5*Rho*Wet*Velocity*Velocity*(1.26*Cf+.00045+.000023*Hs*Hs);
    ShaftMW=Resistance*Velocity/.68e6;
    double Bow=0;
    Heave=0; double LongSlope=0,BeamSlope=0;
    for(Band& B:Waves)
    {
        B.A*=Hs/sqrt(8*Power);
        const double K=FMath::Sqrt(B.X*B.X+B.Y*B.Y);
        const double Encounter=sqrt(9.81*K)-Velocity*B.X;
        Bow+=B.A*sin(B.Phase+B.X*135);
        const double R=Encounter/Rolling;
        auto Response=[&](double Omega){
            const double U=Encounter/Omega;
            const double D=1-U*U;
            return FVector2D(D,.88*U)/(D*D+.7744*U*U);
        };
        const auto H=Response(Vertical),T=Response(Trim);
        const double Lag=atan2(.65*R,1-R*R);
        const double Gain=1/sqrt(FMath::Square(1-R*R)+.4225*R*R);
        for(int I=-4;I<=4;I++)
        {
            const double Phase=B.Phase+B.X*I*30;
            const FVector2D Z=FVector2D(sin(Phase),cos(Phase))*B.A*cos(12*B.Y);
            Heave+=(Z|H)/9;
            LongSlope+=(Z|T)*I/1800;
            BeamSlope+=B.A*cos(Phase+Lag)*sin(12*B.Y)*Gain/108;
        }
    }
    SurfaceZ=0;
    for(const Band& B:Waves)SurfaceZ+=B.A*sin(B.Phase);
    Roll=FMath::RadiansToDegrees(atan(BeamSlope));
    Pitch=FMath::RadiansToDegrees(atan(LongSlope));
    const FQuat Basis=FRotationMatrix::MakeFromXZ(F,Up).ToQuat();
    Ship->SetWorldLocationAndRotation(P+100*Heave*Up,Basis*FRotator(Pitch,0,-Roll).Quaternion());
    Impact=FMath::Clamp((Bow-Heave-135*LongSlope+.25)/2.5,0.,1.)*FMath::Min(1.,Velocity/9.);
    if(Coast)Coast->SetVisibility(Follow);
    Sun->GetLightComponent()->SetIntensity(Follow?float(4.-.42*Hs):4.f);
    Terrain->SetActorHiddenInGame(Follow);
    if(Ocean)Ocean->SetVisibility(Follow);
    if(!Follow){LastOceanTime=-1; Sun->SetActorRotation(FRotator(-82,35,0));return;}
    const bool First=!Ocean;
    // A paused frame still needs the camera transform, but the sea is unchanged.
    if(Water)Water->SetVectorParameterValue(TEXT("Observer"),FLinearColor(Observer));
    if(!First && LastOceanTime==Time && LastMode==SeaMode && LastUnits==Units && LastSpeed==Speed)return;
    LastOceanTime=Time; LastMode=SeaMode; LastUnits=Units; LastSpeed=Speed;
    if(First)
    {
        auto* SeaMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M_TridentSea.M_TridentSea"));
        if(!SeaMaterial){Problem=TEXT("Missing ocean material");return;}
#if WITH_EDITOR
        // Cold shader caches can otherwise produce checkerboard reference images.
        if(Trial)SeaMaterial->EnsureIsComplete();
#endif
        Ocean=NewObject<UProceduralMeshComponent>(this);
        Ocean->SetAbsolute(true,true,true);
        Ocean->RegisterComponent();
        Water=UMaterialInstanceDynamic::Create(SeaMaterial,this);
        Ocean->SetMaterial(0,Water);
        Ocean->SetMaterial(1,Water);
        BuildCoast();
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
    const FVector Light=FVector(.65,-.69,.46+.2*cos(Time/9600)).GetSafeNormal();
    Sun->SetActorRotation((-Light).Rotation());
    Water->SetVectorParameterValue(TEXT("Observer"),FLinearColor(Observer));
    Water->SetVectorParameterValue(TEXT("Weather"),FLinearColor(fmod(Metres,2048.),Time,Impact));
    Water->SetVectorParameterValue(TEXT("Origin"),FLinearColor(ShipLLH.X,ShipLLH.Y,FMath::Clamp((Hs-.45)/5.7,0.,1.)));
    Water->SetVectorParameterValue(TEXT("SeaFrame"),FLinearColor(Map.X,Map.Y,atan2(F.Y,F.X)));
    Water->SetVectorParameterValue(TEXT("LightDir"),FLinearColor(Basis.UnrotateVector(Light)));
    // Reconstruct the last kilometres even after time compression or checkpoint reload.
    double Trail[Width]={};
    Bend=0;
    for(int I=0;I<Edge;I++){
        double Aft=FMath::Max(0.,-XY[I].X-138.);
        if(Aft<=0 || Aft>3000 || Metres<=0)continue;
        double D=Aft;
        FVector Past;
        for(int J=0;J<5;J++){
            Past=(WorldPoint(Route(Metres-D))-P)*.01;
            D+=Aft+(Past|F);
        }
        // Smooth the waypoint corner over roughly one hull length.
        if(Aft>155 && Metres>D+150)
            Past=(Past*2+(WorldPoint(Route(Metres-D-150))+WorldPoint(Route(Metres-D+150))-P*2)*.01)*.25;
        Trail[I]=Past|Right;
        Bend=FMath::Max(Bend,FMath::Abs(Trail[I]));
    }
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
        const double Shift=Trail[I%Width];
        const double Side=FMath::Abs(Q.Y-Shift);
        const double Crest=Side-.34*Aft-8;
        const double Amplitude=.006*Velocity*Velocity*exp(-Aft/400.-FMath::Abs(Crest)/18.)*FMath::Min(1.,Aft/20.);
        // Sharpen crests and flatten troughs without moving the hull reference.
        const double Sharp=.17*Hs;
        Q.X-=Sharp*Slope[I].X;
        Q.Y-=Sharp*Slope[I].Y;
        Q.Z+=Amplitude*cos(.47*Crest);
        Slope[I].Y-=.47*Amplitude*sin(.47*Crest)*FMath::Sign(Q.Y-Shift);
        if(I<Width||I>=Grid.Num()-Width||I%Width==0||I%Width==Width-1)Q.Z=60000;
        State[I]=FVector2D(Hs,Q.Z);
        Motion[I]=FVector2D(Shift,Velocity);
        Q.Z-=Q.SizeSquared2D()/12742000.;
        Q*=100;
    }
    // Deterministic ballistic fans. Sample launch conditions at emission time.
    TArray<FVector> Drops;
    TArray<FVector2D> Spray;
    TArray<int32> Indices;
    FRandomStream Rand(231);
    for(int I=0;I<2900;I++){
        double Age=fmod(Time+Rand.FRand()*1.6,1.6);
        double Side=I%2?1.:-1.;
        double Launch=0;
        for(const Band& B:Waves)
            Launch+=B.A*sin(B.Phase+135*B.X+Age*(sqrt(9.81*hypot(B.X,B.Y))-Velocity*B.X));
        double Energy=FMath::Clamp((Launch-Heave-135*LongSlope+.4)/2.8,0.,1.)*FMath::Min(Velocity/9.,1.);
        double Z=Launch+Age*((4+Rand.FRand()*9)*Energy-4.905*Age);
        FVector C(135-Rand.FRand()*18-Age*Velocity,Side*(10+Age*(5+12*Rand.FRand()))+Age*Age*2,Z);
        double Size=(.04+.21*Rand.FRand())*Energy*(1-.5*Age);
        if(Z<0||Size<.04)continue;
        int N=Drops.Num();
        for(FVector V : {FVector(-1,0,0),FVector(1,Side,0),FVector(0,0,1.7)}){
            Drops.Add((C+V*Size)*100);
            Spray.Emplace(-2,Age);
        }
        Indices.Append({N,N+1,N+2});
    }
    if(Drops.Num())Ocean->CreateMeshSection(1,Drops,Indices,{},{},{},Spray,{},{},{},false);
    else if(Ocean->GetNumSections()>1)Ocean->ClearMeshSection(1);
    if(First) Ocean->CreateMeshSection(0,Grid,Faces,{},XY,Slope,State,Motion,{},{},false);
    else Ocean->UpdateMeshSection(0,Grid,{},XY,Slope,State,Motion,{},{});
}
