#include "Triple/GuardCourse.h"
#include "BrainComponent.h"
#include "Gameplay/RunnerCharacter.h"
#include "Week04/HealthComponent.h"
#include "Week05/BlasterComponent.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
AGuardCourseController::AGuardCourseController(){PrimaryActorTick.bCanEverTick=true;}
void AGuardCourseController::OnPossess(APawn* P){
 Super::OnPossess(P);
 UClass* WC=LoadClass<UBlasterComponent>(nullptr,TEXT("/Game/Course/Week05/BP_Weapon.BP_Weapon_C"));
 Gun=NewObject<UBlasterComponent>(P,WC?WC:UBlasterComponent::StaticClass());P->AddInstanceComponent(Gun);Gun->RegisterComponent();Gun->Ammo=1000;Gun->Damage=5;
 if(auto* R=Cast<ARunnerCharacter>(P))R->GetCharacterMovement()->MaxWalkSpeed=55;
 PolicyTree=LoadObject<UBehaviorTree>(nullptr,TEXT("/Game/Course/Module09/BT_Guard.BT_Guard"));
 if(PolicyTree){UBlackboardComponent* B=nullptr;UseBlackboard(PolicyTree->BlackboardAsset,B);if(bUseTree)RunBehaviorTree(PolicyTree);}
 GetWorldTimerManager().SetTimer(SenseTimer,this,&AGuardCourseController::Sense,.2f,true);
}
bool AGuardCourseController::HasLineOfSight(AActor* T) const{
 if(!IsValid(T)||!GetPawn())return false;
 if(FVector::Dist2D(GetPawn()->GetActorLocation(),T->GetActorLocation())>SightRange)return false;
 FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(GuardSight),false,GetPawn());
 return !GetWorld()->LineTraceSingleByChannel(Hit,GetPawn()->GetActorLocation(),T->GetActorLocation(),ECC_Visibility,Q)||Hit.GetActor()==T;
}
EGuardCourseState AGuardCourseController::ChooseState(bool Alive,bool Disabled,bool Visible,bool RecentlyLost){
 if(!Alive||Disabled)return EGuardCourseState::Disabled;
 if(Visible)return EGuardCourseState::Engage;
 return RecentlyLost?EGuardCourseState::Recover:EGuardCourseState::Patrol;
}
void AGuardCourseController::Sense(){
 ++SensingPasses;AActor* T=Candidate.Get();ApplyObservation(T,HasLineOfSight(T),GetWorld()->GetTimeSeconds());
}
void AGuardCourseController::ApplyObservation(AActor* T,bool Visible,float Now){
 auto* BB=GetBlackboardComponent();if(!BB)return;
 auto* H=GetPawn()?GetPawn()->FindComponentByClass<UHealthComponent>():nullptr;
 const bool Alive=H&&H->GetHealth()>0;
 Visible=Visible&&IsValid(T);
 if(Visible){LastSeen=Now;LastSeenPosition=T->GetActorLocation();BB->SetValueAsObject(TEXT("TargetActor"),T);}

 // LAB09_LOSS_BEGIN
 if(!Visible)BB->ClearValue(TEXT("TargetActor"));
 const bool Recent=!Visible&&Now-LastSeen<LossTimeout;
 bVisible=Visible;
 const auto Next=ChooseState(Alive,bDisabled,Visible,Recent);
 // LAB09_LOSS_END

 if(Next!=State){UE_LOG(LogTemp,Display,TEXT("M09_STATE agent=%s state=%d target=%s time=%.3f"),*GetName(),int32(Next),*GetNameSafe(BlackboardTarget()),Now);State=Next;}
 BB->SetValueAsBool(TEXT("Disabled"),State==EGuardCourseState::Disabled);
 BB->SetValueAsBool(TEXT("CanAttack"),State==EGuardCourseState::Engage);
 if(!bUseTree){if(State==EGuardCourseState::Engage){if(!IsFiring())BeginFireAction();}else CancelAction();}
}
AActor* AGuardCourseController::BlackboardTarget()const{return GetBlackboardComponent()?Cast<AActor>(GetBlackboardComponent()->GetValueAsObject(TEXT("TargetActor"))):nullptr;}
void AGuardCourseController::BeginFireAction(){if(IsFiring())return;TryAttack();GetWorldTimerManager().SetTimer(FireTimer,this,&AGuardCourseController::TryAttack,.25f,true);}
void AGuardCourseController::TryAttack(){
 AActor* T=BlackboardTarget();
 // Action-time validation is supplied in the skeleton, independently of last sensing.
 if(!IsValid(T)||bDisabled||State!=EGuardCourseState::Engage||!HasLineOfSight(T)||!Gun)return;
 auto* R=Cast<ARunnerCharacter>(GetPawn());if(!R)return;
 R->FacingX=T->GetActorLocation().X>=R->GetActorLocation().X?1.f:-1.f;
 ++ActionRequests;Gun->TryFire();
}
void AGuardCourseController::CancelAction(){
 // LAB09_CANCEL_BEGIN
 const bool Active=IsFiring();
 GetWorldTimerManager().ClearTimer(FireTimer);
 if(auto* R=Cast<ARunnerCharacter>(GetPawn())){R->ConsumeMovementInputVector();R->GetCharacterMovement()->StopMovementImmediately();}
 if(Active)++CancelCount;
 // LAB09_CANCEL_END
}
bool AGuardCourseController::IsFiring()const{return GetWorld()&&GetWorld()->GetTimerManager().TimerExists(FireTimer);}
void AGuardCourseController::PatrolStep(float){
 auto* R=Cast<ARunnerCharacter>(GetPawn());if(!R||State!=EGuardCourseState::Patrol)return;
 const float X=R->GetActorLocation().X;if(X>=PatrolRight)TowardRight=false;if(X<=PatrolLeft)TowardRight=true;
 R->AddMovementInput(FVector(1,0,0),TowardRight?1.f:-1.f);
}
void AGuardCourseController::Tick(float Dt){Super::Tick(Dt);if(!bUseTree)PatrolStep(Dt);}
void AGuardCourseController::SetTreePolicy(bool UseTree){
 CancelAction();if(BrainComponent)BrainComponent->StopLogic(TEXT("Policy switch"));bUseTree=UseTree;if(bUseTree&&PolicyTree)RunBehaviorTree(PolicyTree);Sense();
}
void AGuardCourseController::EndPlay(const EEndPlayReason::Type R){GetWorldTimerManager().ClearAllTimersForObject(this);Super::EndPlay(R);}
UGuardFireTask::UGuardFireTask(){NodeName=TEXT("Shared weapon request - cancel on abort");bNotifyTick=true;}
EBTNodeResult::Type UGuardFireTask::ExecuteTask(UBehaviorTreeComponent& O,uint8*){auto* C=Cast<AGuardCourseController>(O.GetAIOwner());if(!C||!IsValid(C->BlackboardTarget()))return EBTNodeResult::Failed;C->BeginFireAction();return EBTNodeResult::InProgress;}
EBTNodeResult::Type UGuardFireTask::AbortTask(UBehaviorTreeComponent& O,uint8*){if(auto* C=Cast<AGuardCourseController>(O.GetAIOwner()))C->CancelAction();return EBTNodeResult::Aborted;}
void UGuardFireTask::TickTask(UBehaviorTreeComponent& O,uint8*,float){auto* C=Cast<AGuardCourseController>(O.GetAIOwner());if(!C||C->State!=EGuardCourseState::Engage){if(C)C->CancelAction();FinishLatentTask(O,EBTNodeResult::Failed);}}
UGuardPatrolTask::UGuardPatrolTask(){NodeName=TEXT("Patrol / wait through recovery");bNotifyTick=true;}
EBTNodeResult::Type UGuardPatrolTask::ExecuteTask(UBehaviorTreeComponent&,uint8*){return EBTNodeResult::InProgress;}
EBTNodeResult::Type UGuardPatrolTask::AbortTask(UBehaviorTreeComponent& O,uint8*){if(auto* C=Cast<AGuardCourseController>(O.GetAIOwner()))C->CancelAction();return EBTNodeResult::Aborted;}
void UGuardPatrolTask::TickTask(UBehaviorTreeComponent& O,uint8*,float Dt){if(auto* C=Cast<AGuardCourseController>(O.GetAIOwner()))C->PatrolStep(Dt);}
void UGuardKeyDecorator::Configure(FName Key){BlackboardKey.SelectedKeyName=Key;OperationType=uint8(EBasicKeyOperation::Set);FlowAbortMode=EBTFlowAbortMode::Both;NotifyObserver=EBTBlackboardRestart::ResultChange;
#if WITH_EDITORONLY_DATA
BasicOperation=EBasicKeyOperation::Set;
#endif
}
