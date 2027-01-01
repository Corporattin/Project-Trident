#include "WorldStudy.h"
#include "Offshore.h"
#include "UnrealClient.h"
#include "Misc/FileHelper.h"

namespace Pacific
{
static bool Audit(const Region& D)
{
    const FVector2D Sea(155.3,32);
    Weather W;
    if(!D.At(Sea,119,W)||D.At(Sea,119+1./3600,W)||!D.At({154,32},0,W)||FMath::Abs(W.Hs-2.68)>.001||D.At(Sea,119.01,W)||
       D.At({179.9,32},30,W)||D.At({-179.9,32},30,W)||D.At({154,84},30,W)||
       D.Clear({152.6,32},{155.4,32},6,27,34)||D.Clear(Sea,Sea,5,110,120)||
       !D.Clear(Sea,Sea,5,110,119)||D.Lanes.Num()!=13||D.Voyages.Num()<150)return false;
    TSet<int> Seen;
    TMap<FString,double> Until;
    int Queued=0;
    for(const auto& V:D.Voyages){
        const auto& L=D.Lanes[V.Route];
        if(L.Kind==TEXT("Ferry")&&V.Free>26&&V.Times[0]<64){
            FVector2D Dir;
            const auto P=V.Position(V.Times[0]+1,Dir);
            if(!D.Coastal(P,V.Times[0]+1,W))return false;
            UE_LOG(LogTemp,Display,TEXT("ORRA passenger %d departure %.4f dock %.4f free %.4f after 1h %.5f %.5f Hs %.2f"),V.Id,V.Times[0],V.Dock,V.Free,P.X,P.Y,W.Hs);
        }
        if(Seen.Contains(V.Id)||V.Free>119||V.Dock<V.Times.Last())return false;
        for(const auto& Other:D.Voyages)if(Other.Id<V.Id&&Region::Conflict(V,Other))return false;
        Seen.Add(V.Id);
        if(L.Service>0){
            if(V.Dock<Until.FindOrAdd(L.Destination))return false;
            Until[L.Destination]=V.Free;
            Queued+=V.Delay>0;
        }
        for(int K=1;K<V.Points.Num();++K){
            if(V.Times[K]<=V.Times[K-1]||!D.Clear(V.Points[K-1],V.Points[K],L.Draft,V.Times[K-1],V.Times[K]))return false;
        }
    }
    if(Offshore::Resolve(TEXT("orra.1"),false)||Offshore::Resolve(TEXT("caribbean.1"),true)||
       !Offshore::Resolve(TEXT("orra.1"),true)||!Offshore::Resolve(TEXT("caribbean.1"),false)||
       Offshore::Resolve(TEXT("orra.2"),true))return false;
    Region Partial;
    TArray<uint8> Picture;
    const auto Temp=FPaths::ProjectSavedDir()/TEXT("PacificCheck/Incomplete");
    IFileManager::Get().MakeDirectory(*Temp,true);
    if(IFileManager::Get().Copy(*(Temp/TEXT("Orra.pack")),*(FPaths::ProjectContentDir()/TEXT("Campaigns/Orra.pack")))!=COPY_OK)return false;
    if(Partial.Install(Temp,Picture).IsEmpty()||Partial.Install(Temp/TEXT("Absent"),Picture).IsEmpty()||Partial.Voyages.Num())return false;
    const auto Clean=FPaths::ProjectSavedDir()/TEXT("PacificCheck/Clean");
    IFileManager::Get().MakeDirectory(*Clean,true);
    for(const TCHAR* File:{TEXT("Orra.pack"),TEXT("Orra.z"),TEXT("Orra.png"),TEXT("Pacific.f32"),TEXT("Orra.csv")}){
        if(IFileManager::Get().Copy(*(Clean/File),*(FPaths::ProjectContentDir()/TEXT("Campaigns")/File))!=COPY_OK)return false;
    }
    if(!Partial.Install(Clean,Picture).IsEmpty()||Partial.Voyages.Num()!=D.Voyages.Num()||Picture.IsEmpty())return false;
    const int Count=Partial.Voyages.Num();
    if(Partial.Install(Temp,Picture).IsEmpty()||Partial.Voyages.Num()!=Count)return false;
    for(double H=27;H<=96;H+=.5){
        bool Any=false;
        for(const auto& V:D.Voyages)if(V.Active(H)){Any=true;break;}
        if(!Any)return false;
    }
    double Sum=0;
    const double Start=FPlatformTime::Seconds();
    for(int I=0;I<10000;++I){
        if(!D.At(Sea,27+(I%6000)*.01,W))return false;
        Sum+=W.Hs;
    }
    UE_LOG(LogTemp,Display,TEXT("ORRA verified %d unique trips %d queued. 10000 weather queries %.2f ms %.2f"),Seen.Num(),Queued,1000*(FPlatformTime::Seconds()-Start),Sum);
    return Sum>0;
}
}

