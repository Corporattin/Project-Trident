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
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    void DisplayBridge(bool Enabled);
    void Refresh();
    bool Typing() const;
    void SetField(const FString& NewValue);
    void Edit(TCHAR Key);
    bool PointerTest(TCHAR Action);
    TMap<TCHAR,TWeakPtr<class SButton>> Commands;
private:
    TWeakObjectPtr<class UGameViewportClient> DeskViewport;
    bool OriginalSuppression=false;
    TSharedPtr<class SVerticalBox> Rows;
    TSharedPtr<class SEditableTextBox> Entry;
};
