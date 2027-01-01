#pragma once
#include "Campaign.h"

namespace Wake
{
// User files are data. The location never comes from the file or the title.
struct Workshop
{
    FString Root,Text,Revision,Message;
    TArray<FString> Undo,Redo;
    int Field=0,Column=0;
    bool Editing=false;
    FString Validate(const FString& Payload,Definition& D,FString& Profiles) const;
    FString Example(bool Blank) const;
    FString Describe(int Index) const;
    FString Value(int Index) const;
    FString Change(int Index,const FString& Input);
    FString ImportArea();
    FString ReadPublished(const FString& Id,FString& Payload) const;
    FString Publish();
    FString Restore();
    FString Store(const FString& Payload);
    FString Travel(bool Forward);
    int Count() const;
};
}
