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
    bool Typing() const;
    void SetField(const FString& NewValue);
    void Edit(TCHAR Key);
private:
    TSharedPtr<class SVerticalBox> Rows;
    TSharedPtr<class SEditableTextBox> Entry;
};
