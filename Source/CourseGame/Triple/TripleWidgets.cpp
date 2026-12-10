#include "Triple/TripleWidgets.h"
#include "Triple/TripleFramework.h"
#include "Week04/HealthComponent.h"
#include "Module07/BackpackState.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/Button.h"
#include "InputCoreTypes.h"
void UCourseHUDWidget::NativeConstruct() {
 Super::NativeConstruct();
 InventorySource=Cast<UBackpackState>(GetGameInstance());
 if(InventorySource)InventorySource->OnInventoryChanged.AddUniqueDynamic(this,&UCourseHUDWidget::RefreshInventory);
 RefreshInventory();ShowUnavailable();
}
void UCourseHUDWidget::NativeDestruct() {
 AttachHealth(nullptr);
 if(InventorySource)InventorySource->OnInventoryChanged.RemoveDynamic(this,&UCourseHUDWidget::RefreshInventory);
 InventorySource=nullptr;Super::NativeDestruct();
}
void UCourseHUDWidget::AttachHealth(UHealthComponent* NewSource) {
 // LAB08_ATTACH_BEGIN
 if(IsValid(HealthSource))HealthSource->OnHealthChanged.RemoveDynamic(this,&UCourseHUDWidget::OnHealth);
 HealthSource=IsValid(NewSource)?NewSource:nullptr;
 if(HealthSource) {
  HealthSource->OnHealthChanged.AddUniqueDynamic(this,&UCourseHUDWidget::OnHealth);
  ++SnapshotReads;RenderHealth(HealthSource->GetHealth(),HealthSource->GetMaximum());
 } else ShowUnavailable();
 // LAB08_ATTACH_END
}
void UCourseHUDWidget::OnHealth(float Current,float Maximum) {
 ++HealthCallbacks;RenderHealth(Current,Maximum);
 UE_LOG(LogTemp,Display,TEXT("M08_HEALTH_CALLBACK count=%d value=%.0f source=%s"),HealthCallbacks,Current,*GetNameSafe(HealthSource));
}
void UCourseHUDWidget::RenderHealth(float Current,float Maximum) {
 DisplayedHealth=Current;
 const bool Low=Current>0 && Maximum>0 && Current/Maximum<=.25f;
 if(HealthText)HealthText->SetText(FText::FromString(FString::Printf(TEXT("HEALTH %.0f / %.0f%s"),Current,Maximum,Current<=0?TEXT(" - DEAD"):Low?TEXT(" - LOW HEALTH"):TEXT(""))));
 if(HealthBar){HealthBar->SetPercent(Maximum>0?FMath::Clamp(Current/Maximum,0.f,1.f):0);HealthBar->SetFillColorAndOpacity(Low?FLinearColor::Red:FLinearColor(0,.75f,.65f));}
}
void UCourseHUDWidget::ShowUnavailable() {DisplayedHealth=-1;if(HealthText)HealthText->SetText(FText::FromString(TEXT("HEALTH unavailable - waiting for a live model")));if(HealthBar)HealthBar->SetPercent(0);}
void UCourseHUDWidget::SetFlow(const FString& Text){if(FlowText)FlowText->SetText(FText::FromString(Text));}
void UCourseHUDWidget::SetEvidence(const FString& Text){if(EvidenceText)EvidenceText->SetText(FText::FromString(Text));}
void UCourseHUDWidget::RefreshInventory() {
 int32 Cells=0,Keys=0;
 if(InventorySource)for(const auto& E:InventorySource->GetEntries()){if(E.ItemId==TEXT("Cell"))Cells=E.Quantity;if(E.ItemId==TEXT("Key"))Keys=E.Quantity;}
 if(InventoryText)InventoryText->SetText(FText::FromString(FString::Printf(TEXT("INVENTORY  Cells: %d   Keys: %d | G add cell | F5 save | F9 load"),Cells,Keys)));
}
void UCoursePauseWidget::NativeConstruct(){Super::NativeConstruct();SetIsFocusable(true);if(ResumeButton)ResumeButton->OnClicked.AddUniqueDynamic(this,&UCoursePauseWidget::Resume);if(RestartButton)RestartButton->OnClicked.AddUniqueDynamic(this,&UCoursePauseWidget::Restart);}
void UCoursePauseWidget::FocusChoice(int32 Index){
 Selected=FMath::Clamp(Index,0,1);
 if(FocusText)FocusText->SetText(FText::FromString(Selected==0?TEXT("> RESUME selected | Up/Down or Tab | Enter/A activate | Esc/B close"):TEXT("> RESTART selected | Up/Down or Tab | Enter/A activate | Esc/B close")));
 if(ResumeButton)ResumeButton->SetBackgroundColor(Selected==0?FLinearColor(0,.8f,.7f):FLinearColor(.2f,.2f,.2f));
 if(RestartButton)RestartButton->SetBackgroundColor(Selected==1?FLinearColor(0,.8f,.7f):FLinearColor(.2f,.2f,.2f));
 UButton* B=Selected==0?ResumeButton.Get():RestartButton.Get();if(B)B->SetUserFocus(GetOwningPlayer());
}
bool UCoursePauseWidget::HandleMenuKey(FKey Key) {
 if(Key==EKeys::Escape || Key==EKeys::Gamepad_FaceButton_Right){Resume();return true;}
 if(Key==EKeys::Up || Key==EKeys::Gamepad_DPad_Up){FocusChoice(0);return true;}
 if(Key==EKeys::Down || Key==EKeys::Tab || Key==EKeys::Gamepad_DPad_Down){FocusChoice(1-Selected);return true;}
 if(Key==EKeys::Enter || Key==EKeys::SpaceBar || Key==EKeys::Gamepad_FaceButton_Bottom){if(Selected==0)Resume();else Restart();return true;}
 return false;
}
FReply UCoursePauseWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Key){return HandleMenuKey(Key.GetKey())?FReply::Handled():Super::NativeOnPreviewKeyDown(Geometry,Key);}
void UCoursePauseWidget::Resume(){if(auto* C=Cast<ATripleController>(GetOwningPlayer()))C->SetMenuOpen(false);}
void UCoursePauseWidget::Restart(){if(auto* C=Cast<ATripleController>(GetOwningPlayer()))C->RequestRestart();}
