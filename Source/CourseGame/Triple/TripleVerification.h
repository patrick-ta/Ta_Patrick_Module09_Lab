#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TripleVerification.generated.h"
class ATripleController;class AGuardCourseController;class ATargetCrate;
UCLASS()
class COURSEGAME_API ATripleVerification:public AActor{
 GENERATED_BODY()
public:
 ATripleVerification();
 virtual void Tick(float) override;
 void Check(const FString& Name,bool Pass);
 void Start();
 void Finish();
 void Test08();void Test09();void Test10();
 float Elapsed=0;int32 Phase=0;int32 Lesson=8;bool Baseline=false,Failed=false;
 FString Rows=TEXT("check,result\n");
 UPROPERTY() TObjectPtr<ATripleController> PC;
 UPROPERTY() TArray<TObjectPtr<AActor>> Fixtures;
 UPROPERTY() TObjectPtr<AGuardCourseController> TestGuard;
 int32 RequestsBeforeAbort=0;
};
