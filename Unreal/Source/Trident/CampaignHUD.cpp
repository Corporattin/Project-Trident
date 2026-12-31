#include "WorldStudy.h"
#include "Engine/Canvas.h"

void AStudyHUD::DrawCampaign(const AStudyPawn* View)
{
    const auto& D=View->Command;
    const float Scale=FMath::Min(Canvas->SizeX/1140.f,Canvas->SizeY/690.f);
    const float L=(Canvas->SizeX-1080*Scale)*.5f,T=(Canvas->SizeY-626*Scale)*.5f;
    const FLinearColor Paper=FLinearColor::White, Sea=D.High?Paper:FLinearColor(.15,.89,.76);
    const FLinearColor Note=D.High?Paper:FLinearColor(.57,.72,.83), Gold(1,.69,.24);
    const FLinearColor Base(.005,.018,.033),Card(.011,.043,.066);
    auto Box=[&](float X,float Y,float W,float H,FLinearColor Color){
        DrawRect(Color,L+X*Scale,T+Y*Scale,W*Scale,H*Scale);
    };
    auto Row=[&](float X,float Y,const FString& S,FLinearColor Color,float Size=1.18f,float Limit=980){
        float W,H;GetTextSize(S,W,H,nullptr,1);
        DrawText(S,Color,L+X*Scale,T+Y*Scale,nullptr,Scale*FMath::Min(Size,Limit/FMath::Max(W,1.f)));
    };
    DrawRect(FLinearColor(.001,.006,.014,.95),0,0,Canvas->SizeX,Canvas->SizeY);
    Box(0,0,1080,626,Base);Box(0,0,1080,3,Sea);
    Row(36,26,TEXT("TRIDENT     /     COMMAND PREVIEW                                      PAUSED     /     NO SAVE CHANGES"),Sea);
    Row(36,64,D.Atlas?TEXT("Atlas inspection"):TEXT("The Long Wake"),Paper,2.35);
    Row(36,117,D.Atlas?D.Origin:TEXT("Northwest Pacific    /    Orra    /    Fictional campaign rehearsal"),Note);
    Box(36,162,1008,1,Sea);
    if(!D.Error.IsEmpty()){
        Row(36,205,TEXT("PREVIEW BLOCKED"),Gold,1.5);
        Row(36,264,D.Error,Paper,1.34);
        Row(36,338,TEXT("K    Inspect the offshore Kingston example"),Sea);
    }else if(D.Atlas){
        const auto& A=D.Study;
        Row(36,188,TEXT("WATER AND WEATHER AVAILABLE     /     STATIONARY EXERCISE ONLY"),Sea);
        Row(36,232,FString::Printf(TEXT("Latitude  %.5f      Longitude  %.5f      WGS84"),A.Center.Latitude,A.Center.Longitude),Paper,1.45);
        Row(36,283,D.Orra?TEXT("Orra 1    /    Fictional offshore layer    /    Copernicus ERA5 via Open-Meteo"):TEXT("Authored Caribbean front    /    Regional water mask    /    WGS84"),Note);
        auto Fix=[&](int Y,const FString& Time,const Trident::Sample& S){
            if(D.Orra)Row(36,Y,FString::Printf(TEXT("%s UTC       Wind  %.1f m/s       Waves  %.2f m       Period  %.1f s"),
                *Time,S.Values.Wind,S.Values.Hs,S.Values.Period),Paper,1.28);
            else Row(36,Y,FString::Printf(TEXT("%s UTC          Wind  %.1f m/s          Significant wave height  %.2f m          Daylight  %.0f%%"),
                *Time,S.Values.Wind,S.Values.Hs,100*S.Daylight),Paper,1.28);
        };
        auto TimeAt=[&](int Hours){return FDateTime::FromUnixTimestamp((D.Orra?FDateTime(2017,10,6).ToUnixTimestamp():Trident::Epoch)+Hours*3600).ToString(TEXT("%Y-%m-%d %H:%M"));};
        Fix(337,TimeAt(D.Hour),A.Begin);Fix(382,TimeAt(D.Hour+D.Duration),A.End);
        Row(36,461,TEXT("Only this point was checked. The atlas snapshot supplies no navigation clearance."),Gold);
    }else{
        const auto& C=D.Campaign;
        const auto& Copy=D.Copy;
        const int N=Copy.Receipts.Num();
        const bool Done=N==C.Orders.Num();
        const auto& O=C.Orders[Done?N-1:N];
        auto Stamp=[&](int Sec){return (C.Start+FTimespan::FromSeconds(Sec)).ToString(TEXT("%Y-%m-%d   %H:%M UTC"));};
        const TCHAR* Cases[]={TEXT("Ready"),TEXT("Delayed"),TEXT("Declined"),TEXT("Low fuel"),TEXT("Lead lost")};
        Row(36,182,D.Theatre?TEXT("THEATRE COMMAND    /    Assign relief"):TEXT("CAREER    /    Request relief"),Sea);
        Row(660,182,FString(TEXT("P    Test case     /     "))+Cases[D.Preset],Gold);
        Box(36,219,585,207,Card);Box(635,219,409,207,Card);
        Row(56,238,Done?TEXT("Rehearsal complete"):O.Id+TEXT("    ")+O.Title,Paper,1.6,546);
        if(Done)Row(56,281,TEXT("Both outcomes recorded in this preview."),Note);
        else{
            Row(56,271,FString(TEXT("Start       "))+Stamp(O.Opens),Note,1.07);
            Row(56,296,FString(TEXT("Due         "))+Stamp(O.Deadline),Note,1.07);
        }
        Row(56,325,Done?TEXT("R    Try another decision"):N==0?TEXT("A ferry is overdue. Its identity is uncertain."):TEXT("A larger evacuation needs an escort."),Paper);
        Row(56,369,Done?TEXT("Tab    Try the other command role"):D.Theatre?TEXT("A    Assign relief       H    Use lead or defer"):TEXT("A    Request relief     H    Use lead or defer"),Sea);
        Row(655,239,TEXT("ESCORT STATUS    /    FUEL"),Sea);
        for(int I=0;I<2;++I){
            const auto& S=Copy.Ships[I];
            Row(655,278+I*38,S.Name+(S.Lost?TEXT("    /    Lost"):FString::Printf(TEXT("    /    %d t"),S.Fuel/1000)),Paper,1.19,372);
        }
        int Free=0;
        for(const auto& R:Copy.Receipts)if(R.Hull==O.Relief)Free=R.Release;
        Row(655,368,Free?FString(TEXT("Relief free   "))+Stamp(Free):
            TEXT("Fuel includes protected reserves"),Note,1.05,370);
        for(int I=0;I<N;++I)Row(36,439+I*27,C.Orders[I].Id+TEXT("    /    ")+Copy.Receipts[I].Outcome,Paper);
        if(!N){
            Row(36,439,TEXT("Veyra has invaded Lydon. Protect the evacuation while US reinforcements await orders."),Note);
            Row(36,466,TEXT("Committing relief now leaves it busy for tomorrow's sailing."),Note);
        }
        Row(36,491,!View->Theatre.Error.IsEmpty()?View->Theatre.Error:D.Message.IsEmpty()?TEXT("M    Explore Orra     /     Pacific shipping and weather     /     Offline survey"):D.Message,Gold);
        Row(36,528,TEXT("Tab    Switch role       R    Reset       P    Next case       Changing role or case resets both orders."),Note,1.07);
    }
    if(D.Atlas)Row(36,521,FString::Printf(TEXT("Left / right    Shift start 6 h       Up / down    Duration  %d h       Start  +%d h"),D.Duration,D.Hour),Sea);
    Box(36,566,1008,1,Sea);
    Row(36,584,TEXT("C   Campaign     K   Kingston     I   Import atlas     O   Orra layer     F7   Contrast     X   Bridge"),Sea,1.19);
}
