#include "Triple/TripleFramework.h"
#include "Triple/TripleWidgets.h"
#include "Triple/GuardCourse.h"
#include "Triple/RoomCourse.h"
#include "Triple/TripleVerification.h"
#include "Gameplay/RunnerCharacter.h"
#include "Gameplay/CourseRoom.h"
#include "Week04/HealthComponent.h"
#include "Week04/TargetCrate.h"
#include "Module07/BackpackState.h"
#include "Components/InputComponent.h"
#include "Components/TextBlock.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
void ATripleController::BeginPlay(){
 Super::BeginPlay();
 if(auto* M=Cast<ATripleGameMode>(GetWorld()->GetAuthGameMode()))Lesson=M->LessonNumber;
 UClass* HC=LoadClass<UCourseHUDWidget>(nullptr,TEXT("/Game/Course/Module08/WBP_HUD.WBP_HUD_C"));
 UClass* PC=LoadClass<UCoursePauseWidget>(nullptr,TEXT("/Game/Course/Module08/WBP_Pause.WBP_Pause_C"));
 CourseHUD=CreateWidget<UCourseHUDWidget>(this,HC);PausePanel=CreateWidget<UCoursePauseWidget>(this,PC);
 if(CourseHUD){CourseHUD->AddToViewport();if(CourseHUD->HelpText)CourseHUD->HelpText->SetText(FText::FromString(
  Lesson==8?TEXT("MODULE 8 | Enter start | A/D move | Space jump | J fire | H damage | K die | R restart | Esc menu | U detach/attach"):
  Lesson==9?TEXT("MODULE 9 | Enter start | O wall | B disable guards | N destroy target | R respawn | P FSM/BT | Esc menu"):
  TEXT("MODULE 10 | Enter start | A/D move | Space jump | F6 next seed | F7 invalid link | R restart | Esc menu")));
 }
 RefreshPawnModel();SetFlow(ECourseFlow::Start);
}
void ATripleController::SetupInputComponent(){
 Super::SetupInputComponent();
 InputComponent->KeyBindings.RemoveAll([](const FInputKeyBinding& B){return B.Chord.Key==EKeys::Tab||B.Chord.Key==EKeys::R||B.Chord.Key==EKeys::T;});
 InputComponent->BindKey(EKeys::Escape,IE_Pressed,this,&ATripleController::Menu);
 InputComponent->BindKey(EKeys::Tab,IE_Pressed,this,&ATripleController::Menu);
 InputComponent->BindKey(EKeys::Gamepad_Special_Right,IE_Pressed,this,&ATripleController::Menu);
 InputComponent->BindKey(EKeys::Enter,IE_Pressed,this,&ATripleController::StartPlay);
 InputComponent->BindKey(EKeys::H,IE_Pressed,this,&ATripleController::DamagePlayer);
 InputComponent->BindKey(EKeys::K,IE_Pressed,this,&ATripleController::KillPlayer);
 InputComponent->BindKey(EKeys::R,IE_Pressed,this,&ATripleController::RequestRestart);
 InputComponent->BindKey(EKeys::T,IE_Pressed,this,&ATripleController::Win);
 InputComponent->BindKey(EKeys::G,IE_Pressed,this,&ATripleController::AddCell);
 InputComponent->BindKey(EKeys::F5,IE_Pressed,this,&ATripleController::SaveInventory);
 InputComponent->BindKey(EKeys::F9,IE_Pressed,this,&ATripleController::LoadInventory);
 InputComponent->BindKey(EKeys::U,IE_Pressed,this,&ATripleController::ToggleModel);
 InputComponent->BindKey(EKeys::O,IE_Pressed,this,&ATripleController::ToggleWall);
 InputComponent->BindKey(EKeys::B,IE_Pressed,this,&ATripleController::ToggleGuard);
 InputComponent->BindKey(EKeys::N,IE_Pressed,this,&ATripleController::DestroyTarget);
 InputComponent->BindKey(EKeys::P,IE_Pressed,this,&ATripleController::TogglePolicy);
 InputComponent->BindKey(EKeys::F6,IE_Pressed,this,&ATripleController::Generate);
 InputComponent->BindKey(EKeys::F7,IE_Pressed,this,&ATripleController::BadGenerate);
}
void ATripleController::RefreshPawnModel(){
 // LAB08_REBIND_BEGIN
 if(IsValid(DeathSource))DeathSource->OnDied.RemoveDynamic(this,&ATripleController::PlayerDied);
 DeathSource=GetPawn()?GetPawn()->FindComponentByClass<UHealthComponent>():nullptr;
 if(DeathSource)DeathSource->OnDied.AddUniqueDynamic(this,&ATripleController::PlayerDied);
 if(CourseHUD)CourseHUD->AttachHealth(DeathSource);
 // LAB08_REBIND_END
}
void ATripleController::OnPossess(APawn* P){Super::OnPossess(P);RefreshPawnModel();if(auto* M=Cast<ATripleGameMode>(GetWorld()->GetAuthGameMode()))M->RefreshGuardTargets();}
void ATripleController::OnUnPossess(){if(CourseHUD)CourseHUD->AttachHealth(nullptr);if(IsValid(DeathSource))DeathSource->OnDied.RemoveDynamic(this,&ATripleController::PlayerDied);DeathSource=nullptr;Super::OnUnPossess();}
void ATripleController::EndPlay(const EEndPlayReason::Type R){if(CourseHUD)CourseHUD->RemoveFromParent();if(PausePanel)PausePanel->RemoveFromParent();Super::EndPlay(R);}
void ATripleController::SetMenuOpen(bool Open){
 if(!PausePanel)return;
 // LAB08_MENU_BEGIN
 bMenuOpen=Open;
 if(Open){
  PausePanel->AddToViewport(20);bShowMouseCursor=true;
  SetIgnoreMoveInput(true);SetIgnoreLookInput(true);
  if(auto* P=Cast<ARunnerCharacter>(GetPawn()))P->SetGameplayEnabled(false);
  FInputModeGameAndUI Mode;Mode.SetWidgetToFocus(PausePanel->TakeWidget());Mode.SetHideCursorDuringCapture(false);SetInputMode(Mode);PausePanel->FocusChoice(0);
 }else{
  PausePanel->RemoveFromParent();bShowMouseCursor=false;ResetIgnoreMoveInput();ResetIgnoreLookInput();
  FInputModeGameOnly Mode;SetInputMode(Mode);
  auto* P=Cast<ARunnerCharacter>(GetPawn());auto* H=P?P->FindComponentByClass<UHealthComponent>():nullptr;
  if(P)P->SetGameplayEnabled(Flow==ECourseFlow::Playing&&H&&H->GetHealth()>0);
 }
 // Deliberate policy: local menu gates input, world clock continues.
 UE_LOG(LogTemp,Display,TEXT("M08_MENU open=%d selected=%d"),bMenuOpen,PausePanel->Selected);
 // LAB08_MENU_END
}
void ATripleController::SetFlow(ECourseFlow NewFlow){
 Flow=NewFlow;
 if(auto* M=Cast<ATripleGameMode>(GetWorld()->GetAuthGameMode()))for(auto G:M->Guards)if(IsValid(G)){G->bDisabled=Flow!=ECourseFlow::Playing;G->Sense();}
 if(auto* P=Cast<ARunnerCharacter>(GetPawn()))P->SetGameplayEnabled(Flow==ECourseFlow::Playing&&!bMenuOpen);
 if(CourseHUD)CourseHUD->SetFlow(FString::Printf(TEXT("STATE %s | %s"),*UEnum::GetValueAsString(Flow),Flow==ECourseFlow::Start?TEXT("Press Enter to play"):Flow==ECourseFlow::Lost?TEXT("You died - R or menu Restart"):Flow==ECourseFlow::Won?TEXT("Won - R to restart"):TEXT("Playing; local menu does not pause world time")));
 UE_LOG(LogTemp,Display,TEXT("M08_FLOW %s"),*UEnum::GetValueAsString(Flow));
}
void ATripleController::Menu(){SetMenuOpen(!bMenuOpen);}
void ATripleController::StartPlay(){if(!bMenuOpen&&Flow==ECourseFlow::Start)SetFlow(ECourseFlow::Playing);}
void ATripleController::RequestRestart(){SetMenuOpen(false);RestartRunner();SetFlow(ECourseFlow::Playing);}
void ATripleController::PlayerDied(){SetFlow(ECourseFlow::Lost);}
void ATripleController::DamagePlayer(){if(!bMenuOpen&&Flow==ECourseFlow::Playing&&GetPawn())GetPawn()->FindComponentByClass<UHealthComponent>()->ApplyDamage(25);}
void ATripleController::KillPlayer(){if(!bMenuOpen&&GetPawn())GetPawn()->FindComponentByClass<UHealthComponent>()->ApplyDamage(1000);}
void ATripleController::Win(){if(!bMenuOpen)SetFlow(ECourseFlow::Won);}
void ATripleController::AddCell(){if(!bMenuOpen)if(auto* I=Cast<UBackpackState>(GetGameInstance()))I->AddItem(TEXT("Cell"),1);}
void ATripleController::SaveInventory(){if(auto* I=Cast<UBackpackState>(GetGameInstance()))I->Save();}
void ATripleController::LoadInventory(){if(auto* I=Cast<UBackpackState>(GetGameInstance()))I->Load();}
void ATripleController::ToggleModel(){if(CourseHUD)CourseHUD->AttachHealth(CourseHUD->HealthSource?nullptr:DeathSource);}
void ATripleController::ToggleWall(){if(auto* M=Cast<ATripleGameMode>(GetWorld()->GetAuthGameMode()))M->ToggleOccluder();}
void ATripleController::ToggleGuard(){if(auto* M=Cast<ATripleGameMode>(GetWorld()->GetAuthGameMode()))for(auto G:M->Guards)if(IsValid(G)){G->bDisabled=!G->bDisabled;G->Sense();}}
void ATripleController::DestroyTarget(){if(GetPawn()){APawn* Old=GetPawn();UnPossess();Old->Destroy();SetFlow(ECourseFlow::Lost);}}
void ATripleController::TogglePolicy(){if(auto* M=Cast<ATripleGameMode>(GetWorld()->GetAuthGameMode()))for(auto G:M->Guards)if(IsValid(G))G->SetTreePolicy(!G->bUseTree);}
void ATripleController::Generate(){if(auto* M=Cast<ATripleGameMode>(GetWorld()->GetAuthGameMode()))if(M->Generator){++M->Generator->Seed;M->Generator->Generate();if(CourseHUD)CourseHUD->SetEvidence(M->Generator->LastReport);}}
void ATripleController::BadGenerate(){if(auto* M=Cast<ATripleGameMode>(GetWorld()->GetAuthGameMode()))if(M->Generator){M->Generator->Generate(true);if(CourseHUD)CourseHUD->SetEvidence(M->Generator->LastReport);}}
ATripleGameMode::ATripleGameMode(){PlayerControllerClass=ATripleController::StaticClass();HUDClass=AHUD::StaticClass();}
void ATripleGameMode::BeginPlay(){
 Super::BeginPlay();
 if(LessonNumber==9){SpawnGuard(180);AddGuardFixtures();RefreshGuardTargets();}
 if(LessonNumber==10){
  for(TActorIterator<ACourseRoom> I(GetWorld());I;++I)I->Destroy();
  Generator=GetWorld()->SpawnActor<ARoomCourseGenerator>();Generator->InstallKnownGood();Generator->Generate();
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("TripleVerify")))GetWorld()->SpawnActor<ATripleVerification>();
}
AGuardCourseController* ATripleGameMode::SpawnGuard(float X){
 FActorSpawnParameters P;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 auto* C=GetWorld()->SpawnActor<AGuardCourseController>();
 auto* Pawn=GetWorld()->SpawnActor<ARunnerCharacter>(DefaultPawnClass,FVector(X,0,34),FRotator::ZeroRotator,P);
 if(!C||!Pawn)return nullptr;C->Possess(Pawn);C->bDisabled=!(Cast<ATripleController>(GetWorld()->GetFirstPlayerController()) && Cast<ATripleController>(GetWorld()->GetFirstPlayerController())->Flow==ECourseFlow::Playing);C->PatrolLeft=X-50;C->PatrolRight=X+40;Guards.Add(C);return C;
}
void ATripleGameMode::AddGuardFixtures(){
 // LAB09_FIXTURES_BEGIN
 // TODO: spawn a second guard at X=300 using SpawnGuard.
 // Create Occluder as an AActor, create a UStaticMeshComponent with NewObject,
 // assign it as RootComponent and AddInstanceComponent; load Cube.Cube from
 // /Engine/BasicShapes/Cube.Cube. Set scale (0.12,0.8,1.6), BlockAll profile,
 // RegisterComponent, and put Occluder at (390,0,96). O toggles this actor.
 // APIs: SpawnActor<AActor>, SetRootComponent, SetStaticMesh,
 // SetWorldScale3D, SetCollisionProfileName, SetActorLocation.

 // LAB09_FIXTURES_END
}
void ATripleGameMode::ToggleOccluder(){if(IsValid(Occluder)){const bool Hide=!Occluder->IsHidden();Occluder->SetActorHiddenInGame(Hide);Occluder->SetActorEnableCollision(!Hide);}}
void ATripleGameMode::RefreshGuardTargets(){for(auto G:Guards)if(IsValid(G))G->Candidate=GetWorld()->GetFirstPlayerController()?GetWorld()->GetFirstPlayerController()->GetPawn():nullptr;}

void ATripleController::Tick(float Dt){Super::Tick(Dt);if(Lesson==10&&GetPawn())if(auto* C=Cast<ACameraActor>(GetViewTarget())){FVector V=C->GetActorLocation();V.X=GetPawn()->GetActorLocation().X;C->SetActorLocation(V);}}
