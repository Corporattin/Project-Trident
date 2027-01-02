#include "WakeSession.h"
#include "Misc/FileHelper.h"
#include "Misc/Crc.h"
#include "Offshore.h"

namespace {
uint32 Digest(const FString& S){return FCrc::StrCrc32(*S);}
}
FString UWakeSession::Slot(int G) const
{
    return Folder/FString::Printf(TEXT("Watch-%s-%d.lw2"),State.Fleet?TEXT("Theatre"):TEXT("Career"),G%2);
}
FString UWakeSession::Save(const Station::State& S,const FString& Actions,int G) const
{
    FString Data=FString::Printf(TEXT("LW2.1|%s|%d|%d|%d|%s|%d|%d|%d|%d|%d|%d|%d"),
        *Identity,int(S.Fleet),Seed,G,*Actions,S.Time,S.Unit,S.Answer,S.Service,S.Speed,S.OnStation,S.Request);
    for(int I=0;I<3;++I){
        const auto& H=S.Ships[I];
        Data+=FString::Printf(TEXT("|%s,%.8f,%lld,%lld,%d"),*Book.Ships[I].Id,H.Miles,H.Burn,H.Supply,H.Free);
    }
    int I=0;
    for(const auto& R:S.Results){
        Data+=FString::Printf(TEXT("|%s,%d,%d,%d,%d,%d,%d,%lld"),*Book.Orders[I++].Id,R.Unit,
            R.Age,R.Free,R.Unresolved,int(R.Confirmed),int(R.Escorted),R.Burn);
    }
    FString Evidence;
    for(const auto& R:S.Reports)
        Evidence+=FString::Printf(TEXT("%d,%d,%d,%d,%d,%d;"),R.Lineage,R.Observer,R.Seen,R.Delivered,int(R.Kind),int(R.Match));
    Data+=FString::Printf(TEXT("|%08x"),Digest(Evidence));
    return Data+FString::Printf(TEXT("|%08x"),Digest(Data));
}
bool UWakeSession::Replay(const FString& Payload,int Parity,Station::State& Out,FString& Actions,int& G) const
{
    TArray<FString> F;
    Payload.ParseIntoArray(F,TEXT("|"),false);
    if(F.Num()<18||F[0]!=TEXT("LW2.1")||F[1]!=Identity||F[5].Len()>4096||
        F[2]!=FString::FromInt(State.Fleet)||F[3]!=FString::FromInt(Seed)||
        F.Last()!=FString::Printf(TEXT("%08x"),Digest(Payload.LeftChop(9))))return false;
    G=F[5].Len()+1;
    if(G%2!=Parity||F[4]!=FString::FromInt(G))return false;
    Actions=F[5];
    Out=State; // Start always supplies the immutable opening state.
    for(TCHAR A:Actions)if(!Apply(Out,A).IsEmpty())return false;
    return Save(Out,Actions,G)==Payload;
}
FString UWakeSession::Write(const Station::State& S,const FString& Actions,int G)
{
    if(Actions.Len()>4096)return TEXT("Watch journal full. Keep this branch for recovery.");
    auto& Files=IFileManager::Get();
    for(int I=0;I<2;++I){
        const FString Path=Slot(I);
        if(Files.FileExists(*Path)!=(!Expected[I].IsEmpty())||Wake::Read(Path)!=Expected[I])
            return TEXT("Files changed. Reopen this watch before continuing.");
    }
    const FString Path=Slot(G),Temp=Path+TEXT(".pending"),Data=Save(S,Actions,G);
    if(!Files.MakeDirectory(*Folder,true)||!FFileHelper::SaveStringToFile(Data,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
       ||Wake::Read(Temp)!=Data||!Files.Move(*Path,*Temp,true,false,false,true)||Wake::Read(Path)!=Data)
        return TEXT("Write failed. Paused at last checkpoint. Check storage and retry.");
    Expected[G%2]=Data;
    return {};
}
FString UWakeSession::Command(TCHAR Key)
{
    if(!Active)return TEXT("Select a watch first.");
    auto Candidate=State;
    FString Why=Apply(Candidate,Key);
    if(!Why.IsEmpty())return Why;
    FString Tail=Journal;
    Tail.AppendChar(Key);
    if(!Disposable)Why=Write(Candidate,Tail,Generation+1);
    if(!Why.IsEmpty())return Why;
    ++Generation;
    Journal=MoveTemp(Tail);
    State=MoveTemp(Candidate);
    return {};
}
FString UWakeSession::Start(const FString& Directory,bool Fleet,int RunSeed,const FString& Exercise,bool InspectOnly)
{
    Active=false;Disposable=false;Running=false;Debt=0;
    Folder=Directory;
    Seed=RunSeed;
    State={};State.Fleet=Fleet;
    Generation=0;Journal.Reset();Windows.Reset();Distance.Reset();Line.Reset();
    const FString Root=FPaths::ProjectContentDir()/TEXT("Campaigns");
    const FString Json=Exercise.IsEmpty()?Wake::Read(Root/TEXT("LongWake.json")):Exercise;
    FString Config;
    ExerciseTitle.Reset();
    FString Why;
    if(Exercise.IsEmpty()){
        Why=Wake::Parse(Json,Book);
        Config=Wake::Read(Root/TEXT("Watch.json"));
    }else{
        Why=Studio.Validate(Json,Book,Config);
        if(Why.IsEmpty()){
            TArray<FString> Fields;
            Exercise.ParseIntoArray(Fields,TEXT("\n"),false);
            ExerciseTitle=Fields[3];
        }
    }
    if(!Why.IsEmpty())return Why;
    TArray<uint8> Picture;
    Why=Region.Install(Root,Picture);
    if(!Why.IsEmpty())return Why;
    if(!Exercise.IsEmpty()){
        const FVector2D Center(Book.Center.Longitude,Book.Center.Latitude);
        if(!Region.Clear(Center,Center,6,Hour(0),Hour(Book.Orders.Last().Release)))
            return TEXT("Center lacks a clear offshore water margin. Move it or keep a draft.");
    }
    Why=Configure(Config);
    if(!Why.IsEmpty())return Why;
    Identity=FString::Printf(TEXT("%s.%d.%s.%08x.%08x"),*Book.Id,Book.Revision,*Book.Pack,Digest(Json),Digest(Config));
    Distance.Add(0);
    for(int K=1;K<Line.Num();++K){
        const auto D=Line[K]-Line[K-1];
        Distance.Add(Distance.Last()+FVector2D(D.X*51.,D.Y*59.88).Size());
    }
    Radio(State,0);
    if(InspectOnly)return {};
    Station::State Best=State;
    bool Invalid=false;
    for(int I=0;I<2;++I){
        Expected[I].Reset();
        if(!FPaths::FileExists(Slot(I)))continue;
        Expected[I]=Wake::Read(Slot(I));
        const auto& Value=Expected[I];
        if(Value.IsEmpty())return TEXT("Unreadable watch. Back up both files and check storage.");
        if(Value.StartsWith(TEXT("LW"))&&!Value.StartsWith(TEXT("LW2.1|")))
            return TEXT("Another watch version is installed. Both files preserved.");
        if(Value.Len()>=9&&Value.Right(9)==FString::Printf(TEXT("|%08x"),Digest(Value.LeftChop(9)))){
            const auto Prefix=FString::Printf(TEXT("LW2.1|%s|%d|%d|"),*Identity,int(Fleet),Seed);
            if(!Value.StartsWith(Prefix))return TEXT("Restore the original revision, role and seed. Both copies preserved.");
        }
        Station::State Test;FString Tail;int G=0;
        if(!Replay(Expected[I],I,Test,Tail,G)){Invalid=true;continue;}
        if(G>Generation){Best=MoveTemp(Test);Generation=G;Journal=Tail;}
    }
    if(!Generation){
        if(Invalid)return TEXT("No valid watch. Restore a backup.");
        Why=Write(State,Journal,1);
        if(!Why.IsEmpty())return Why;
        Generation=1;
    }
    if(Invalid){
        // A bad generation must remain available to diagnose even after the next checkpoint.
        const auto& Rejected=Expected[(Generation+1)%2];
        const FString Backup=Slot(Generation+1)+FString::Printf(TEXT(".%08x.rejected"),Digest(Rejected));
        if(!FPaths::FileExists(Backup))
            FFileHelper::SaveStringToFile(Rejected,*Backup,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        if(Wake::Read(Backup)!=Rejected)return TEXT("Cannot preserve damaged slot. Check storage.");
    }
    State=MoveTemp(Best);
    Active=true;
    Notice=Invalid?TEXT("Recovered previous watch. Review before proceeding."):TEXT("Paused. Review the watch before advancing.");
    return {};
}

FString UWakeSession::InspectLegacy(const FString& Root,bool Fleet)
{
    Legacy.Load();
    Legacy.Theatre=Fleet;
    const FString Result=Legacy.StartLedger(Root,false);
    if(!Legacy.Persistent)return Result;
    return FString::Printf(TEXT("LW1   /   %s   /   checkpoint %d   /   %d historical outcomes. No physical track was saved. Continue with scripted rules in a copy, or cancel and choose a new live watch. The original is unchanged."),
        Fleet?TEXT("Theatre"):TEXT("Career"),Legacy.Generation,Legacy.Copy.Receipts.Num());
}

FString UWakeSession::CopyLegacy(const FString& Root,Wake::Desk& Output)
{
    if(!Legacy.Persistent)return TEXT("Inspect an archive first.");
    const FString Record=Legacy.Record();
    if(Wake::Read(Legacy.Slot(Legacy.Generation))!=Record)return TEXT("Archive changed. Review it again.");
    Wake::Desk Branch=Legacy;
    Branch.Folder=Root/TEXT("LW1")/FString::Printf(TEXT("%08x"),Digest(Record));
    Branch.ExpectedSlots[0].Reset();
    Branch.ExpectedSlots[1].Reset();
    if(!FPaths::FileExists(Branch.Slot(0))&&!FPaths::FileExists(Branch.Slot(1))&&!Branch.Publish())
        return TEXT("Could not save the copy. Check storage and retry.");
    Wake::Desk Verified;
    Verified.Load();Verified.Theatre=Legacy.Theatre;
    const FString Why=Verified.StartLedger(Branch.Folder,false);
    if(!Verified.Persistent)return Why;
    if(Verified.Generation<Legacy.Generation||!Verified.Journal.StartsWith(Legacy.Journal))
        return TEXT("Copy history mismatch. Review the archive.");
    Output=MoveTemp(Verified);
    Output.Message=TEXT("Legacy copy. Scripted reports only. Original preserved.");
    return {};
}

FString UWakeSession::Preview(const FString& Directory,bool Fleet) const
{
    const FString Role=Fleet?TEXT("Theatre"):TEXT("Career");
    int Best=0;
    FString Info;
    bool Exists=false;
    for(int SlotId=0;SlotId<2;++SlotId){
        const auto Path=Directory/FString::Printf(TEXT("Watch-%s-%d.lw2"),*Role,SlotId);
        if(!FPaths::FileExists(Path))continue;
        Exists=true;
        const FString Raw=Wake::Read(Path);
        TArray<FString> F;
        Raw.ParseIntoArray(F,TEXT("|"),false);
        if(F.Num()<18||F[0]!=TEXT("LW2.1")||F[2]!=FString::FromInt(Fleet)||
            F.Last()!=FString::Printf(TEXT("%08x"),Digest(Raw.LeftChop(9))))continue;
        int G=0,T=0;
        if(!LexTryParseString(G,*F[4])||G!=F[5].Len()+1||G%2!=SlotId||G<=Best||
            !LexTryParseString(T,*F[6])||T<0||T>119*3600)continue;
        Best=G;
        const FString Root=FPaths::ProjectContentDir()/TEXT("Campaigns");
        Wake::Definition D;
        const auto Json=Wake::Read(Root/TEXT("LongWake.json"));
        const auto Config=Wake::Read(Root/TEXT("Watch.json"));
        if(!Wake::Parse(Json,D).IsEmpty()||Config.IsEmpty()||!FPaths::FileExists(Root/TEXT("Orra.pack"))||
           F[1]!=FString::Printf(TEXT("%s.%d.%s.%08x.%08x"),*D.Id,D.Revision,*D.Pack,Digest(Json),Digest(Config))){
            Info=Role+TEXT("    /    Restore original Long Wake definition and Orra pack.");
            continue;
        }
        const auto Date=(D.Start+FTimespan::FromSeconds(T)).ToString(TEXT("%Y-%m-%d %H:%MZ"));
        const auto Unit=F[7]==TEXT("0")?D.Ships[0].Name:F[7]==TEXT("1")?D.Ships[1].Name:FString(TEXT("No current assignment"));
        Info=FString::Printf(TEXT("Continue %s    /    %s    /    %s    /    checkpoint %d"),*Role,*Date,*Unit,G);
    }
    if(!Best&&Exists)return Role+TEXT("    /    Restore a compatible backup.");
    return Info;
}
FString UWakeSession::InspectDraft()
{
    return Start(Studio.Root/TEXT("Preview"),false,17,Studio.Text,true);
}
FString UWakeSession::Rehearse(TCHAR Preset)
{
    // Reuse definition loading and rules, bypass every branch read and write.
    const auto Why=Start(Studio.Root/TEXT("Preview"),Preset=='D',17,Studio.Text,true);
    if(!Why.IsEmpty())return Why;
    Disposable=true;Active=true;Studio.Editing=false;
    Notice=TEXT("Rehearsal. Use X to discard this run and return to the draft.");
    if(Preset=='C'){State.Ships[0].Lost=true;Notice=TEXT("Prior loss. Request relief or defer.");}
    if(Preset=='O'){State.Ships[1].Initial=0;Notice=TEXT("Relief depleted. Try assigning the lead ship.");}
    if(Preset=='J'){State.Watching=false;Notice=TEXT("Lookout off. Resume lookout after assignment or risk an uncertain outcome.");}
    return {};
}

FString UWakeSession::RunPublished(bool Fleet,const FString& Selection)
{
    const FString Id=Wake::Read(Studio.Root/Selection);
    if(Id.IsEmpty())return TEXT("No published revision selected.");
    FString Data;
    auto Why=Studio.ReadPublished(Id,Data);
    if(!Why.IsEmpty())return Why;
    Why=Start(Studio.Root/TEXT("Branches")/Id,Fleet,17,Data);
    if(Why.IsEmpty())Studio.Editing=false;
    return Why;
}
