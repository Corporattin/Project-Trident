#include "WorldStudy.h"
#include "SpectralSea.h"
#include "Cesium3DTileset.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/DirectionalLight.h"
#include "Components/LightComponent.h"
#include "Serialization/MemoryReader.h"
#include "Misc/FileHelper.h"

namespace
{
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
    const bool Orra=Theatre.Local;
    const bool RenderSea=Follow||Orra;
    const double Time=Orra?Theatre.Hour*3600:Sim->Seconds+Sim->Fraction;
    const double Metres=Orra?Time*LocalHelm.Speed:DistanceM()+Sim->Fraction*ThroughWater()*1852/3600;
    const auto Air=Orra?LocalAir:Sim->At({ShipLLH.X,ShipLLH.Y},Time);
    const bool Regional=Orra||Sim->SeaMode>=Trident::Front;
    Hs=Air.Values.Hs;
    const double Bright=Regional?.115+.885*Air.Daylight:1;

    if(Regional || LastMode>=Trident::Front){
        const double Cloud=Air.Cloud.value_or(0);
        const double RangeM=Air.Visibility.value_or(42000);
        const double Fog=FMath::Clamp(1-RangeM/5500.,0.,1.)*(1-.79*FMath::Clamp(Air.Rain.value_or(0)/12.,0.,1.));
        const FLinearColor Horizon=FMath::Lerp(FLinearColor(.52,.69,.84),FLinearColor(.105,.14,.18),float(Cloud));
        const FLinearColor Tint=FMath::Lerp(Horizon,FLinearColor(.46,.51,.54),float(Fog))*float(Bright);
        for(int I=0;I<Ship->GetNumMaterials();I++){
            if(auto* Hull=Cast<UMaterialInstanceDynamic>(Ship->GetMaterial(I))){
                Hull->SetVectorParameterValue(TEXT("Haze"),Tint);
                Hull->SetVectorParameterValue(TEXT("Loss"),FLinearColor(Regional&&Follow?3.912/RangeM:0.,0,0));
            }
        }
    }
    const double Knots=Orra?LocalHelm.Speed/Trident::Knot:Catalog||DistanceM()>=Track.Last().Z?0.:ThroughWater();
    const double Velocity=Knots*1852/3600;
    // Independent deep-water swell and wind sea. Normalize total variance to (Hs/4)^2.
    const FVector Right=FVector::CrossProduct(Up,F);
    // Fixed tangent axes in Cesium's east-south-up frame, in metres.
    const auto& N=Orra?LocalHelm:Sim->Nav;
    const auto Path=N.WaterPath+(N.Ground-N.Set)*Sim->Fraction;
    const FVector Map=Regional?FVector(Path.East,-Path.North,0):P*.01;
    if(!Spectrum){
        Spectrum=MakeShared<FSpectralSea>();
        if(Trial){
            if(!Spectrum->Verify()){Problem=TEXT("Spectral inverse transform failed");return;}
            UE_LOG(LogTemp,Display,TEXT("Spectral FFT direct sum, variance and wrap passed"));
        }
    }
    if(Water)Water->SetVectorParameterValue(TEXT("Observer"),FLinearColor(Observer));
    if(RenderSea && Ocean && LastOceanTime==Time && LastMode==Sim->SeaMode && LastUnits==Sim->Units && LastSpeed==Sim->Speed && LastOffset==Sim->Offset)return;
    const double Started=Trial && Follow?FPlatformTime::Seconds():0.;
    const auto HeadingAxis=Trident::AxisOf(N.Heading);
    const FVector LocalForward(HeadingAxis.East,-HeadingAxis.North,0);
    const FVector LocalRight(HeadingAxis.North,HeadingAxis.East,0);
    const FVector WaveF=Regional?LocalForward:F,WaveR=Regional?LocalRight:Right;
    Spectrum->Evaluate(Map,WaveF,WaveR,Time,Hs,RenderSea,Regional?&Air:nullptr);
    if(Trial && Follow && Step>0 && Step%60==0){
        UE_LOG(LogTemp,Display,TEXT("Spectral evolution and FFT %.3f ms"),1000*(FPlatformTime::Seconds()-Started));
    }
    const auto& Waves=Spectrum->Waves;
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
    ShaftMW=Regional?N.MW:Resistance*Velocity/.68e6;
    double Bow=0;
    Heave=0; double LongSlope=0,BeamSlope=0;
    SurfaceZ=0;
    for(const auto& B:Waves)
    {
        SurfaceZ+=B.A*sin(B.Phase);
        const double Encounter=B.Omega-Velocity*B.X-(Regional?N.Sway*B.Y:0.);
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
        // Symmetric stations cancel odd terms. Sum the cosines and first
        // moments by recurrence instead of evaluating 18 phases per mode.
        const double C=cos(30*B.X),S=sin(30*B.X);
        double A=1,D=0,Mean=1,Moment=0;
        for(int I=1;I<=4;I++){
            const double Next=A*C-D*S;
            D=D*C+A*S; A=Next;
            Mean+=2*A; Moment+=2*I*D;
        }
        const double Sin=sin(B.Phase),Cos=cos(B.Phase),Across=B.A*cos(12*B.Y);
        Heave+=Across*Mean*(Sin*H.X+Cos*H.Y)/9;
        LongSlope+=Across*Moment*(Cos*T.X-Sin*T.Y)/1800;
        BeamSlope+=B.A*cos(B.Phase+Lag)*sin(12*B.Y)*Gain*Mean/108;
    }
    Roll=FMath::RadiansToDegrees(atan(BeamSlope));
    Pitch=FMath::RadiansToDegrees(atan(LongSlope));
    const FQuat Basis=FRotationMatrix::MakeFromXZ(F,Up).ToQuat();
    Ship->SetWorldLocationAndRotation(P+100*Heave*Up,Basis*FRotator(Pitch,0,-Roll).Quaternion());
    Impact=FMath::Clamp((Bow-Heave-135*LongSlope+.25)/2.5,0.,1.)*FMath::Min(1.,Velocity/9.);
    if(Coast)Coast->SetVisibility(Follow&&!Orra);
    Sun->GetLightComponent()->SetIntensity(RenderSea?float(Regional?Bright*(4.6-3.3*Air.Cloud.value_or(0)):4.-.42*Hs):4.f);
    Terrain->SetActorHiddenInGame(RenderSea);
    if(Ocean)Ocean->SetVisibility(RenderSea);
    if(!RenderSea){LastOceanTime=-1; Sun->SetActorRotation(FRotator(-82,35,0));return;}
    const bool First=!Ocean;
    LastOceanTime=Time; LastMode=Sim->SeaMode; LastUnits=Sim->Units; LastSpeed=Sim->Speed; LastOffset=Sim->Offset;
    if(First)
    {
        auto* SeaMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M_TridentSea.M_TridentSea"));
        if(!SeaMaterial){Problem=TEXT("Missing ocean material");return;}
#if WITH_EDITOR
        // Cold shader caches can otherwise produce checkerboard reference images.
        if(Trial||Orra)SeaMaterial->EnsureIsComplete();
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
    const double HourAngle=Orra?(fmod(Theatre.Hour,24.)+LocalHelm.Fix.Longitude/15.-12)*PI/12:((Air.ValidUtc-Trident::Epoch)/3600.+ShipLLH.X/15.+1./6.-12)*PI/12;
    const FVector Light=Regional?FVector(-sin(HourAngle),.4,FMath::Max(.09,cos(HourAngle))).GetSafeNormal():FVector(.65,-.69,.46+.2*cos(Time/9600)).GetSafeNormal();
    const auto Wind=Air.Wind.value_or(Trident::Flow{0,0});
    const auto Relative=Wind-N.Ground;
    const FVector SprayWind(Trident::Dot(Relative,HeadingAxis),Trident::Dot(Relative,{HeadingAxis.North,-HeadingAxis.East}),0);
    const FVector LocalWind=Basis.UnrotateVector(FVector(Wind.East,-Wind.North,0));
    Water->SetVectorParameterValue(TEXT("Climate"),FLinearColor(Air.Cloud.value_or(0),Air.Rain.value_or(0),Air.Visibility.value_or(0)));
    Water->SetVectorParameterValue(TEXT("Airflow"),FLinearColor(LocalWind.X,LocalWind.Y,Air.Daylight));
    Sun->SetActorRotation((-Light).Rotation());
    Water->SetVectorParameterValue(TEXT("Observer"),FLinearColor(Observer));
    Water->SetVectorParameterValue(TEXT("Weather"),FLinearColor(fmod(Metres,2048.),Time,Impact));
    Water->SetVectorParameterValue(TEXT("Origin"),FLinearColor(Orra?N.Fix.Longitude:ShipLLH.X,Orra?N.Fix.Latitude:ShipLLH.Y,FMath::Clamp((Hs-.45)/5.7,0.,1.)));
    Water->SetVectorParameterValue(TEXT("SeaFrame"),FLinearColor(Map.X,Map.Y,atan2(WaveF.Y,WaveF.X)));
    Water->SetVectorParameterValue(TEXT("LightDir"),FLinearColor(Basis.UnrotateVector(Light)));
    // Reconstruct the last kilometres even after time compression or checkpoint reload.
    double Trail[Width]={};
    Bend=0;
    for(int I=0;I<Edge;I++){
        double Aft=FMath::Max(0.,-XY[I].X-138.);
        if(Aft<=0 || Aft>3000 || Metres<=0)continue;
        if(Regional){
            // Integrated water-relative positions carry old foam with the local current.
            double X0=0,Y0=0;
            for(auto It=N.Wake.rbegin();It!=N.Wake.rend();++It){
                const auto Dxy=Path-*It;
                const double X1=Trident::Dot(Dxy,HeadingAxis),Y1=Trident::Dot(Dxy,{-HeadingAxis.North,HeadingAxis.East});
                if(X1>=Aft){Trail[I]=FMath::Lerp(Y0,Y1,(Aft-X0)/(X1-X0));break;}
                X0=X1; Y0=Y1;
            }
            Bend=FMath::Max(Bend,FMath::Abs(Trail[I]));
            continue;
        }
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
    struct FWash { FVector2D Center,Dir; double Stern,Beam,Strength; };
    TArray<FWash> Washes;
    Water->SetVectorParameterValue(TEXT("CivilSize"),FLinearColor::Black);
    if(Regional&&!Orra){
        for(int K:Fleet.Nearby({ShipLLH.X,ShipLLH.Y},2200)){
            const auto& C=Fleet.Active[K];
            const auto& Trip=Fleet.Trips[C.Trip];
            if(Bridge&&!Truth&&!Watch.Seen(Trip.Id,Sim->Seconds))continue;
            if(C.Knots<1||Trip.Model.IsEmpty())continue;
            const FVector DeltaM=(WorldPoint({C.LL.X,C.LL.Y,0})-P)*.01;
            const double Alpha=FMath::DegreesToRadians(C.Course-N.Heading);
            const auto Current=Air.Current.value_or(Trident::Flow{});
            const double Along=C.Knots*Trident::Knot-Trident::Dot(Current,Trident::AxisOf(C.Course));
            const double Across=-Trident::Dot(Current,Trident::AxisOf(C.Course+90));
            const double Direction=Alpha+atan2(Across,Along);
            if(Washes.IsEmpty()){
                Water->SetVectorParameterValue(TEXT("Civil"),FLinearColor(DeltaM|F,DeltaM|Right,Alpha));
                Water->SetVectorParameterValue(TEXT("CivilSize"),FLinearColor(Trip.LengthM,Trip.BeamM,hypot(Along,Across)));
            }
            Washes.Add({{DeltaM|F,DeltaM|Right},{cos(Direction),sin(Direction)},Trip.LengthM*.48,Trip.BeamM,
                        FMath::Min(1.,hypot(Along,Across)*.17)});
        }
    }
    Slope.SetNumUninitialized(XY.Num());
    if(Orra){
        static const double Lengths[]={155,190,290,215,235,178,148,84,148,290,288,34,190};
        const double Length=OnBridge?124.:Lengths[Theatre.Data.Voyages[Theatre.Selected].Route];
        Water->SetVectorParameterValue(TEXT("Civil"),FLinearColor(0,0,0));
        Water->SetVectorParameterValue(TEXT("CivilSize"),FLinearColor(Length,Length*.144,Velocity));
        Washes.Add({{0,0},{1,0},Length*.48,Length*.144,FMath::Min(1.,Velocity*.17)});
    }
    Water->SetVectorParameterValue(TEXT("SeaMotion"),FLinearColor(Catalog||Orra?-1.:Velocity,Hs,Time));
    for(int I=0;I<Grid.Num();I++)
    {
        FVector& Q=Grid[I];
        const FVector Local=WaveF*XY[I].X+WaveR*XY[I].Y;
        const auto Wave=Spectrum->Sample(Map.X+Local.X,Map.Y+Local.Y,XY[I].Size());
        const double Chop=1.28;
        const FVector Offset(Wave.Offset.X,Wave.Offset.Y,0);
        Q=FVector(XY[I].X+Chop*(Offset|WaveF),XY[I].Y+Chop*(Offset|WaveR),Wave.Z.X);
        const FVector Gradient(Wave.Gradient.X,Wave.Gradient.Y,0);
        Slope[I]=FVector2D(Gradient|WaveF,Gradient|WaveR)/FMath::Clamp(1.-Chop*Wave.Z.Y,.48,1.5);
        const double Aft=FMath::Max(0.,140-Q.X);
        const double Shift=Trail[I%Width];
        const double Side=FMath::Abs(Q.Y-Shift);
        const double Crest=Side-.34*Aft-8;
        const double Amplitude=Orra?0.:.006*Velocity*Velocity*exp(-Aft/400.-FMath::Abs(Crest)/18.)*FMath::Min(1.,Aft/20.);
        Q.Z+=Amplitude*cos(.47*Crest);
        Slope[I].Y-=.47*Amplitude*sin(.47*Crest)*FMath::Sign(Q.Y-Shift);
        if(I<Width||I>=Grid.Num()-Width||I%Width==0||I%Width==Width-1)Q.Z=60000;
        State[I]=FVector2D(Hs,Q.Z);
        Motion[I]=FVector2D(Shift,Chop*Wave.Z.Y);
        for(const auto& Wash:Washes){
            const FVector2D RelativeXY=XY[I]-Wash.Center;
            const double Behind=-(RelativeXY|Wash.Dir)-Wash.Stern;
            const double FromBow=Behind+Wash.Stern*2;
            if(FromBow<0||Behind>850)continue;
            const double Off=fabs(RelativeXY.X*Wash.Dir.Y-RelativeXY.Y*Wash.Dir.X);
            const double Shoulder=Off-Wash.Beam*.49*FMath::Min(1.,sqrt(FromBow/(Wash.Stern*.3)))-FromBow*.09;
            double Foam=exp(-fabs(Shoulder)/(2+.014*FromBow)-FromBow/(Wash.Stern*2.4));
            if(Behind>0){
                const double WidthM=Wash.Beam*.36+sqrt(Behind);
                const double Kelvin=Off-Wash.Beam*.44-.34*Behind;
                const double Envelope=exp(-fabs(Kelvin)/(4+.025*Behind)-Behind/330);
                Foam+=exp(-Behind/(Wash.Stern*2.3)-FMath::Square((Off-Wash.Beam*.14)/WidthM))+.56*Envelope;
                Q.Z+=.19*Wash.Strength*Envelope*cos(.49*Kelvin);
            }
            Motion[I].Y+=Wash.Strength*.8*Foam;
        }
        Q.Z-=Q.SizeSquared2D()/12742000.;
        Q*=100;
    }
    // Deterministic ballistic fans. Sample launch conditions at emission time.
    TArray<FVector> Drops;
    TArray<FVector2D> Spray;
    TArray<int32> Indices;
    // All droplets share a short sampled history of bow encounters.
    double History[33]={};
    for(const auto& B:Waves){
        const double PhaseStep=.05*(B.Omega-Velocity*B.X-(Regional?N.Sway*B.Y:0.));
        double C=cos(PhaseStep),S=sin(PhaseStep);
        double X=B.A*cos(B.Phase+135*B.X),Y=B.A*sin(B.Phase+135*B.X);
        for(double& Value:History){
            Value+=Y;
            const double Next=X*C-Y*S;
            Y=Y*C+X*S; X=Next;
        }
    }
    FRandomStream Rand(231);
    for(int I=0;I<(Orra?0:2900);I++){
        double Age=fmod(Time+Rand.FRand()*1.6,1.6);
        double Side=I%2?1.:-1.;
        const int Slot=FMath::Min(31,int(Age*20));
        const double Launch=FMath::Lerp(History[Slot],History[Slot+1],Age*20-Slot);
        double Energy=FMath::Clamp((Launch-Heave-135*LongSlope+.4)/2.8,0.,1.)*FMath::Min(Velocity/9.,1.);
        double Z=Launch+Age*((4+Rand.FRand()*9)*Energy-4.905*Age);
        FVector C(135-Rand.FRand()*18-Age*Velocity,Side*(10+Age*(5+12*Rand.FRand()))+Age*Age*2,Z);
        if(Regional)C+=SprayWind*(.27*Age*Age);
        double Size=(.04+.21*Rand.FRand())*Energy*(1-.5*Age);
        if(Z<0||Size<.04)continue;
        int StartDrop=Drops.Num();
        for(FVector V : {FVector(-1,0,0),FVector(1,Side,0),FVector(0,0,1.7)}){
            Drops.Add((C+V*Size)*100);
            Spray.Emplace(-2,Age);
        }
        Indices.Append({StartDrop,StartDrop+1,StartDrop+2});
    }
    if(Drops.Num())Ocean->CreateMeshSection(1,Drops,Indices,{},{},{},Spray,{},{},{},false);
    else if(Ocean->GetNumSections()>1)Ocean->ClearMeshSection(1);
    if(First) Ocean->CreateMeshSection(0,Grid,Faces,{},XY,Slope,State,Motion,{},{},false);
    else Ocean->UpdateMeshSection(0,Grid,{},XY,Slope,State,Motion,{},{});
}
