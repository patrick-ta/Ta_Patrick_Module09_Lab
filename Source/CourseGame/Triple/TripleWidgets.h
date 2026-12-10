#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TripleWidgets.generated.h"
class UTextBlock; class UProgressBar; class UButton; class UHealthComponent; class UBackpackState;
UCLASS()
class COURSEGAME_API UCourseHUDWidget : public UUserWidget {
 GENERATED_BODY()
public:
 UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> HealthText;
 UPROPERTY(meta=(BindWidget)) TObjectPtr<UProgressBar> HealthBar;
 UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> InventoryText;
 UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> FlowText;
 UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> HelpText;
 UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> EvidenceText;
 UPROPERTY() TObjectPtr<UHealthComponent> HealthSource;
 UPROPERTY() TObjectPtr<UBackpackState> InventorySource;
 int32 HealthCallbacks=0; int32 SnapshotReads=0; float DisplayedHealth=-1;
 virtual void NativeConstruct() override;
 virtual void NativeDestruct() override;
 UFUNCTION(BlueprintCallable) void AttachHealth(UHealthComponent* NewSource);
 UFUNCTION() void OnHealth(float Current,float Maximum);
 UFUNCTION() void RefreshInventory();
 void RenderHealth(float Current,float Maximum);
 void ShowUnavailable();
 void SetFlow(const FString& Text);
 void SetEvidence(const FString& Text);
};
UCLASS()
class COURSEGAME_API UCoursePauseWidget : public UUserWidget {
 GENERATED_BODY()
public:
 UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> ResumeButton;
 UPROPERTY(meta=(BindWidget)) TObjectPtr<UButton> RestartButton;
 UPROPERTY(meta=(BindWidget)) TObjectPtr<UTextBlock> FocusText;
 int32 Selected=0;
 virtual void NativeConstruct() override;
 virtual FReply NativeOnPreviewKeyDown(const FGeometry&,const FKeyEvent&) override;
 bool HandleMenuKey(FKey Key);
 void FocusChoice(int32 Index);
 UFUNCTION() void Resume();
 UFUNCTION() void Restart();
};
