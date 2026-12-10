#include "Triple/TripleVerification.h"
#include "Triple/TripleFramework.h"
#include "Triple/TripleWidgets.h"
#include "Triple/GuardCourse.h"
#include "Triple/RoomCourse.h"
#include "Week04/HealthComponent.h"
#include "Week04/TargetCrate.h"
#include "Week05/BlasterComponent.h"
#include "Gameplay/RunnerCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "Module07/BackpackState.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "TimerManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
ATripleVerification::ATripleVerification(){PrimaryActorTick.bCanEverTick=true;}
void ATripleVerification::Check(const FString& Name,bool Pass){Failed|=!Pass;Rows+=Name+(Pass?TEXT(",PASS\n"):TEXT(",FAIL\n"));UE_LOG(LogTemp,Display,TEXT("TRIPLE_TEST %s %s"),*Name,Pass?TEXT("PASS"):TEXT("FAIL"));}
void ATripleVerification::Tick(float Dt){
 Super::Tick(Dt);Elapsed+=Dt;
 if(Phase==0&&Elapsed>1){Start();Phase=1;Elapsed=0;}
 else if(Phase==1){
  if(Lesson==10&&!Baseline&&PC&&PC->GetPawn())PC->GetPawn()->AddMovementInput(FVector(1,0,0),1);
  if(Elapsed>1.5f){
   if(Lesson==9&&TestGuard){Check(TEXT("BT_fire_branch_started"),Baseline||TestGuard->IsFiring());TestGuard->bDisabled=true;TestGuard->Sense();RequestsBeforeAbort=TestGuard->ActionRequests;}
   Phase=2;Elapsed=0;
  }
 }else if(Phase==2&&Elapsed>0.7f){Finish();Phase=3;Elapsed=0;}
 else if(Phase==3&&Elapsed>1){FPlatformMisc::RequestExitWithStatus(false,Failed?1:0);SetActorTickEnabled(false);}
}
void ATripleVerification::Start(){
 Baseline=FParse::Param(FCommandLine::Get(),TEXT("LabBaseline"));
 auto* Mode=Cast<ATripleGameMode>(GetWorld()->GetAuthGameMode());Lesson=Mode?Mode->LessonNumber:0;
 PC=Cast<ATripleController>(GetWorld()->GetFirstPlayerController());
 Check(TEXT("Scaffold_controller_widgets_pawn"),PC&&PC->CourseHUD&&PC->PausePanel&&PC->GetPawn());if(!PC||!PC->CourseHUD||!PC->GetPawn())return;
 PC->StartPlay();
 Check(TEXT("Scaffold_health_100"),PC->GetPawn()->FindComponentByClass<UHealthComponent>()->GetHealth()==100);
 auto* Inv=Cast<UBackpackState>(GetGameInstance());
 Check(TEXT("Prerequisite_inventory_model"),Inv&&Inv->GetEntries().Num()>0&&Inv->GetEntries()[0].Quantity==4);
 if(Lesson==8)Test08();if(Lesson==9)Test09();if(Lesson==10)Test10();
}
void ATripleVerification::Test08(){
 auto* HUD=PC->CourseHUD.Get();auto* Health=PC->GetPawn()->FindComponentByClass<UHealthComponent>();
 Check(TEXT("Initial_snapshot"),Baseline?HUD->DisplayedHealth==-1:HUD->DisplayedHealth==100);
 if(Baseline){PC->SetMenuOpen(true);Check(TEXT("TODO_menu_unfinished"),!PC->bMenuOpen);Check(TEXT("TODO_attach_unfinished"),HUD->HealthCallbacks==0);return;}
 int32 Before=HUD->HealthCallbacks;HUD->AttachHealth(Health);HUD->AttachHealth(Health);Health->ApplyDamage(25);
 Check(TEXT("Reattach_unique_subscription"),HUD->HealthCallbacks==Before+1&&HUD->DisplayedHealth==75);
 HUD->AttachHealth(nullptr);Check(TEXT("Unavailable_display"),HUD->DisplayedHealth==-1&&HUD->HealthText->GetText().ToString().Contains(TEXT("unavailable")));
 Before=HUD->HealthCallbacks;Health->ApplyDamage(1);Check(TEXT("Old_model_detached"),Before==HUD->HealthCallbacks);
 HUD->AttachHealth(Health);Check(TEXT("Snapshot_after_detach"),HUD->DisplayedHealth==74);
 for(int32 I=0;I<3;++I){
  auto* Old=Health;PC->RequestRestart();Health=PC->GetPawn()->FindComponentByClass<UHealthComponent>();
  Check(FString::Printf(TEXT("Respawn_%d_new_model_snapshot"),I+1),Health!=Old&&HUD->HealthSource==Health&&HUD->DisplayedHealth==100);
  Before=HUD->HealthCallbacks;Health->ApplyDamage(25);
  Check(FString::Printf(TEXT("Respawn_%d_one_callback"),I+1),HUD->HealthCallbacks==Before+1&&HUD->DisplayedHealth==75);
 }
 Health->ApplyDamage(50);Check(TEXT("Low_health_has_text"),HUD->HealthText->GetText().ToString().Contains(TEXT("LOW HEALTH")));
 auto* Pawn=Cast<ARunnerCharacter>(PC->GetPawn());
 for(int32 I=0;I<4;++I){
  PC->SetMenuOpen(true);
  Check(FString::Printf(TEXT("Menu_%d_focus_and_gate"),I),PC->bMenuOpen&&PC->PausePanel->Selected==0&&!Pawn->bGameplayEnabled&&PC->IsMoveInputIgnored());
  Check(FString::Printf(TEXT("Menu_%d_local_not_world_pause"),I),!PC->IsPaused());
  PC->PausePanel->HandleMenuKey(EKeys::Escape);
  Check(FString::Printf(TEXT("Resume_%d_restores_live_pawn"),I),!PC->bMenuOpen&&Pawn->bGameplayEnabled&&!PC->IsMoveInputIgnored());
 }
 PC->SetMenuOpen(true);PC->PausePanel->HandleMenuKey(EKeys::Down);Check(TEXT("Keyboard_select_restart"),PC->PausePanel->Selected==1&&PC->PausePanel->FocusText->GetText().ToString().Contains(TEXT("RESTART selected")));
 APawn* OldPawn=PC->GetPawn();PC->PausePanel->HandleMenuKey(EKeys::Enter);Check(TEXT("Keyboard_restart_activates"),PC->GetPawn()!=OldPawn&&!PC->bMenuOpen&&HUD->DisplayedHealth==100);
 PC->KillPlayer();Check(TEXT("Death_flow"),PC->Flow==ECourseFlow::Lost);
 PC->SetMenuOpen(true);PC->SetMenuOpen(false);Check(TEXT("Dead_pawn_not_reenabled"),!Cast<ARunnerCharacter>(PC->GetPawn())->bGameplayEnabled);
 PC->RequestRestart();PC->Win();Check(TEXT("Win_flow"),PC->Flow==ECourseFlow::Won);PC->RequestRestart();PC->DamagePlayer();
}
void ATripleVerification::Test09(){
 auto* M=Cast<ATripleGameMode>(GetWorld()->GetAuthGameMode());
 Check(TEXT("Scaffold_guard_blackboard"),M&&M->Guards.Num()>0&&M->Guards[0]->GetBlackboardComponent());
 if(!M||M->Guards.IsEmpty())return;
 Check(TEXT("Fixtures_wall_and_second_guard"),Baseline?M->Guards.Num()==1&&!M->Occluder:M->Guards.Num()==2&&IsValid(M->Occluder));
 for(auto G:M->Guards){G->bDisabled=true;G->Sense();}
 auto* A=M->SpawnGuard(10000);auto* B=M->SpawnGuard(11000);Fixtures.Add(A->GetPawn());Fixtures.Add(A);Fixtures.Add(B->GetPawn());Fixtures.Add(B);
 A->SetTreePolicy(false);B->SetTreePolicy(false);GetWorldTimerManager().ClearTimer(A->SenseTimer);GetWorldTimerManager().ClearTimer(B->SenseTimer);
 A->GetPawn()->SetActorLocation(FVector(10000,0,1000));B->GetPawn()->SetActorLocation(FVector(11000,0,1000));
 Cast<ARunnerCharacter>(A->GetPawn())->GetCharacterMovement()->DisableMovement();Cast<ARunnerCharacter>(B->GetPawn())->GetCharacterMovement()->DisableMovement();
 auto* TA=GetWorld()->SpawnActor<ATargetCrate>(FVector(10200,0,1000),FRotator::ZeroRotator);auto* TB=GetWorld()->SpawnActor<ATargetCrate>(FVector(11200,0,1000),FRotator::ZeroRotator);Fixtures.Add(TA);Fixtures.Add(TB);
 A->ApplyObservation(TA,true,10);B->ApplyObservation(TB,true,10);
 Check(TEXT("Independent_blackboards"),A->BlackboardTarget()==TA&&B->BlackboardTarget()==TB);
 A->ApplyObservation(TA,false,10.5f);
 Check(TEXT("Lost_target_cleared"),Baseline?A->BlackboardTarget()==TA:A->BlackboardTarget()==nullptr);
 Check(TEXT("Recovery_before_timeout"),Baseline?A->State==EGuardCourseState::Patrol:A->State==EGuardCourseState::Recover);
 Check(TEXT("Loss_cancels_fire_timer"),Baseline?A->IsFiring():!A->IsFiring());
 A->ApplyObservation(nullptr,false,11);Check(TEXT("Exact_timeout_returns_patrol"),A->State==EGuardCourseState::Patrol);
 TA->Destroy();A->ApplyObservation(TA,false,12);Check(TEXT("Destroyed_target_safe"),!IsValid(A->BlackboardTarget()));
 Check(TEXT("Other_agent_unchanged"),B->BlackboardTarget()==TB);
 auto* Wall=GetWorld()->SpawnActor<AActor>();Fixtures.Add(Wall);auto* Box=NewObject<UBoxComponent>(Wall);Wall->SetRootComponent(Box);Wall->AddInstanceComponent(Box);Box->SetBoxExtent(FVector(5,40,80));Box->SetCollisionProfileName(TEXT("BlockAll"));Box->RegisterComponent();Wall->SetActorLocation(FVector(11100,0,1000));
 Check(TEXT("Real_occlusion_trace"),!B->HasLineOfSight(TB));
 Wall->Destroy();Check(TEXT("Unoccluded_trace"),B->HasLineOfSight(TB));
 B->CancelAction();Check(TEXT("Explicit_cancel_timer"),Baseline?B->IsFiring():!B->IsFiring());
 B->Candidate=TB;B->SetTreePolicy(true);B->Sense();TestGuard=B;
 Check(TEXT("Tree_asset_present"),B->PolicyTree&&B->PolicyTree->RootNode&&B->GetBrainComponent());
 Check(TEXT("FSM_disabled_priority"),AGuardCourseController::ChooseState(true,true,true,true)==EGuardCourseState::Disabled);
 Check(TEXT("FSM_recover_policy"),AGuardCourseController::ChooseState(true,false,false,true)==EGuardCourseState::Recover);
}
void ATripleVerification::Test10(){
 auto* M=Cast<ATripleGameMode>(GetWorld()->GetAuthGameMode());auto* Gen=M?M->Generator.Get():nullptr;
 Check(TEXT("Scaffold_known_good_rooms"),Gen&&Gen->Rooms.Num()>=2);if(!Gen)return;
 FString Reason;auto G=ARoomCourseGenerator::BuildDescriptors(42,3);
 if(Baseline){Check(TEXT("TODO_validator_unfinished"),!ARoomCourseGenerator::Validate(G,0,2,Reason));Check(TEXT("TODO_transaction_unfinished"),!Gen->TryReplace(G,0,2));return;}
 Check(TEXT("Empty_rejected"),!ARoomCourseGenerator::Validate({},0,0,Reason));
 Check(TEXT("Invalid_start_rejected"),!ARoomCourseGenerator::Validate(G,-1,2,Reason));
 Check(TEXT("Invalid_exit_rejected"),!ARoomCourseGenerator::Validate(G,0,3,Reason));
 auto Bad=G;Bad[0].Links.Add(999);Check(TEXT("Malformed_link_rejected"),!ARoomCourseGenerator::Validate(Bad,0,2,Reason));
 Bad=G;Bad[1].Id=0;Check(TEXT("Duplicate_ID_rejected"),!ARoomCourseGenerator::Validate(Bad,0,2,Reason));
 Bad=G;Bad[1].Links={0};Check(TEXT("Disconnected_exit_rejected"),!ARoomCourseGenerator::Validate(Bad,0,2,Reason));
 Bad=G;Bad[0].Links.Add(0);Check(TEXT("Cycle_terminates"),ARoomCourseGenerator::Validate(Bad,0,2,Reason));
 Check(TEXT("Oversized_generation_rejected"),ARoomCourseGenerator::BuildDescriptors(1,11).IsEmpty());
 for(int32 Seed=0;Seed<10;++Seed){auto A=ARoomCourseGenerator::BuildDescriptors(Seed,3);auto B=ARoomCourseGenerator::BuildDescriptors(Seed,3);Check(FString::Printf(TEXT("Seed_%d_valid_reproducible"),Seed),ARoomCourseGenerator::Validate(A,0,2,Reason)&&ARoomCourseGenerator::Summary(A,Seed)==ARoomCourseGenerator::Summary(B,Seed));}
 Check(TEXT("Student_seed_batch"),ARoomCourseGenerator::RunSeedBatch(Reason));
 Check(TEXT("Valid_transaction"),Gen->TryReplace(G,0,2)&&Gen->Rooms.Num()==3);
 auto* First=Gen->Rooms[0].Get();Bad=G;Bad[0].Links.Add(999);
 Check(TEXT("Failed_generation_retains_layout"),!Gen->TryReplace(Bad,0,2)&&Gen->Rooms.Num()==3&&Gen->Rooms[0]==First);
 Check(TEXT("Failure_records_seed_version"),Gen->LastReport.Contains(TEXT("seed="))&&Gen->LastReport.Contains(TEXT("version="))&&Gen->LastReport.Contains(TEXT("REJECTED")));
 Check(TEXT("Connector_capsule_clearance"),Gen->PhysicalConnectorClear(0));
 auto* Wall=GetWorld()->SpawnActor<AActor>();auto* Box=NewObject<UBoxComponent>(Wall);Wall->SetRootComponent(Box);Wall->AddInstanceComponent(Box);Box->SetBoxExtent(FVector(5,40,50));Box->SetCollisionProfileName(TEXT("BlockAll"));Box->RegisterComponent();Wall->SetActorLocation(FVector(640,0,40));
 Check(TEXT("Graph_pass_does_not_prove_geometry"),ARoomCourseGenerator::Validate(G,0,2,Reason)&&!Gen->PhysicalConnectorClear(0));Wall->Destroy();
 PC->GetPawn()->SetActorLocation(FVector(600,0,34));Cast<ARunnerCharacter>(PC->GetPawn())->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 if(PC->CourseHUD)PC->CourseHUD->SetEvidence(TEXT("SEED 42 | VERSION 1 | 10 seeds tested | moving real character across connector"));
}
void ATripleVerification::Finish(){
 if(Lesson==9&&TestGuard){
  Check(TEXT("BT_abort_clears_fire"),Baseline?TestGuard->IsFiring():!TestGuard->IsFiring());
  Check(TEXT("Disabled_no_new_requests"),TestGuard->ActionRequests==RequestsBeforeAbort);
  Check(TEXT("Guard_stays_on_plane"),FMath::Abs(TestGuard->GetPawn()->GetActorLocation().Y)<.1f);
 }
 if(Lesson==10&&!Baseline&&PC&&PC->GetPawn()){auto* R=Cast<ARunnerCharacter>(PC->GetPawn());Check(TEXT("Real_character_crossed_connector"),R->GetActorLocation().X>660&&FMath::Abs(R->GetActorLocation().Y)<.1f&&R->GetCharacterMovement()->IsMovingOnGround());}
 for(auto A:Fixtures)if(IsValid(A))A->Destroy();
 Rows+=Failed?TEXT("Overall,FAIL\n"):TEXT("Overall,PASS\n");
 FString Dir=FPaths::ProjectSavedDir()/TEXT("Verification");IFileManager::Get().MakeDirectory(*Dir,true);
 FFileHelper::SaveStringToFile(Rows,*(Dir/FString::Printf(TEXT("Module%02d.csv"),Lesson)));
 if(PC&&PC->CourseHUD)PC->CourseHUD->SetEvidence(FString::Printf(TEXT("MODULE %02d %s TEST: %s | detailed evidence in Saved/Verification"),Lesson,Baseline?TEXT("STARTER"):TEXT("COMPLETED"),Failed?TEXT("FAIL"):TEXT("PASS")));
 if(FParse::Param(FCommandLine::Get(),TEXT("TripleCapture")))FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("Module%02d.png"),Lesson),true,false);
}

