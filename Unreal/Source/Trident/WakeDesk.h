#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WakeDesk.generated.h"

UCLASS()
class UWakeDesk : public UUserWidget
{
    GENERATED_BODY()
public:
    TWeakObjectPtr<class AStudyPawn> Captain;
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void ReleaseSlateResources(bool Children) override;
    void Refresh();
private:
    TSharedPtr<class SVerticalBox> Rows;
};
