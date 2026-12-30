#include "SpectralSea.h"
#include "MarineEnvironment.h"

namespace
{
constexpr double Tau=6.283185307179586;
FVector2f Product(FVector2f A,FVector2f B)
{
    return {A.X*B.X-A.Y*B.Y,A.X*B.Y+A.Y*B.X};
}
FVector2f TimesI(FVector2f A){return {-A.Y,A.X};}
}

FSpectralSea::FSpectralSea()
{
    for(int I=0;I<N;I++){
        Reverse[I]=0;
        for(int B=1;B<N;B*=2)Reverse[I]=Reverse[I]*2+((I&B)!=0);
        if(I<N/2)Roots[I]=FVector2f(cos(Tau*I/N),sin(Tau*I/N));
    }
    FRandomStream Random(Trident::Seed);
    FRandomStream RegionalSeed(271918);
    // Independent directional JONSWAP-shaped systems, SI units. Convert
    // S(omega) d-omega d-theta into density on a Cartesian k lattice.
    auto Init=[&](FLayer& Layer,double Span,double Period,double Direction,double Spread,
                  double MinLength,double MaxLength){
        Layer.Span=Span;
        Layer.Field.SetNumUninitialized(N*N);
        const double Peak=Tau/Period;
        double Energy=0;
        for(int Y=-N/2+1;Y<N/2;Y++)
        for(int X=-N/2+1;X<N/2;X++){
            const double Radius=hypot(double(X),double(Y));
            if(Radius==0 || Radius>Span/MinLength || Radius<Span/MaxLength)continue;
            const double K=Tau*Radius/Span, Omega=sqrt(9.81*K);
            const double Alignment=(X*cos(Direction)+Y*sin(Direction))/Radius;
            auto IndexOf=[](int A,int B){return ((B+N)%N)*N+(A+N)%N;};
            const double Scatter=sqrt(-log(FMath::Max(1.e-8,double(RegionalSeed.FRand()))));
            Layer.Candidates.Add({IndexOf(X,Y),IndexOf(-X,-Y),Tau*X/Span,Tau*Y/Span,K,Omega,Tau*RegionalSeed.FRand(),Scatter});
            if(Alignment<=0)continue;
            const double Directional=pow(Alignment,Spread);
            if(Directional<.002)continue;
            const double Ratio=Omega/Peak;
            const double Bump=exp(-.5*FMath::Square((Ratio-1)/(Ratio<1?.07:.09)));
            const double Density=pow(Ratio,-5)*exp(-1.25*pow(Ratio,-4))*pow(3.3,Bump);
            const double Variance=Density*Directional*Omega/(2*K*K);
            if(Variance<1.e-10)continue;
            const double Weight=sqrt(-log(FMath::Max(1.e-8,double(Random.FRand())))*Variance);
            auto Bin=[](int A,int B){return ((B+N)%N)*N+(A+N)%N;};
            Layer.Modes.Add({Bin(X,Y),Bin(-X,-Y),Tau*X/Span,Tau*Y/Span,K,Omega,Tau*Random.FRand(),Weight});
            Energy+=Weight*Weight;
        }
        // A cosine contributes A^2/2 variance. Normalize each to unit Hs.
        for(auto& M:Layer.Modes)M.Weight/=sqrt(8*Energy);
    };
    Init(Layers[0],1792,12.4,1.01,16,82,700);
    Init(Layers[1],487,6.7,2.33,7,20,110);
    Init(Layers[2],131,3.1,2.08,4,5.4,24);
    UE_LOG(LogTemp,Display,TEXT("Spectral modes swell=%d wind=%d chop=%d"),
        Layers[0].Modes.Num(),Layers[1].Modes.Num(),Layers[2].Modes.Num());
}

