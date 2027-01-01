#include "Campaign.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Crc.h"

namespace Wake
{
// Small, deterministic journal for the two opening orders. Replaying never writes files.
FString Desk::Apply(TCHAR Action)
{
    const int I=Copy.Receipts.Num();
    if(!Campaign.Orders.IsValidIndex(I))return TEXT("Both orders already settled.");
    const auto& O=Campaign.Orders[I];
    if(Action=='F'){
        if(Seconds>=O.Opens||ServiceEnd||Serviced||Seconds+7200>O.Opens||Copy.Ships[0].Lost)
            return TEXT("No two-hour supply window available.");
        if(Copy.Ships[2].Fuel<125000)return TEXT("Support ship would breach fuel reserve.");
        ServiceEnd=Seconds+7200;
    }else if(Action=='H'||Action=='A'){
        if(Seconds<O.Opens||Seconds>=O.Deadline||!Assignment.IsEmpty())
            return TEXT("Wait for the next opening or complete the current assignment.");
        if(Action=='A'){
            const FString Why=Copy.Reserve(Campaign,I,Theatre,Theatre,Offer::Ready);
            if(!Why.IsEmpty())return Why;
            Assignment=O.Relief;
        }else{
            if(!Copy.Available(O,O.Lead))return TEXT("Lead unavailable. Request relief or defer.");
            Assignment=O.Lead;
        }
    }else if(Action=='N'||Action=='E'){
        const int Next=ServiceEnd?ServiceEnd:Seconds<O.Opens?O.Opens:O.Deadline;
        if(Seconds>=Next)return TEXT("Clock already at the decision point.");
        Seconds=Action=='E'?Next:FMath::Min(Next,Seconds+3600);
        if(ServiceEnd&&Seconds==ServiceEnd){
            Copy.Ships[2].Fuel-=25000;Copy.Ships[0].Fuel+=25000;
            ServiceEnd=0;Serviced=true;
        }
        if(Seconds==O.Deadline){
            if(Assignment.IsEmpty()){
                Receipt R;
                R.Id=Campaign.Id+TEXT(".")+O.Id;R.Outcome=TEXT("Deferred / no escort assigned");
                Copy.Receipts.Add(R);
            }else{
                const auto Why=Copy.Settle(Campaign,I,Seconds-300,Seconds,Assignment==O.Relief||I==1);
                if(!Why.IsEmpty())return Why;
            }
            Assignment.Reset();
        }
    }else return TEXT("Unknown campaign action.");
    Journal.AppendChar(Action);
    return {};
}

FString Desk::Slot(int G) const
{
    return Folder/FString::Printf(TEXT("LongWake-%s-%d.sav"),Theatre?TEXT("Theatre"):TEXT("Career"),G%2);
}

FString Desk::Record() const
{
    FString S=FString::Printf(TEXT("LW1|%d|%s|%d|%s|%08x|%d|%s|%d|%s|%d|%d"),
        Generation,*Campaign.Id,Campaign.Revision,*Campaign.Pack,FCrc::StrCrc32(*PackageText),int(Theatre),
        *Journal,Seconds,*Assignment,ServiceEnd,int(Serviced));
    for(const Ship& H:Copy.Ships)S+=FString::Printf(TEXT("|%s,%d,%d"),*H.Id,H.Fuel,int(H.Lost));
    for(const Receipt& R:Copy.Receipts)S+=FString::Printf(TEXT("|%s,%s,%s,%d"),*R.Id,*R.Hull,*R.Outcome,R.Release);
    return S+FString::Printf(TEXT("|%08x"),FCrc::StrCrc32(*S));
}

bool Desk::Publish()
{
    if(Generation<=0||Generation>=100000000||Journal.Len()>256||PackageText.IsEmpty()
       ||Read(FPaths::ProjectContentDir()/TEXT("Campaigns/LongWake.json"))!=PackageText)return false;
    // A resumed session must never replace another session's newer checkpoint.
    for(int I=0;I<2;++I){
        const FString Path=Slot(I);
        if(FPaths::FileExists(Path)!=!ExpectedSlots[I].IsEmpty()||Read(Path)!=ExpectedSlots[I])return false;
    }
    if(!IFileManager::Get().MakeDirectory(*Folder,true))return false;
    const FString Target=Slot(Generation),Stage=Target+TEXT(".pending");
    const FString Payload=Record();
    if(!FFileHelper::SaveStringToFile(Payload,*Stage,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
       ||Read(Stage)!=Payload)return false;
    // Only replace the older generation. An interruption leaves the previous slot readable.
    if(!IFileManager::Get().Move(*Target,*Stage,true,false,false,true)||Read(Target)!=Payload)return false;
    ExpectedSlots[Generation%2]=Payload;
    return true;
}

FString Desk::StartLedger(const FString& Directory,bool Create)
{
    if(!Error.IsEmpty()||Campaign.Orders.Num()!=2)return TEXT("Restore the campaign definition first.");
    Desk Starting;
    Starting.Open=Starting.Persistent=true;
    Starting.High=High;Starting.Theatre=Theatre;Starting.Campaign=Campaign;
    Starting.PackageText=PackageText;Starting.Folder=Directory;Starting.Reset();
    Desk Best=Starting;
    bool Exists=false,Rejected=false;
    for(int I=0;I<2;++I){
        const FString Path=Starting.Slot(I);
        if(!FPaths::FileExists(Path))continue;
        Exists=true;
        const FString Saved=Read(Path);
        Starting.ExpectedSlots[I]=Saved;
        TArray<FString> Fields;Saved.ParseIntoArray(Fields,TEXT("|"),false);
        if(Fields.Num()<16||Fields[7].Len()>256){Rejected=true;continue;}
        Desk Test=Starting;
        Test.Generation=FCString::Atoi(*Fields[1]);
        bool Valid=Test.Generation>0&&Test.Generation<100000000&&Test.Generation%2==I;
        for(TCHAR A:Fields[7])if(!Test.Apply(A).IsEmpty()){Valid=false;break;}
        if(!Valid||Test.Record()!=Saved){Rejected=true;continue;}
        if(Test.Generation>Best.Generation)Best=MoveTemp(Test);
    }
    for(int I=0;I<2;++I)Best.ExpectedSlots[I]=Starting.ExpectedSlots[I];
    if(!Best.Generation){
        if(Exists)return TEXT("No compatible save. Both files preserved. Restore the original package or backup.");
        if(!Create)return TEXT("No saved command found for this role.");
        Best.Generation=1;
        if(!Best.Publish())return TEXT("Could not create a save. Check free space and permissions.");
    }
    *this=MoveTemp(Best);
    return Rejected?TEXT("Recovered last valid checkpoint. Inspect the log before continuing."):TEXT("Saved command loaded paused.");
}

FString Desk::Act(TCHAR Action)
{
    if(!Persistent||Atlas)return TEXT("Open saved command first.");
    Desk Next=*this;
    if(Action!='S'){
        const FString Why=Next.Apply(Action);
        if(!Why.IsEmpty())return Why;
    }
    ++Next.Generation;
    if(!Next.Publish())return TEXT("Save failed. Check storage or reopen if files changed.");
    *this=MoveTemp(Next);
    return FString::Printf(TEXT("Saved checkpoint %d"),Generation);
}
}
