#include "Pacific.h"
#include "Offshore.h"
#include "Algo/BinarySearch.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"

namespace Pacific
{
bool Region::Contains(FVector2D P) const
{
    return Offshore::Orra().Contains(P.X,P.Y);
}
bool Region::At(FVector2D P,double Hour,Weather& Out) const
{
    if(!Contains(P)||!(Hour>=0&&Hour<=Offshore::Orra().Hours)||Fields.Num()!=120*49*8)return false;
    const double X=(P.X-152.5)*2,Y=(33.5-P.Y)*2;
    const int I=int(X),J=int(Y),H=FMath::Min(int(Hour),118);
    Out={};
    for(int T=0;T<2;++T)for(int B=0;B<2;++B)for(int A=0;A<2;++A){
        const double W=(T?Hour-H:1-(Hour-H))*(B?Y-J:1-(Y-J))*(A?X-I:1-(X-I));
        const float* F=&Fields[8*((H+T)*49+(J+B)*7+I+A)];
        // Wind and wave bearings are reported FROM. Resolve directions before blending.
        auto Toward=[](float Angle){
            const double R=FMath::DegreesToRadians(double(Angle));
            return FVector2D(-sin(R),-cos(R));
        };
        Out.Wind+=Toward(F[1])*(W*F[0]);
        Out.Pressure+=W*F[2]; Out.Rain+=W*F[3]; Out.Cloud+=W*F[4];
        Out.Hs+=W*F[5]; Out.Period+=W*F[6]; Out.Swell+=Toward(F[7])*W;
    }
    return true;
}

bool Region::Clear(FVector2D A,FVector2D B,double Draft,double Start,double End) const
{
    if(!Contains(A)||!Contains(B)||!(Draft>0&&Draft<=30&&Start>=0&&End>=Start&&End<=119)
       ||Elevation.Num()!=1440*1200||Fields.Num()!=120*49*8)return false;
    // At most half a cell per step, plus roughly 1 km of offshore margin.
    const int N=1+int((B-A).Size()*960);
    for(int I=0;I<=N;++I){
        const auto P=A+(B-A)*(double(I)/N);
        const int X=int((P.X-152.5)*480),Y=int((33.25-P.Y)*480);
        if(X<5||Y<5||X>=1435||Y>=1195)return false;
        for(int K=Y-5;K<=Y+5;++K)for(int L=X-5;L<=X+5;++L)
            if(Elevation[K*1440+L]>-Draft-8)return false;
    }
    return true;
}

FVector2D Track::Position(double Hour,FVector2D& Direction) const
{
    const int K=FMath::Clamp(Algo::UpperBound(Times,Hour),1,Times.Num()-1);
    Direction=Points[K]-Points[K-1];
    return Points[K-1]+Direction*FMath::Clamp((Hour-Times[K-1])/(Times[K]-Times[K-1]),0.,1.);
}

bool Region::Schedule()
{
    Voyages.Reset();
    for(int R=0;R<Lanes.Num();++R){
        const auto& L=Lanes[R];
        if(L.Fix.Num()<2||L.Speed<5||L.Interval<1||L.First<0||L.Service<0)return false;
        for(int K=1;K<L.Fix.Num();++K)
            if(!Clear(L.Fix[K-1],L.Fix[K],L.Draft,0,119)){UE_LOG(LogTemp,Warning,TEXT("Unsafe leg %d %d"),R,K);return false;}
        for(double Departure=L.First;Departure<=100;Departure+=L.Interval){
            Track V;V.Route=R; V.Id=42001+Voyages.Num();
            V.Times.Add(Departure);
            Voyages.Add(MoveTemp(V));
        }
    }
    Voyages.Sort([](const Track& A,const Track& B){
        return A.Times[0]==B.Times[0]?A.Id<B.Id:A.Times[0]<B.Times[0];
    });
    // Allocate collision-free windows before release. A delayed departure gets new forcing.
    for(int Index=0;Index<Voyages.Num();++Index){
        auto& V=Voyages[Index];
        const auto& L=Lanes[V.Route];
        const double Planned=V.Times[0];
        bool Accepted=false;
        for(int Slot=0;Slot<120&&!Accepted;++Slot){
            V.Delay=Slot/12.;
            double T=Planned+V.Delay;
            V.Points.Reset(); V.Times.Reset();
            V.Points.Add(L.Fix[0]);V.Times.Add(T);
            for(int K=1;K<L.Fix.Num();++K){
                const auto A=L.Fix[K-1],B=L.Fix[K];
                const FVector2D Leg((B.X-A.X)*60.1*cos((A.Y+B.Y)*PI/360),(B.Y-A.Y)*59.88);
                const bool Approach=L.Service>0&&K==L.Fix.Num()-1;
                const int N=1+int(Leg.Size()/(Approach?.25:2.5));
                if(Leg.Size()<.01)return false;
                for(int I=0;I<N;++I){
                    Weather W;
                    if(!Coastal(V.Points.Last(),T,W))return false;
                    const auto Axis=Leg.GetSafeNormal();
                    const double Head=.5-.5*FVector2D::DotProduct(W.Swell.GetSafeNormal(),Axis);
                    const double Loss=FMath::Clamp((W.Hs-1.4)*(.02+.062*Head)*(L.Draft<8?1.45:1.),0.,.36);
                    double Speed=L.Speed*(1-Loss);
                    if(Approach)Speed=FMath::Min(Speed,2.+5.*(N-I)/N);
                    Speed+=1.94384*FVector2D::DotProduct(Axis,W.Current);
                    T+=Leg.Size()/(N*FMath::Max(1.,Speed));
                    V.Points.Add(A+(B-A)*(double(I+1)/N));V.Times.Add(T);
                }
            }
            V.Dock=T;V.Free=T+L.Service;
            if(V.Free>119)return false;
            Accepted=true;
            for(int J=0;J<Index;++J)if(Conflict(V,Voyages[J])){Accepted=false;break;}
        }
        if(!Accepted){UE_LOG(LogTemp,Warning,TEXT("Window conflict %d"),Index);return false;}
    }
    Voyages.Sort([](const Track& A,const Track& B){
        return A.Dock==B.Dock?A.Id<B.Id:A.Dock<B.Dock;
    });
    return !Voyages.IsEmpty();
}

FString Region::Install(const FString& Folder,TArray<uint8>& Image)
{
    TArray<uint8> Index;
    auto Digest=[](const TArray<uint8>& B){return FSHA1::HashBuffer(B.GetData(),B.Num()).ToString().ToUpper();};
    if(IFileManager::Get().FileSize(*(Folder/TEXT("Orra.pack")))!=285||!FFileHelper::LoadFileToArray(Index,*(Folder/TEXT("Orra.pack")))||
       Digest(Index)!=TEXT("2C0D31E9AEBB7AB6529C57F4489CFCFF9EC6C197"))
        return TEXT("Orra revision 1 missing or incomplete. Restore the offline pack.");
    Index.Add(0);
    TArray<FString> Rows;
    FString(UTF8_TO_TCHAR(Index.GetData())).ParseIntoArrayLines(Rows);
    Region Candidate;
    TArray<uint8> Pixels;
    for(int I=1;I<Rows.Num();++I){
        TArray<FString> Parts;Rows[I].ParseIntoArray(Parts,TEXT(","));
        TArray<uint8> Bytes;
        const FString File=Folder/Parts[0];
        if(IFileManager::Get().FileSize(*File)!=FCString::Atoi(*Parts[1])||
           !FFileHelper::LoadFileToArray(Bytes,*File)||Digest(Bytes)!=Parts[2].ToUpper())
            return FString(TEXT("Restore the matching Orra file    /    "))+Parts[0];
        if(I==1){
            Candidate.Elevation.SetNumUninitialized(1440*1200);
            if(!FCompression::UncompressMemory(NAME_Zlib,Candidate.Elevation.GetData(),1440*1200*2,Bytes.GetData(),Bytes.Num()))
                return TEXT("Restore Orra relief.");
        }else if(I==2)Pixels=MoveTemp(Bytes);
        else if(I==3){
            Candidate.Fields.SetNumUninitialized(120*49*8);
            FMemory::Memcpy(Candidate.Fields.GetData(),Bytes.GetData(),Bytes.Num());
        }else{
            Bytes.Add(0);
            TArray<FString> Lines;
            FString(UTF8_TO_TCHAR(Bytes.GetData())).ParseIntoArrayLines(Lines);
            for(const FString& Line:Lines){
                TArray<FString> F;Line.ParseIntoArray(F,TEXT(","));
                Lane L;
                L.Destination=F[0];L.Kind=F[1];L.Speed=FCString::Atod(*F[2]);L.Draft=FCString::Atod(*F[3]);
                L.First=FCString::Atod(*F[4]);L.Interval=FCString::Atod(*F[5]);L.Service=FCString::Atod(*F[6]);
                for(int K=7;K<F.Num();K+=2)L.Fix.Emplace(FCString::Atod(*F[K]),FCString::Atod(*F[K+1]));
                Candidate.Lanes.Add(MoveTemp(L));
            }
        }
    }
    // Offshore pilot stations, pinned to the fictional relief for revision 1.
    for(auto& L:Candidate.Lanes){
        auto Station=[&](double U,double V){L.Fix.Emplace(152.5+U/240.,33.25-V/240.);};
        if(L.Destination==TEXT("East Haven"))Station(466,404);
        if(L.Destination==TEXT("Lydon Roads"))Station(458,303);
        if(L.Destination==TEXT("Cape Sora"))Station(290,178);
        if(L.Destination==TEXT("Veyra Sound"))Station(480,212);
        if(L.Destination==TEXT("Narrows"))Station(228,348);
        if(L.Service==0)L.Interval*=.75;
    }
    if(!Candidate.Schedule())return TEXT("Invalid route or service window. Restore Orra revision 1.");
    *this=MoveTemp(Candidate);
    Image=MoveTemp(Pixels);
    return {};
}
void Chart::Select(int Delta)
{
    const int N=Data.Voyages.Num();
    for(int K=0;K<N;++K){
        Selected=(Selected+Delta+N)%N;
        if(Data.Voyages[Selected].Active(Hour))return;
    }
}
FVector2D Chart::Focus() const
{
    FVector2D Dir;
    return Data.Voyages[Selected].Position(Hour,Dir);
}
void Chart::Advance(double Dt)
{
    if(Running)Hour=FMath::Min(96.,Hour+Dt*Rate);
    if(Hour>=96)Running=false;
    if(!Data.Voyages[Selected].Active(Hour))Select(1);
    if(Follow)Center=Focus();
}
}