void AStudyPawn::PacificStep()
{
    if(FScreenshotRequest::IsScreenshotRequested())return;
    auto Key=[&](FKey K){ReadControls(0,K);};
    auto Check=[&](bool Pass){
        if(!Pass){
            UE_LOG(LogTemp,Error,TEXT("ORRA failed step %d %s"),Step,*Theatre.Error);
            FPlatformMisc::RequestExitWithStatus(false,1);
        }
        return Pass;
    };
    auto& Z=Theatre;
    if(!Step){
        Key(EKeys::X);Key(EKeys::M);
        if(!Check(Z.Open&&!Sim->Running&&Pacific::Audit(Z.Data)))return;
    }
    if(PacificFilm){
        // Fixed display sampling only. Positions always come from the same voyage timetable.
        if(Step>=432){
            UE_LOG(LogTemp,Display,TEXT("ORRA film passed"));
            FPlatformMisc::RequestExit(false);return;
        }
        if(Step==0||Step==144||Step==288){
            Z.Hour=Step==0?27:Step==144?30.1:55;
            const int Route=Step==0?2:Step==144?0:10;
            for(int I=0;I<Z.Data.Voyages.Num();++I){
                const auto& V=Z.Data.Voyages[I];
                if(V.Route==Route&&V.Active(Z.Hour)&&Z.Hour<V.Times.Last())Z.Selected=I;
            }
            Z.Rate=Step==144?.25:1;
            Z.Running=true;
        }
        if(Step==144)Key(EKeys::V);
        if(Step==288){Key(EKeys::W);Key(EKeys::L);Z.Follow=false;Z.Center={154,32};}
        if(Step>=144&&Step<288){
            Z.Zoom=1+2.3*FMath::SmoothStep(0.,36.,double(FMath::Min(Step-144,287-Step)));
        }
        ReadControls(1.f/18,EKeys::F12);
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Orra%04d.png"),Step),false,false);
    }else{
        auto Shot=[](const TCHAR* Name){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/(FString(TEXT("Pacific"))+Name+TEXT(".png")),false,false);};
        switch(Step){
        case 0:Shot(TEXT("Map"));break;
        case 1:{
            const int Prev=Z.Selected;
            Key(EKeys::SpaceBar);ReadControls(.5,EKeys::F12);Key(EKeys::SpaceBar);
            Key(EKeys::Tab);Key(EKeys::Up);Key(EKeys::Up);
            if(!Check(Z.Hour==27.5&&Z.Selected!=Prev&&Z.Zoom>2&&!Z.Running))return;
            Shot(TEXT("Detail"));break;
        }
        case 2:
            Key(EKeys::R);Key(EKeys::W);Key(EKeys::L);Key(EKeys::F7);Key(EKeys::Right);
            if(!Check(Z.Air&&!Z.Routes&&Z.Hour==28))return;
            Shot(TEXT("Wind"));break;
        case 3:
            Key(EKeys::T);Key(EKeys::SpaceBar);ReadControls(20,EKeys::F12);
            if(!Check(Z.Hour==96&&!Z.Running))return;
            Key(EKeys::Left);Key(EKeys::M);Key(EKeys::A);Key(EKeys::M);
            if(!Check(Z.Hour==95&&Command.Copy.Receipts.Num()==1))return;
            Key(EKeys::M);Key(EKeys::O);
            if(!Check(Command.Orra&&Command.Error.IsEmpty()&&Command.Study.Begin.Values.Hs>1))return;
            Shot(TEXT("Atlas"));
            break;
        case 4:
            Command.Hour=112;Key(EKeys::Right);
            if(!Check(!Command.Error.IsEmpty()))return;
            Key(EKeys::K);Key(EKeys::O);
            if(!Check(!Command.Error.IsEmpty()))return;
            Key(EKeys::K);
            if(!Check(!Command.Orra&&Command.Error.IsEmpty()))return;
            Key(EKeys::X);
            if(!Check(!Z.Open&&!Command.Open&&!Sim->Running&&Sim->Seconds==0))return;
            break;
        default:
            UE_LOG(LogTemp,Display,TEXT("ORRA survey passed"));
            FPlatformMisc::RequestExit(false);return;
        }
    }
    ++Step;
}
