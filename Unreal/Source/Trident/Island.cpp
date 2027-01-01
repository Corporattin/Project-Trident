#include "WorldStudy.h"
#include "WakeSession.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SpectralSea.h"

namespace OrraView
{
const FVector Anchor(0,0,9500000);
FVector Delta(FVector2D A,FVector2D B){return {(A.X-B.X)*94500,(B.Y-A.Y)*110900,0};}
struct Batch
{
    TArray<FVector> V,N;
    TArray<int32> T;
    TArray<FColor> C;
    int Add(FVector P,FColor Color,FVector Normal=FVector::UpVector){
        C.Add(Color);N.Add(Normal);return V.Add(P*100.);
    }
    void Quad(FVector A,FVector B,FVector D,FVector E,FColor Color){
        const auto Normal=((D-A)^(B-A)).GetSafeNormal();
        int I=Add(A,Color,Normal);Add(B,Color,Normal);Add(D,Color,Normal);Add(E,Color,Normal);
        T.Append({I,I+1,I+2,I,I+2,I+3});
    }
    void Beam(FVector A,FVector B,double R,FColor Color){
        const FVector D=(B-A).GetSafeNormal();
        const FVector U=(D^(FMath::Abs(D.Z)>.9?FVector::ForwardVector:FVector::UpVector)).GetSafeNormal()*R;
        const FVector Cross=D^U;
        Quad(A-U-Cross,A+U-Cross,B+U-Cross,B-U-Cross,Color);
        Quad(A+U-Cross,A+U+Cross,B+U+Cross,B+U-Cross,Color);
        Quad(A+U+Cross,A-U+Cross,B-U+Cross,B+U+Cross,Color);
        Quad(A-U+Cross,A-U-Cross,B-U-Cross,B-U+Cross,Color);
    }
    void Prism(FVector O,double W,double B,double H,FColor Color,int Count=4,double Roof=1){
        const auto Top=O+FVector(0,0,H);
        for(int I=0;I<Count;++I){
            const double A=2*PI*I/Count+PI*.25,D=A+2*PI/Count;
            FVector U(W*cos(A),B*sin(A),0),Q(W*cos(D),B*sin(D),0);
            Quad(O+Q,O+U,Top+U*Roof,Top+Q*Roof,Color);
            Quad(Top,Top+Q*Roof,Top+U*Roof,Top,Color);
        }
    }
};
}

