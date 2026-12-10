#include "TripleAssetLibrary.h"
#include "Triple/TripleWidgets.h"
#include "Triple/GuardCourse.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Bool.h"
#include "BehaviorTree/Composites/BTComposite_Selector.h"
#include "BehaviorTree/Tasks/BTTask_Wait.h"
#include "BehaviorTreeGraph.h"
#include "EdGraphSchema_BehaviorTree.h"
#include "UObject/Package.h"
UObject* UTripleAssetLibrary::CreateWidgetAsset(bool Pause){
 const FString Name=Pause?TEXT("WBP_Pause"):TEXT("WBP_HUD");const FString Path=TEXT("/Game/Course/Module08/")+Name;
 UPackage* P=CreatePackage(*Path);
 auto* BP=Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(Pause?UCoursePauseWidget::StaticClass():UCourseHUDWidget::StaticClass(),P,*Name,BPTYPE_Normal,UWidgetBlueprint::StaticClass(),UWidgetBlueprintGeneratedClass::StaticClass()));
 if(!BP)return nullptr;
 if(!BP->WidgetTree)BP->WidgetTree=NewObject<UWidgetTree>(BP,TEXT("WidgetTree"));
 auto* T=BP->WidgetTree.Get();
 auto* Root=T->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(),TEXT("Root"));T->RootWidget=Root;
 auto* Border=T->ConstructWidget<UBorder>(UBorder::StaticClass(),TEXT("Panel"));Border->SetBrushColor(FLinearColor(.015f,.025f,.045f,.96f));Border->SetPadding(FMargin(14));
 auto* Slot=Root->AddChildToCanvas(Border);
 if(Pause){Slot->SetAnchors(FAnchors(.5f,.5f));Slot->SetAlignment(FVector2D(.5f,.5f));Slot->SetPosition(FVector2D::ZeroVector);Slot->SetSize(FVector2D(780,280));}
 else{Slot->SetAnchors(FAnchors(0,0,1,0));Slot->SetOffsets(FMargin(0,0,0,235));}
 auto* Stack=T->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("Stack"));Border->SetContent(Stack);
 auto Text=[&](FName Id,const TCHAR* Value,int32 Size){
  auto* W=T->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Id);W->SetText(FText::FromString(Value));auto Font=W->GetFont();Font.Size=Size;W->SetFont(Font);W->SetColorAndOpacity(FSlateColor(FLinearColor::White));W->SetAutoWrapText(true);Stack->AddChildToVerticalBox(W)->SetPadding(FMargin(0,2));return W;
 };
 if(Pause){
  Text(TEXT("PauseTitle"),TEXT("LOCAL MENU - world simulation continues"),24);
  Text(TEXT("FocusText"),TEXT("Resume receives focus first"),18);
  for(int32 I=0;I<2;++I){auto* B=T->ConstructWidget<UButton>(UButton::StaticClass(),I==0?TEXT("ResumeButton"):TEXT("RestartButton"));Stack->AddChildToVerticalBox(B)->SetPadding(FMargin(0,10));auto* L=T->ConstructWidget<UTextBlock>();L->SetText(FText::FromString(I==0?TEXT("Resume"):TEXT("Restart")));auto Font=L->GetFont();Font.Size=24;L->SetFont(Font);B->AddChild(L);}
 }else{
  Text(TEXT("FlowText"),TEXT("STATE Start"),22);
  Text(TEXT("HealthText"),TEXT("HEALTH unavailable"),20);
  auto* Bar=T->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(),TEXT("HealthBar"));Stack->AddChildToVerticalBox(Bar)->SetPadding(FMargin(0,5));Bar->SetPercent(0);
  Text(TEXT("InventoryText"),TEXT("Inventory"),16);Text(TEXT("HelpText"),TEXT("Controls"),16);Text(TEXT("EvidenceText"),TEXT("Open Output Log for state and test evidence."),15);
 }
 FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);FKismetEditorUtilities::CompileBlueprint(BP);BP->MarkPackageDirty();return BP;
}
UObject* UTripleAssetLibrary::CreateGuardTree(){
 UPackage* BP=CreatePackage(TEXT("/Game/Course/Module09/BB_Guard"));
 auto* BB=NewObject<UBlackboardData>(BP,TEXT("BB_Guard"),RF_Public|RF_Standalone);
 FBlackboardEntry Target;Target.EntryName=TEXT("TargetActor");auto* ObjectKey=NewObject<UBlackboardKeyType_Object>(BB);ObjectKey->BaseClass=AActor::StaticClass();Target.KeyType=ObjectKey;BB->Keys.Add(Target);
 for(FName Name:{FName(TEXT("CanAttack")),FName(TEXT("Disabled"))}){FBlackboardEntry E;E.EntryName=Name;E.KeyType=NewObject<UBlackboardKeyType_Bool>(BB);BB->Keys.Add(E);}
 FAssetRegistryModule::AssetCreated(BB);BB->MarkPackageDirty();
 UPackage* TP=CreatePackage(TEXT("/Game/Course/Module09/BT_Guard"));
 auto* Tree=NewObject<UBehaviorTree>(TP,TEXT("BT_Guard"),RF_Public|RF_Standalone);Tree->BlackboardAsset=BB;
 auto* Root=NewObject<UBTComposite_Selector>(Tree,TEXT("PrioritySelector"));Tree->RootNode=Root;
 for(int32 I=0;I<3;++I){
  FBTCompositeChild Child;
  if(I==0){auto* Wait=NewObject<UBTTask_Wait>(Tree);Wait->WaitTime=.2f;Wait->RandomDeviation=0;Child.ChildTask=Wait;}
  else if(I==1)Child.ChildTask=NewObject<UGuardFireTask>(Tree);
  else Child.ChildTask=NewObject<UGuardPatrolTask>(Tree);
  if(I<2){auto* D=NewObject<UGuardKeyDecorator>(Tree);D->Configure(I==0?FName(TEXT("Disabled")):FName(TEXT("CanAttack")));Child.Decorators.Add(D);}
  Root->Children.Add(Child);
 }
 auto* Graph=NewObject<UBehaviorTreeGraph>(Tree,TEXT("BehaviorTreeGraph"),RF_Transactional);Graph->Schema=UEdGraphSchema_BehaviorTree::StaticClass();Tree->BTGraph=Graph;
 Graph->LockUpdates();Graph->GetSchema()->CreateDefaultNodesForGraph(*Graph);Graph->OnCreated();for(int32 I=0;I<Graph->Nodes.Num();++I){Graph->Nodes[I]->NodePosX=I<2?0:(I-3)*300;Graph->Nodes[I]->NodePosY=I<2?I*150:350;}Graph->UnlockUpdates();Graph->UpdateAsset();
 FAssetRegistryModule::AssetCreated(Tree);Tree->MarkPackageDirty();return Tree;
}


