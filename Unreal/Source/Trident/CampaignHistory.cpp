#include "Campaign.h"

namespace Wake
{
bool History::Available(const Order& O,const FString& Hull) const
{
    const Ship* S=Ships.FindByPredicate([&](const Ship& V){return V.Id==Hull;});
    if(!S||S->Lost||S->Fuel<O.Fuel+O.Reserve)return false;
    for(const Receipt& R:Receipts)if(R.Hull==Hull&&R.Release>O.Opens)return false;
    return true;
}

FString History::Reserve(const Definition& D,int Index,bool Theatre,bool Direct,Offer Availability)
{
    if(!D.Orders.IsValidIndex(Index)||Index!=Receipts.Num())return TEXT("Choose the current order.");
    if(Direct && !Theatre)return TEXT("Career can request relief. Theatre must authorize it.");
    if(!Pending.IsEmpty())return TEXT("Relief already reserved for this order.");
    const Order& O=D.Orders[Index];
    if(Availability==Offer::Delayed)return TEXT("Relief delayed beyond this watch. Hold or defer.");
    if(Availability==Offer::Refused)return TEXT("Relief declined. Request a partner or defer.");
    if(!Available(O,O.Relief))return TEXT("Relief committed or unavailable. Hold or defer.");
    Pending=O.Relief;
    return {};
}

FString History::Settle(const Definition& D,int Index,int ReportTime,int Received,bool Identified)
{
    if(!D.Orders.IsValidIndex(Index)||Index!=Receipts.Num())return TEXT("Order already recorded or out of sequence.");
    const Order& O=D.Orders[Index];
    const bool Relief=!Pending.IsEmpty();
    const FString Hull=Relief?Pending:O.Lead;
    const bool Ready=Available(O,Hull);
    const bool Fresh=ReportTime>=O.Opens && Received>=ReportTime && Received<=O.Deadline
        && O.Deadline-ReportTime<=O.MaxAge;
    Receipt R;
    R.Id=D.Id+TEXT(".")+O.Id;
    if(!Ready) R.Outcome=TEXT("Deferred / seek a partner escort");
    else{
        R.Hull=Hull;
        R.Release=Relief?O.Release:O.Deadline;
        R.Outcome=!Fresh?TEXT("Overdue / renew search"):!Identified?TEXT("Uncertain / continue watch"):
            Relief?TEXT("Confirmed / handed over"):TEXT("Confirmed / lead retained");
        for(Ship& S:Ships)if(S.Id==Hull)S.Fuel-=O.Fuel;
    }
    Pending.Reset();
    Receipts.Add(R);
    return {};
}

void Desk::Load()
{
    *this=Desk{};
    Open=true;
    Error=Parse(Read(FPaths::ProjectContentDir()/TEXT("Campaigns/LongWake.json")),Campaign);
    Reset();
}

void Desk::Reset()
{
    Copy=History{};
    Copy.Ships=Campaign.Ships;
    Message.Reset();
    if(Copy.Ships.Num()==3){
        if(Preset==3)Copy.Ships[0].Fuel=105000;
        if(Preset==4)Copy.Ships[0].Lost=true;
    }
}
void Desk::Import(bool External,const Trident::ReplayProvider& Weather)
{
    Atlas=true;
    Origin=External?TEXT("Saved/Trident-area.json"):TEXT("Kingston   /   Atlas example");
    const bool Test=FParse::Param(FCommandLine::Get(),TEXT("CampaignTrial"));
    const FString Path=External?FPaths::ProjectSavedDir()/(Test?TEXT("CampaignTest/Trident-area.json"):TEXT("Trident-area.json")):
        FPaths::ProjectContentDir()/TEXT("Campaigns/Kingston.json");
    Draft=Read(Path);
    Hour=0;Duration=6;
    CheckArea(Weather);
}
void Desk::CheckArea(const Trident::ReplayProvider& Weather)
{
    Study={};
    Error=Draft.IsEmpty()?TEXT("Add Trident-area.json to Unreal/Saved (up to 32 KiB), then press I."):
        Inspect(Draft,Weather,Study,Trident::Epoch+Hour*3600,Duration*3600);
}
void Desk::Decide(bool Ask)
{
    if(Atlas||!Error.IsEmpty())return;
    int I=Copy.Receipts.Num();
    if(!Campaign.Orders.IsValidIndex(I))return;
    const Order& O=Campaign.Orders[I];
    if(Ask){
        const Offer Response=Preset==1&&I==0?Offer::Delayed:Preset==2?Offer::Refused:Offer::Ready;
        Message=Copy.Reserve(Campaign,I,Theatre,Theatre,Response);
        if(!Message.IsEmpty())return;
    }
    // Scripted reports for a disposable command rehearsal. No live sensor data.
    Message=Copy.Settle(Campaign,I,O.Deadline-300,O.Deadline,Ask||I==1);
}
}