void AStudyPawn::BuildIsland(FVector2D Origin)
{
    using namespace OrraView;
    const double Started=FPlatformTime::Seconds();
    LandOrigin=Origin;
    Batch M;
    const auto& Region=OnBridge?Live->Region:Theatre.Data;
    auto At=[&](double X,double Y){return Region.Height(Origin+FVector2D(X/94500,-Y/110900));};
    // A dense central grid expands smoothly towards the horizon.
    auto Radius=[](int I){return I*45.+FMath::Sign(I)*FMath::Pow(FMath::Abs(I)/188.,5)*30500.;};
    const FColor Sand(134,120,82),Pine(16,43,20),Stone(69,69,62);
    const FColor Cement(118,122,120),Rust(126,48,29),Paint(199,191,165),Ochre(225,137,31);
    PortSites.Reset();
    auto& Ports=PortSites;
    for(const auto& L:Region.Lanes){
        if(!L.Service)continue;
        FVector P=Delta(L.Fix.Last(),Origin);
        if(P.Size()>22000)continue;
        double Best=1.e9;
        FVector Dock;
        for(int I=-55;I<=55;++I)for(int J=-55;J<=55;++J){
            FVector G=P+FVector(I*68,J*68,0);
            double Z=At(G.X,G.Y);
            double Cost=(G-P).Size()+Z*4;
            if(Z>=0&&Z<25&&Cost<Best){Best=Cost;Dock=G;}
        }
        if(Best>=1.e9||Ports.ContainsByPredicate([&](FVector A){return (A-Dock).Size()<250;}))continue;
        Ports.Add(Dock);
        const auto Out=(P-Dock).GetSafeNormal(),Side=FVector(-Out.Y,Out.X,0);
        auto D=[&](double U,double V,double Z){return Dock+Side*U+Out*V+FVector(0,0,Z);};
        const FColor Slate(40,47,50),Steel(75,95,108);
        auto Deck=[&](double A,double B,double U,double V,double Z,FColor C){
            M.Quad(D(A,B,Z),D(U,B,Z),D(U,V,Z),D(A,V,Z),C);
        };
        Deck(-285,-195,285,144,6,Slate);
        Deck(-285,87,285,144,6.1,Cement);
        M.Quad(D(-285,144,-14),D(-285,144,6),D(285,144,6),D(285,144,-14),Slate);
        for(int I=-27;I<=27;++I){
            M.Beam(D(I*10,145,-5),D(I*10,145,7),1.4,Slate);
            Deck(I*10,72,I*10+6,72.55,6.25,Paint);
        }
        for(int J=-2;J<=2;++J){
            const double U=J*108;
            for(double E:{-10.,10.}){
                for(double V:{101.,132.})M.Beam(D(U+E,V,6),D(U+E*.6,V,43),1.4,Ochre);
                M.Beam(D(U+E*.6,73,42),D(U+E*.6,204,42),1.55,Ochre);
                M.Beam(D(U+E*.6,109,42),D(U+E*.6,118,71),1.,Ochre);
                for(double V:{79.,159.,201.})M.Beam(D(U+E*.6,118,71),D(U+E*.6,V,43),.42,Steel);
                M.Beam(D(U+E,101,21),D(U+E,132,21),1.2,Ochre);
            }
            M.Prism(D(U,80,41),10,10,7,Paint);
            M.Beam(D(U-9,118,70),D(U+9,118,70),1.6,Ochre);
            M.Beam(D(U,160,42),D(U,160,19),.45,Slate);
            M.Beam(D(U-5,160,19),D(U+5,160,19),1.2,Ochre);
        }
        FRandomStream PortRandom(542);
        const FColor Cargo[]={Steel,Rust,FColor(22,53,78),FColor(24,63,45),Cement};
        for(int J=-17;J<=17;J++)for(int K=-5;K<=6;K++){
            if(J%6==0||K==0)continue;
            const int Count=PortRandom.RandRange(1,4);
            for(int F=0;F<Count;++F)M.Beam(D(J*15-6,K*9,7.4+F*2.7),D(J*15+6,K*9,7.4+F*2.7),1.28,Cargo[PortRandom.RandRange(0,4)]);
        }
        for(int I=-4;I<=4;++I){
            auto Pile=D(I*53,-112,-20);
            M.Prism(Pile,21,21,49,Paint,16);
            M.Prism(Pile+FVector(0,0,48),21.5,21.5,2,Steel,16);
            if(I==2||I==3){
                auto Stack=D(I*53,-155,4);
                M.Prism(Stack,5,5,102,Rust,10,.76);
                for(int J=0;J<3;++J)M.Prism(Stack+FVector(0,0,67+J*13),4.25,4.25,6,Paint,10);
            }
        }
    }
    constexpr int WidthV=377;
    TArray<int> Rows; Rows.Init(-1,WidthV*WidthV);
    for(int J=-188;J<=188;++J)for(int I=-188;I<=188;++I){
        const double X=Radius(I),Y=Radius(J),Z=At(X,Y);
        if(Z< -420)continue;
        const double Dist=hypot(X,Y);
        const double Rough=FMath::PerlinNoise2D(FVector2D(X+Origin.X*94500,Y-Origin.Y*110900)*.012);
        const double Alt=Z+Rough*FMath::Clamp(.12*Z,1.,21.)-Dist*Dist/12742000;
        const FVector P(X,Y,Alt);
        const FVector Normal=FVector(At(X-46,Y)-At(X+46,Y),At(X,Y-46)-At(X,Y+46),92).GetSafeNormal();
        FColor Shade=Z<3?Sand:(Z>1150||Normal.Z<.73)?Stone:FColor(17+11*Rough,46+26*Rough,18+9*Rough);
        const int Id=(J+188)*WidthV+I+188;
        Rows[Id]=M.Add(P,Shade,Normal);
        if(I>-188&&J>-188){
            int A=Rows[Id-WidthV-1],B=Rows[Id-1],C=Rows[Id-WidthV],D=Rows[Id];
            if(A>=0&&B>=0&&C>=0)M.T.Append({A,B,C});
            if(B>=0&&C>=0)M.T.Append({C,B,D});
        }
        if(Dist>8500||Z<5||Z>850)continue;
        FRandomStream Random(int((Origin.X+X/94500)*100000)^int((Origin.Y-Y/110900)*100000)*7919);
        bool Town=Ports.ContainsByPredicate([&](FVector A){return (A-P).Size()<1300;});
        if(Town&&Normal.Z>.84&&Z<170&&Random.FRand()<.78){
            const double B=Random.FRandRange(9,22),W=Random.FRandRange(9,20),H=Random.FRandRange(7,25);
            const auto Home=P+FVector(Random.FRandRange(-6,6),Random.FRandRange(-6,6),-6);
            if(!Ports.ContainsByPredicate([&](FVector Dock){return (Home-Dock).Size()<312;})){
                M.Prism(Home,W,B,H+7,Random.FRand()<.6?Paint:Cement);
                for(int K=9;K<H+5;K+=4)M.Prism(Home+FVector(0,0,K),W+.08,B+.08,1.45,FColor(26,42,49));
                M.Prism(Home+FVector(0,0,H+7),W+1,B+1,3,Random.FRand()<.6?Rust:Stone,4,.65);
            }
        }else if(Random.FRand()<.39&&Normal.Z>.83){
            M.Prism(P-FVector(0,0,4),12,12,Random.FRandRange(17,33),Pine,4,.05);
        }
    }
    if(!Island){
        Island=NewObject<UProceduralMeshComponent>(this);
        Island->SetAbsolute(true,true,true);Island->RegisterComponent();Island->SetCastShadow(false);
        auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M_TridentFleet.M_TridentFleet"));
#if WITH_EDITOR
        Base->EnsureIsComplete();
#endif
        Island->SetMaterial(0,UMaterialInstanceDynamic::Create(Base,this));
    }
    Island->ClearAllMeshSections();
    if(!M.T.IsEmpty())Island->CreateMeshSection(0,M.V,M.T,M.N,{},M.C,{},false);
    UE_LOG(LogTemp,Display,TEXT("ORRA local terrain %d triangles %d ports %.2f ms"),M.T.Num()/3,Ports.Num(),1000*(FPlatformTime::Seconds()-Started));
}

