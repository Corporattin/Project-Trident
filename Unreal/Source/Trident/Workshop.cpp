#include "Workshop.h"
#include "Offshore.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"
#include "Serialization/JsonSerializer.h"

namespace Wake
{
namespace Author {
using Json=TSharedPtr<FJsonObject>;
using Rows=TArray<TSharedPtr<FJsonValue>>;
FString Hash(const FString& Body)
{
    FTCHARToUTF8 Bytes(*Body);
    return FSHA1::HashBuffer(Bytes.Get(),Bytes.Length()).ToString();
}
bool SafeId(const FString& Key)
{
    if(Key.IsEmpty()||Key.Len()>40)return false;
    for(TCHAR C:Key)if(!(C>='a'&&C<='z')&&!(C>='0'&&C<='9')&&C!='-')return false;
    return true;
}
bool Number(const FString& S,int& Out,int Limit)
{
    if(!S.Len()||S.Len()>8)return false;
    for(TCHAR C:S)if(C<'0'||C>'9')return false;
    return LexTryParseString(Out,*S)&&Out<=Limit;
}
bool Label(const FString& S)
{
    return !S.TrimStartAndEnd().IsEmpty()&&S.Len()<=32&&!S.Contains(TEXT("/"))&&!S.Contains(TEXT("\\"))&&!S.Contains(TEXT(":"));
}
bool Atomic(const FString& Path,const FString& Body)
{
    auto& Files=IFileManager::Get();
    const auto Staged=Path+TEXT(".part");
    return !Body.IsEmpty()&&Files.MakeDirectory(*FPaths::GetPath(Path),true)&&
        FFileHelper::SaveStringToFile(Body,*Staged,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
        &&Read(Staged)==Body&&Files.Move(*Path,*Staged,true,false,false,true)&&Read(Path)==Body;
}
TArray<FString> Fields(const FString& Body)
{
    TArray<FString> F;Body.ParseIntoArray(F,TEXT("\n"),false);return F;
}
}
FString Workshop::Example(bool Blank) const
{
    TArray<FString> F={
        TEXT("trident.exercise.1"),TEXT("harbour-light"),TEXT("1"),TEXT("Orra relief exercise"),
        TEXT("2017-10-07T03:00:00Z"),TEXT("31.5"),TEXT("154.366667"),TEXT("orra.1"),
        TEXT("swift|North Star|escort|580000|650000|165|1450"),
        TEXT("sound|Night Tide|relief|520000|610000|195|1620"),
        TEXT("store|Harbour Light|service|950000|990000|180|1500"),
        TEXT("watch-a|Shelter run|42008|0|21600|108000|1800|180|24"),
        TEXT("watch-b|Last departure|42015|86400|129600|151200|3600|360|0")
    };
    if(Blank){
        for(int I:{1,3,4,5,6})F[I].Reset();
        for(int I:{8,9,10})F[I]=TEXT("||||||");
        F[11]=F[12]=TEXT("||||||||");
    }
    return FString::Join(F,TEXT("\n"));
}
FString Workshop::Describe(int Index) const
{
    if(Index<=7){
        static const TCHAR* Titles[]={TEXT("Schema"),TEXT("Campaign ID   /   lower-case letters, digits and hyphen"),
            TEXT("Revision number"),TEXT("Campaign title"),TEXT("Start UTC   /   YYYY-MM-DDThh:mm:ssZ"),
            TEXT("Study latitude   /   degrees north"),TEXT("Study longitude   /   degrees east"),TEXT("Dependency")};
        return Titles[FMath::Max(0,Index)];
    }
    if(Index<=10)return TEXT("Hull    ID | name | capability | fuel kg | capacity kg | hotel kg/h | drive kg/h at 16 kn");
    return TEXT("Order    ID | title | trip | open s | deadline s | release s | age s | passengers | fault min");
}
int Workshop::Count() const {return Author::Fields(Text).Num();}
FString Workshop::Value(int Index) const
{
    const auto F=Author::Fields(Text);return F.IsValidIndex(Index)?F[Index]:FString();
}
FString Workshop::Validate(const FString& Body,Definition& D,FString& Profiles) const
{
    using namespace Author;
    if(Body.IsEmpty()||Body.Len()>8192||Body.Contains(TEXT("\r")))return TEXT("Use an exercise of at most 8 KiB with LF line endings.");
    for(TCHAR C:Body)if(C!='\n'&&(C<32||C>126))return TEXT("Use plain ASCII names and values in this revision.");
    const auto F=Author::Fields(Body);
    if(F.Num()<12||F.Num()>27||F[0]!=TEXT("trident.exercise.1"))return TEXT("Provide a version 1 exercise with 1 to 16 orders.");
    Definition Candidate;
    if(!SafeId(F[1])||F[1]==TEXT("long-wake")||!Number(F[2],Candidate.Revision,999999)||!Candidate.Revision||!Label(F[3]))
        return TEXT("Choose a distinct campaign ID, positive revision and short title.");
    Candidate.Id=F[1];Candidate.Pack=F[7];Candidate.Career=TEXT("request");Candidate.Theatre=TEXT("assign");
    const auto* Pack=Offshore::Resolve(F[7],true);
    if(!Pack||F[4].Len()!=20||!FDateTime::ParseIso8601(*F[4],Candidate.Start)||
       Candidate.Start.ToIso8601().Replace(TEXT(".000Z"),TEXT("Z"))!=F[4])
        return TEXT("Check UTC or restore the offshore Orra revision 1 pack.");
    if(!F[5].IsNumeric()||!F[6].IsNumeric()||!LexTryParseString(Candidate.Center.Latitude,*F[5])||
       !LexTryParseString(Candidate.Center.Longitude,*F[6])||
       !Pack->Contains(Candidate.Center.Longitude,Candidate.Center.Latitude))
        return TEXT("Study area outside Orra. Select a supported offshore location.");
    auto Config=MakeShared<FJsonObject>();
    Config->SetStringField(TEXT("schema"),TEXT("trident.watch.1"));Config->SetStringField(TEXT("campaign"),F[1]);
    Config->SetNumberField(TEXT("revision"),1);
    Rows Ships,Orders;
    TSet<FString> Keys,Names;
    TSet<int> Trips;
    TMap<FString,Ship> Capabilities;
    for(int K=8;K<=10;++K){
        TArray<FString> H;F[K].ParseIntoArray(H,TEXT("|"),false);
        Ship Unit;int Capacity=0,Hotel=0,Drive=0;
        if(H.Num()!=7||!SafeId(H[0])||Keys.Contains(H[0])||!Label(H[1])||Names.Contains(H[1].ToLower())||
           Capabilities.Contains(H[2])||!Number(H[3],Unit.Fuel,2000000)||!Number(H[4],Capacity,2000000)||Unit.Fuel>Capacity||
           !Number(H[5],Hotel,2000)||!Hotel||!Number(H[6],Drive,10000)||!Drive)
            return FString::Printf(TEXT("Hull %d needs distinct IDs, names, capability and valid kg or kg/h."),K-7);
        Keys.Add(H[0]);Names.Add(H[1].ToLower());
        Unit.Id=H[0];Unit.Name=H[1];Capabilities.Add(H[2],Unit);
        auto Obj=MakeShared<FJsonObject>();
        Obj->SetStringField(TEXT("id"),H[0]);Obj->SetNumberField(TEXT("capacityKg"),Capacity);
        Obj->SetNumberField(TEXT("hotelKgHour"),Hotel);Obj->SetNumberField(TEXT("driveKgHourAt16"),Drive);
        Ships.Add(MakeShared<FJsonValueObject>(Obj));
    }
    for(const TCHAR* Role:{TEXT("escort"),TEXT("relief"),TEXT("service")}){
        if(!Capabilities.Contains(Role))return TEXT("Provide escort, relief and service once each.");
        Candidate.Ships.Add(Capabilities[Role]);
    }
    for(int K=11;K<F.Num();++K){
        TArray<FString> A;F[K].ParseIntoArray(A,TEXT("|"),false);
        Order O;int Trip=0,Passengers=0,Fault=0;
        if(A.Num()!=9||!SafeId(A[0])||Keys.Contains(A[0])||!Label(A[1])||!Number(A[2],Trip,99999)||Trips.Contains(Trip)||
           !Number(A[3],O.Opens,500000)||!Number(A[4],O.Deadline,500000)||!Number(A[5],O.Release,500000)||
           !Number(A[6],O.MaxAge,86400)||!O.MaxAge||!Number(A[7],Passengers,2000)||!Passengers||
           !Number(A[8],Fault,90)||O.Opens+900>O.Deadline||O.Deadline>O.Release||
           (!Candidate.Orders.IsEmpty()&&O.Opens<Candidate.Orders.Last().Deadline)||
           !Pack->Covers(Candidate.Start.ToUnixTimestamp(),O.Release))
            return FString::Printf(TEXT("Order %d needs a unique movement and chronological UTC seconds inside Orra coverage."),K-10);
        Keys.Add(A[0]);Trips.Add(Trip);
        O.Id=A[0];O.Title=A[1];O.Lead=Candidate.Ships[0].Id;O.Relief=Candidate.Ships[1].Id;
        O.Reserve=100000;O.Fuel=FMath::RoundToInt((O.Deadline-O.Opens)*8000./3600.);
        if(!Candidate.Orders.IsEmpty())Candidate.Orders.Last().Next=O.Id;
        O.Next=TEXT("end");Candidate.Orders.Add(O);
        auto Obj=MakeShared<FJsonObject>();
        Obj->SetStringField(TEXT("order"),A[0]);Obj->SetNumberField(TEXT("trip"),Trip);
        Obj->SetNumberField(TEXT("passengers"),Passengers);Obj->SetNumberField(TEXT("faultMinutes"),Fault);
        Orders.Add(MakeShared<FJsonValueObject>(Obj));
    }
    Config->SetArrayField(TEXT("ships"),Ships);Config->SetArrayField(TEXT("movements"),Orders);
    Profiles.Reset();
    if(!FJsonSerializer::Serialize(Config,TJsonWriterFactory<>::Create(&Profiles)))return TEXT("Cannot serialize watch profiles.");
    D=MoveTemp(Candidate);
    return {};
}

FString Workshop::Store(const FString& Body)
{
    if(Body.Len()>8192||Body.IsEmpty())return TEXT("Draft size limit reached.");
    const auto Current=Root/TEXT("Draft.txt");
    const auto Before=Read(Current);
    if(!Before.IsEmpty()&&!Author::Atomic(Root/TEXT("Previous.txt"),Before))return TEXT("Cannot back up draft.");
    if(!Author::Atomic(Current,Body))return TEXT("Draft write failed. Check free space.");
    if(!Text.IsEmpty()&&Text!=Body){
        Undo.Add(Text);if(Undo.Num()>32)Undo.RemoveAt(0);
        Redo.Reset();
    }
    Text=Body;Field=FMath::Clamp(Field,1,Count()-1);
    return {};
}
FString Workshop::Change(int Index,const FString& Input)
{
    auto F=Author::Fields(Text);
    if(Index<1||Index==7||Index>F.Num()||Input.Contains(TEXT("\n"))||Input.Contains(TEXT("\r"))||Input.Len()>220)
        return TEXT("Edit one field at a time, up to 220 characters.");
    if(Index==F.Num()&&Index<27)F.Add(Input);
    else if(F.IsValidIndex(Index))F[Index]=Input.TrimStartAndEnd();
    else return TEXT("Order limit reached.");
    return Store(FString::Join(F,TEXT("\n")));
}
FString Workshop::Travel(bool Forward)
{
    auto Back=Undo,Next=Redo;
    auto& From=Forward?Next:Back;
    if(From.IsEmpty())return TEXT("No earlier change in that direction.");
    (Forward?Back:Next).Add(Text);
    const auto Why=Store(From.Pop());
    if(Why.IsEmpty()){Undo=MoveTemp(Back);Redo=MoveTemp(Next);}
    return Why;
}
FString Workshop::Restore()
{
    auto Data=Read(Root/TEXT("Draft.txt"));
    auto Valid=[](const FString& Body){
        const auto F=Author::Fields(Body);
        return F.Num()>=12&&F.Num()<=27&&F[0]==TEXT("trident.exercise.1")&&Body.Len()<=8192;
    };
    if(!Valid(Data))Data=Read(Root/TEXT("Previous.txt"));
    Text=Valid(Data)?Data:Example(false);
    Field=1;
    return TEXT("Draft workspace. Validate before publishing. All movements are fictional.");
}
FString Workshop::ImportArea()
{
    Area A;
    const auto Why=DecodeArea(Read(FPaths::GetPath(Root)/TEXT("Trident-area.json")),A);
    if(!Why.IsEmpty())return Why;
    auto F=Author::Fields(Text);
    if(!F.IsValidIndex(6))return TEXT("Select a draft first.");
    F[5]=FString::SanitizeFloat(A.Center.Latitude);F[6]=FString::SanitizeFloat(A.Center.Longitude);
    return Store(FString::Join(F,TEXT("\n")));
}
FString Workshop::ReadPublished(const FString& Id,FString& Body) const
{
    if(!Id.IsEmpty()&&Id.Len()!=40)return TEXT("Invalid revision key.");
    for(TCHAR C:Id)if(!FChar::IsHexDigit(C))return TEXT("Invalid revision key.");
    const auto Path=Id.IsEmpty()?Root/TEXT("Import.trident"):Root/(Id+TEXT(".trident"));
    const auto Data=Read(Path);
    FString Header;
    if(!Data.Split(TEXT("\n"),&Header,&Body))return TEXT("Missing exercise. Supply a complete Import.trident file.");
    const FString Key=Author::Hash(Body);
    if((!Id.IsEmpty()&&Key!=Id)||Header!=TEXT("Trident-1 ")+Key+TEXT(" orra.1 ")+FString::FromInt(Body.Len()))
        return TEXT("Revision checksum, length or dependency mismatch. Original preserved.");
    Definition D;FString Profiles;
    return Validate(Body,D,Profiles);
}
FString Workshop::Publish()
{
    Definition D;FString Profiles;
    auto Why=Validate(Text,D,Profiles);
    if(!Why.IsEmpty())return Why;
    const FString Id=Author::Hash(Text);
    const FString Path=Root/(Id+TEXT(".trident"));
    const FString Index=Root/(D.Id+TEXT("-r")+FString::FromInt(D.Revision)+TEXT(".index"));
    if(FPaths::FileExists(Index)&&Read(Index)!=Id)return TEXT("Revision already published. Increase the revision number.");
    const FString Header=TEXT("Trident-1 ")+Id+TEXT(" orra.1 ")+FString::FromInt(Text.Len());
    if(!FPaths::FileExists(Path)&&!Author::Atomic(Path,Header+TEXT("\n")+Text))return TEXT("Cannot stage exercise.");
    FString Body;
    Why=ReadPublished(Id,Body);
    if(!Why.IsEmpty()||Body!=Text)return TEXT("Published read-back failed. Old revision remains active.");
    if(!Author::Atomic(Index,Id))return TEXT("Cannot index this revision.");
    const auto Original=Read(Root/TEXT("Active.txt"));
    if(!Original.IsEmpty()&&Original!=Id&&!Author::Atomic(Root/TEXT("Rollback.txt"),Original))
        return TEXT("Cannot preserve previous selection.");
    if(!Author::Atomic(Root/TEXT("Active.txt"),Id))return TEXT("Activation failed.");
    Revision=Id;
    return {};
}
}