void FSpectralSea::Transform(TArray<FSample>& Field) const
{
    // Radix-2 inverse FFT. Fourier series amplitudes already include normalization.
    for(int Axis=0;Axis<2;Axis++){
        const int Step=Axis?N:1;
        for(int Line=0;Line<N;Line++){
            FSample* Row=Field.GetData()+Line*(Axis?1:N);
            for(int I=0;I<N;I++)
                if(Reverse[I]>I)Swap(Row[I*Step],Row[Reverse[I]*Step]);
            for(int Half=1;Half<N;Half*=2)
            for(int Base=0;Base<N;Base+=2*Half)
            for(int J=0;J<Half;J++){
                FSample& A=Row[(Base+J)*Step];
                FSample& B=Row[(Base+J+Half)*Step];
                const FVector2f W=Roots[J*(N/(2*Half))];
                const FSample Odd={Product(B.Z,W),Product(B.Offset,W),Product(B.Gradient,W)};
                B=A-Odd;
                A=A+Odd;
            }
        }
    }
}

void FSpectralSea::Evaluate(FVector Map,FVector Forward,FVector Right,double Time,double Height,bool Render,const Trident::Sample* Air)
{
    Waves.Reset();
    const double Rough=FMath::Clamp(Height/6.4,0.,1.);
    const double Energy[]={.82-.22*Rough,.175+.214*Rough,.005+.006*Rough};
    for(int L=0;L<3;L++){
        FLayer& Layer=Layers[L];
        if(Render)FMemory::Memzero(Layer.Field.GetData(),N*N*sizeof(FSample));
        const auto& Modes=Air?Layer.Candidates:Layer.Modes;
        double Scale=Height*sqrt(Energy[L]);
        if(Air){
            // Reweight the same bins in place. Neither a turn nor a wind shift resets phase.
            const double Period=L==0?Air->SwellPeriod:L==1?Air->Values.Period:3.1;
            const auto From=Trident::AxisOf(L?Air->Values.WaveFrom:Air->SwellFrom);
            const double Spread=L==0?16.:L==1?5.+.4*Period:4.;
            double Sum=0;
            Layer.Amplitudes.Reset(Modes.Num());
            for(const auto& M:Modes){
                const double C=(-M.X*From.East+M.Y*From.North)/M.K;
                double A=0;
                if(C>0){
                    const double R=M.Omega*Period/Tau;
                    const double Bump=exp(-.5*FMath::Square((R-1)/(R<1?.07:.09)));
                    const double Density=pow(R,-5)*exp(-1.25*pow(R,-4))*pow(3.3,Bump);
                    A=M.Weight*sqrt(Density*pow(C,Spread)*M.Omega)/M.K;
                }
                Layer.Amplitudes.Add(A); Sum+=A*A;
            }
            Scale=(L?Air->WindSeaHs*sqrt(L==1?.97:.03):Air->SwellHs)/sqrt(FMath::Max(1.e-24,8*Sum));
        }
        int Id=0;
        for(const FMode& M:Modes){
            const double Phase=M.Seed-M.Omega*Time;
            const double Amp=(Air?Layer.Amplitudes[Id++]:M.Weight)*Scale;
            if(Amp<1.e-9)continue;
            const FVector K(M.X,M.Y,0);
            // Motion solver uses sine convention, mesh uses real cosine coefficients.
            Waves.Add({K|Forward,K|Right,Phase+(K|Map)+Tau*.25,Amp,M.Omega});
            if(!Render)continue;
            const FVector2f C=FVector2f(cos(Phase),sin(Phase))*float(.5*Amp);
            const FVector2f D=TimesI(C);
            const FVector2f G=D*float(M.X)+TimesI(D)*float(M.Y);
            const FVector2f Rev(D.X,-D.Y);
            const FVector2f H=Rev*float(M.X)+TimesI(Rev)*float(M.Y);
            const FVector2f Conj(C.X,-C.Y);
            Layer.Field[M.Bin]=Layer.Field[M.Bin]+FSample{C+D*float(M.K),G/float(M.K),G};
            Layer.Field[M.Mirror]=Layer.Field[M.Mirror]+FSample{Conj+TimesI(Conj)*float(M.K),H/float(M.K),H};
        }
        if(Render)Transform(Layer.Field);
    }
}

FSpectralSea::FSample FSpectralSea::FLayer::Lookup(double X,double Y) const
{
    const double U=X*N/Span,V=Y*N/Span;
    const int I=FMath::FloorToInt(U),J=FMath::FloorToInt(V);
    const float A=U-I,B=V-J;
    auto At=[&](int P,int Q)->const FSample&{return Field[(Q&(N-1))*N+(P&(N-1))];};
    return (At(I,J)*(1-A)+At(I+1,J)*A)*(1-B)+(At(I,J+1)*(1-A)+At(I+1,J+1)*A)*B;
}

