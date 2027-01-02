#pragma once
#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Campaign.h"
#include "Workshop.h"
#include "Station.h"
#include "Crossing.h"
#include "WakeSession.generated.h"

UCLASS()
class UWakeSession : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    Station::State State;
    Wake::Definition Book;
    Wake::Workshop Studio;
    Passage::Desk OceanRun;
    FString ExerciseTitle;
    FString InspectDraft();
    FString RunPublished(bool Fleet,const FString& Selection);
    Wake::Desk Legacy;
    FString InspectLegacy(const FString& Root,bool Fleet);
    FString CopyLegacy(const FString& Root,Wake::Desk& Output);
    TArray<Station::Window> Windows;
    Pacific::Region Region;
    TArray<double> Distance;
    TArray<FVector2D> Line;
    FString Folder,Journal,Identity,Expected[2],Notice;
    int Seed=17,Generation=0;
    bool Active=false,Disposable=false;
    // Physical key order can change without changing saved command letters.
    FString BindingPath,Bindings;
    bool Remapping=false;
    TCHAR SelectedKey=0;
    static FString Defaults(){return TEXT("HADNTEBVFLCKJROUQPG");}
    TCHAR Physical(TCHAR Action) const;
    TCHAR Logical(TCHAR Key) const;
    void RestoreKeys(const FString& Root);
    void ChooseKey(TCHAR Action);
    FString Rehearse(TCHAR Preset);
    int Rate=60;
    bool Running=false;
    double Debt=0;
    bool Advance(double Seconds);
    void Radio(Station::State& S,int I) const;
    FString Configure(const FString& Data);
    FString Preview(const FString& Directory,bool Fleet) const;
    FString Start(const FString& Directory,bool Fleet,int RunSeed,const FString& Exercise=FString(),bool InspectOnly=false);
    FString Command(TCHAR Key);
    FString Apply(Station::State& S,TCHAR Key) const;
    FString Plan(const Station::State& S,int Hull) const;
    FVector2D Fix(double Miles) const;
    double Hour(int T) const;
    int Index() const {return int(State.Results.size());}
    bool Done() const {return Index()>=Windows.Num();}
    const Pacific::Track* Target(int I) const;
    bool Sight(const Station::State& S,int I,double& Range) const;
    FString Stamp(int T) const;
    FString Slot(int G) const;
    FString Save(const Station::State& S,const FString& Actions,int G) const;
    FString Write(const Station::State& S,const FString& Actions,int G);
    bool Replay(const FString& Payload,int Parity,Station::State& Out,FString& Actions,int& G) const;
};