void AStudyPawn::LeaveLocal()
{
    PortView=false;Theatre.Local=false;LastOceanTime=-1;
    if(Island)Island->SetVisibility(false);
    for(auto& Pair:LocalHulls)Pair.Value->SetVisibility(false);
    Ship->SetVisibility(true);
    if(Ocean)Ocean->SetVisibility(false);
}

void AStudyPawn::LocalView()
{
    using namespace OrraView;
    auto& Z=Theatre;
    const auto P=OnBridge?Live->Fix(Live->State.Ships[Live->State.Unit].Miles):Z.Focus();
    const auto& Trip=OnBridge?*Live->Target(Live->Index()):Z.Data.Voyages[Z.Selected];
    Pacific::Weather W;
    const auto& Waters=OnBridge?Live->Region:Z.Data;
    if(!Waters.Coastal(P,Z.Hour,W)){LeaveLocal();return;}
    const double Noon=cos((Z.Hour+P.X/15.-12)*PI/12);
    auto& A=LocalAir;
    A.Daylight=FMath::Clamp(.12+.88*Noon,0.,1.);
    A.ValidUtc=FDateTime(2017,10,6).ToUnixTimestamp()+Z.Hour*3600;
    A.Values.Hs=W.Hs;A.Values.Period=W.Period;
    A.Values.WaveFrom=Trident::BearingOf({-W.Swell.X,-W.Swell.Y});
    A.SwellFrom=A.Values.WaveFrom;A.SwellPeriod=W.Period*1.18;
    A.SwellHs=W.Hs*.8;A.WindSeaHs=W.Hs*.6;
    A.Cloud=W.Cloud*.01;A.Rain=W.Rain;A.Visibility=36000./(1+.55*W.Rain);
    A.Wind=Trident::Flow{W.Wind.X,W.Wind.Y};A.Current=Trident::Flow{W.Current.X,W.Current.Y};
    auto& N=LocalHelm;
    FVector2D Dir;
    Trip.Position(Z.Hour,Dir);
    if(OnBridge){
        const double M=Live->State.Ships[Live->State.Unit].Miles;
        Dir=Live->Fix(M+.1)-Live->Fix(M-.1);
    }
    const auto F=Delta(Dir,{}).GetSafeNormal();
    N.Fix={P.X,P.Y};N.Heading=Trident::BearingOf({F.X,-F.Y});
    N.Set=*A.Current;
    const FVector Velocity=OnBridge?F*(Live->State.Ships[Live->State.Unit].Knots*.514444):
        Delta(Trip.Position(Z.Hour+1./3600,Dir),P);
    N.Ground={Velocity.X,-Velocity.Y};N.Speed=Velocity.Size();
    const auto Pos=Delta(P,{154,32});N.WaterPath={Pos.X,-Pos.Y};
    const double Angle=Z.Orbit+(Z.Steady?0:F.Rotation().Yaw);
    const auto Offset=FRotator(Z.Pitch,Angle,0).Vector()*Z.Range;
    Observer=F.Rotation().UnrotateVector(Offset);
    UpdateOcean(Anchor,F,FVector::UpVector);
    Ship->SetVisibility(false);
    if(!Island||Delta(P,LandOrigin).Size()>1900)BuildIsland(P);
    Island->SetVisibility(true);
    Island->SetWorldLocation(Anchor+100*Delta(LandOrigin,P));
    const FLinearColor Tint=FMath::Lerp(FLinearColor(.52,.69,.84),FLinearColor(.105,.14,.18),float(*A.Cloud))*float(.115+.885*A.Daylight);
    auto Haze=[&](UProceduralMeshComponent* Mesh){
        for(int I=0;I<Mesh->GetNumMaterials();++I)if(auto* Mat=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(I))){
            Mat->SetVectorParameterValue(TEXT("Haze"),Tint);
            Mat->SetVectorParameterValue(TEXT("Loss"),FLinearColor(3.912/ *A.Visibility,0,0));
        }
    };
    Haze(Island);
    for(auto& Pair:LocalHulls)Pair.Value->SetVisibility(false);
    for(const auto& V:Waters.Voyages){
        if(!V.Active(Z.Hour))continue;
        if(OnBridge){
            double VisualRange=0;
            if(V.Id!=Trip.Id||!Live->Sight(Live->State,Live->Index(),VisualRange))continue;
        }
        const auto DeltaM=Delta(V.Position(Z.Hour,Dir),P);
        if(DeltaM.Size()>10500)continue;
        auto& Body=LocalHulls.FindOrAdd(V.Id);
        if(!Body){
            const TCHAR* Types[]={TEXT("passenger"),TEXT("roro"),TEXT("container"),TEXT("bulk"),TEXT("tanker"),TEXT("tanker"),TEXT("feeder"),TEXT("coaster"),TEXT("feeder"),TEXT("container"),TEXT("lng"),TEXT("fishing"),TEXT("roro")};
            Body=NewObject<UProceduralMeshComponent>(this);
            if(!LoadModel(Body,FString(TEXT("Fleet_"))+Types[V.Route]+TEXT(".dat"))){Problem=TEXT("Missing Orra hull");return;}
        }
        Haze(Body);
        const auto Basis=Delta(Dir,{}).Rotation().Quaternion();
        Body->SetWorldLocationAndRotation(Anchor+100*(DeltaM+FVector(0,0,Heave-DeltaM.SizeSquared()/12742000)),Basis*FRotator(Pitch,0,-Roll).Quaternion());
        Body->SetVisibility(true);
    }
    for(auto It=LocalHulls.CreateIterator();It;++It)if(!It.Value()->IsVisible()){
        It.Value()->DestroyComponent();It.RemoveCurrent();
    }
    if(PortView&&PortSites.Num()){
        FVector Site=PortSites[0]+Delta(LandOrigin,P);
        for(auto& Dock:PortSites){
            const FVector Next=Dock+Delta(LandOrigin,P);
            if(Next.Size()<Site.Size())Site=Next;
        }
        const auto Camera=Site-Site.GetSafeNormal()*Z.Range*1.5+FVector(0,0,Z.Range*.43);
        SetActorLocationAndRotation(Anchor+Camera*100,(Site-Camera).Rotation());
    }else SetActorLocationAndRotation(Anchor+Offset*100,(-Offset).Rotation());
}
