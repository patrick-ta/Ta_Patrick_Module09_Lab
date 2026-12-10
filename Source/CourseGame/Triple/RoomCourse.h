#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RoomCourse.generated.h"
USTRUCT(BlueprintType)
struct FCourseRoomDesc {
 GENERATED_BODY()
 UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 Id=0;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) FVector Location=FVector::ZeroVector;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 Type=0;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) TArray<int32> Links;
};
UCLASS()
class COURSEGAME_API ARoomCourseGenerator:public AActor {
 GENERATED_BODY()
public:
 static constexpr int32 GeneratorVersion=1;
 static constexpr int32 MaxRooms=10;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 Seed=42;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 RoomCount=3;
 UPROPERTY() TArray<TObjectPtr<AActor>> Rooms;
 UPROPERTY() TArray<FCourseRoomDesc> LastGood;
 FString LastReport;
 static TArray<FCourseRoomDesc> BuildDescriptors(int32 InSeed,int32 Count);
 static bool Validate(const TArray<FCourseRoomDesc>& G,int32 Start,int32 Exit,FString& Reason);
 static bool RunSeedBatch(FString& Report);
 static FString Summary(const TArray<FCourseRoomDesc>& G,int32 InSeed);
 bool TryReplace(const TArray<FCourseRoomDesc>& G,int32 Start,int32 Exit);
 void InstallKnownGood();
 void Generate(bool Malformed=false);
 bool PhysicalConnectorClear(int32 Left) const;
private:
 bool SpawnValidated(const TArray<FCourseRoomDesc>& G);
};
