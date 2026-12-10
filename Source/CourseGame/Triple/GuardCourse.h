#pragma once
#include "CoreMinimal.h"
#include "AIController.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BehaviorTree/Decorators/BTDecorator_Blackboard.h"
#include "GuardCourse.generated.h"
class UBlasterComponent; class UBehaviorTree;
UENUM(BlueprintType) enum class EGuardCourseState:uint8 { Disabled, Engage, Recover, Patrol };
UCLASS()
class COURSEGAME_API AGuardCourseController:public AAIController {
 GENERATED_BODY()
public:
 AGuardCourseController();
 virtual void OnPossess(APawn*) override;
 virtual void Tick(float) override;
 virtual void EndPlay(const EEndPlayReason::Type) override;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float LossTimeout=1.f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float SightRange=360.f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bDisabled=false;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) bool bUseTree=true;
 UPROPERTY() TObjectPtr<UBlasterComponent> Gun;
 UPROPERTY() TObjectPtr<UBehaviorTree> PolicyTree;
 TWeakObjectPtr<AActor> Candidate;
 EGuardCourseState State=EGuardCourseState::Patrol;
 float LastSeen=-1000; FVector LastSeenPosition=FVector::ZeroVector;
 float PatrolLeft=100,PatrolRight=280; bool TowardRight=true; bool bVisible=false;
 int32 SensingPasses=0,CancelCount=0,ActionRequests=0;
 FTimerHandle SenseTimer,FireTimer;
 bool HasLineOfSight(AActor* Target) const;
 void Sense();
 void ApplyObservation(AActor* Target,bool Visible,float Now);
 static EGuardCourseState ChooseState(bool Alive,bool Disabled,bool Visible,bool RecentlyLost);
 void BeginFireAction();
 void TryAttack();
 void CancelAction();
 void PatrolStep(float Dt);
 void SetTreePolicy(bool UseTree);
 bool IsFiring() const;
 AActor* BlackboardTarget() const;
};
UCLASS()
class COURSEGAME_API UGuardFireTask:public UBTTaskNode {
 GENERATED_BODY()
public:
 UGuardFireTask();
 virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent&,uint8*) override;
 virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent&,uint8*) override;
 virtual void TickTask(UBehaviorTreeComponent&,uint8*,float) override;
};
UCLASS()
class COURSEGAME_API UGuardPatrolTask:public UBTTaskNode {
 GENERATED_BODY()
public:
 UGuardPatrolTask();
 virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent&,uint8*) override;
 virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent&,uint8*) override;
 virtual void TickTask(UBehaviorTreeComponent&,uint8*,float) override;
};
UCLASS()
class COURSEGAME_API UGuardKeyDecorator:public UBTDecorator_Blackboard {
 GENERATED_BODY()
public:
 void Configure(FName Key);
};