FSpectralSea::FSample FSpectralSea::Sample(double X,double Y,double Radius) const
{
    FSample S=Layers[0].Lookup(X,Y);
    if(Radius<3500)S=S+Layers[1].Lookup(X,Y)*float(FMath::Clamp((3500-Radius)/2200,0.,1.));
    if(Radius<900)S=S+Layers[2].Lookup(X,Y)*float(FMath::Clamp((900-Radius)/550,0.,1.));
    return S;
}

bool FSpectralSea::Verify()
{
    Evaluate(FVector::ZeroVector,FVector::ForwardVector,FVector::RightVector,17.25,6.4,true);
    // Test both axes, conjugate signs and wrapped negative coordinates.
    for(const FLayer& Layer:Layers){
        double Sum=0,Variance=0;
        for(const FSample& S:Layer.Field){
            Sum+=S.Z.X;
            Variance+=S.Z.X*S.Z.X;
        }
        if(!FMath::IsFinite(Variance)||Variance<=0||FMath::Abs(Sum)>1.e-2)return false;
        for(int I : {-31,0,19}){
            double X=I*Layer.Span/N,Y=(I+4)*Layer.Span/N;
            const auto S=Layer.Lookup(X,Y);
            double Z=0,C=0,Dx=0,Dy=0,Gx=0,Gy=0;
            for(const auto& M:Layer.Modes){
                const double P=M.Seed-M.Omega*17.25+M.X*X+M.Y*Y;
                const double A=M.Weight*cos(P),B=-M.Weight*sin(P);
                Z+=A; C+=M.K*A; Dx+=B*M.X/M.K; Dy+=B*M.Y/M.K; Gx+=B*M.X; Gy+=B*M.Y;
            }
            // Reference run uses Hs=6.4 at t=17.25.
            const double Scale=6.4*sqrt(&Layer==Layers?.60:(&Layer==Layers+1?.389:.011));
            Z*=Scale; C*=Scale; Dx*=Scale; Dy*=Scale; Gx*=Scale; Gy*=Scale;
            if(FMath::Abs(Variance/(N*N)-Scale*Scale/16)>1.e-5)return false;
            if(S.Z.ContainsNaN()||S.Offset.ContainsNaN()||S.Gradient.ContainsNaN()||FMath::Abs(Z-S.Z.X)>1.e-4||
               FMath::Abs(C-S.Z.Y)>1.e-4||FMath::Abs(Dx-S.Offset.X)>1.e-4||
               FMath::Abs(Dy-S.Offset.Y)>1.e-4||FMath::Abs(Gx-S.Gradient.X)>1.e-4||
               FMath::Abs(Gy-S.Gradient.Y)>1.e-4)return false;
        }
    }
    // With no swell, reverse the wind and shift the peak while retaining every phase seed.
    Trident::Sample TestSea;
    TestSea.WindSeaHs=2.;
    TestSea.SwellPeriod=12;
    double Previous=0;
    for(int J:{0,1}){
        TestSea.Values.WaveFrom=J?270:90;
        TestSea.Values.Period=J?8:5;
        Evaluate(FVector::ZeroVector,FVector::ForwardVector,FVector::RightVector,17.25,2,true,&TestSea);
        double Direction=0,Frequency=0,Energy=0;
        for(const auto& Mode:Waves){
            Direction+=Mode.X*Mode.A*Mode.A;
            Frequency+=Mode.Omega*Mode.A*Mode.A;
            Energy+=Mode.A*Mode.A;
        }
        if(fabs(8*Energy-4)>1.e-6||(J?Direction<=0:Direction>=0)||(J&&Frequency>=Previous))return false;
        Previous=Frequency;
        const auto Center=Sample(0,0,0);
        double Direct=0;
        for(const auto& Mode:Waves)Direct+=Mode.A*sin(Mode.Phase);
        if(fabs(Direct-Center.Z.X)>1.e-4)return false;
    }
    return true;
}
