#pragma once
#include "CoreMinimal.h"
#include "Week05/CombatController.h"
#include "Week05/CombatGameMode.h"
#include "TripleFramework.generated.h"
class UCourseHUDWidget; class UCoursePauseWidget; class UHealthComponent;
class AGuardCourseController; class ARoomCourseGenerator;
UENUM(BlueprintType) enum class ECourseFlow : uint8 { Start, Playing, Won, Lost };
UCLASS()
class COURSEGAME_API ATripleController : public ACombatController {
 GENERATED_BODY()
public:
 UPROPERTY() TObjectPtr<UCourseHUDWidget> CourseHUD;
 UPROPERTY() TObjectPtr<UCoursePauseWidget> PausePanel;
 UPROPERTY() TObjectPtr<UHealthComponent> DeathSource;
 ECourseFlow Flow=ECourseFlow::Start;
 int32 Lesson=8;
 virtual void BeginPlay() override;
 virtual void Tick(float) override;
 virtual void SetupInputComponent() override;
 virtual void OnPossess(APawn*) override;
 virtual void OnUnPossess() override;
 virtual void EndPlay(const EEndPlayReason::Type) override;
 UFUNCTION(BlueprintCallable) void SetMenuOpen(bool Open);
 UFUNCTION(BlueprintCallable) void RequestRestart();
 void RefreshPawnModel();
 void SetFlow(ECourseFlow NewFlow);
 void Menu(); void StartPlay(); void DamagePlayer(); void KillPlayer(); void Win();
 void AddCell(); void SaveInventory(); void LoadInventory(); void ToggleModel();
 void ToggleWall(); void ToggleGuard(); void DestroyTarget(); void TogglePolicy();
 void Generate(); void BadGenerate();
 UFUNCTION() void PlayerDied();
};
UCLASS()
class COURSEGAME_API ATripleGameMode : public ACombatGameMode {
 GENERATED_BODY()
public:
 ATripleGameMode();
 UPROPERTY(EditDefaultsOnly,BlueprintReadOnly) int32 LessonNumber=8;
 UPROPERTY() TArray<TObjectPtr<AGuardCourseController>> Guards;
 UPROPERTY() TObjectPtr<AActor> Occluder;
 UPROPERTY() TObjectPtr<ARoomCourseGenerator> Generator;
 virtual void BeginPlay() override;
 void AddGuardFixtures();
 AGuardCourseController* SpawnGuard(float X);
 void ToggleOccluder();
 void RefreshGuardTargets();
};
