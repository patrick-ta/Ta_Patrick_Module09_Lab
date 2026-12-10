#include "Triple/RoomCourse.h"
#include "Gameplay/CourseRoom.h"
#include "Components/BoxComponent.h"
#include "PaperSpriteComponent.h"
#include "Engine/World.h"
TArray<FCourseRoomDesc> ARoomCourseGenerator::BuildDescriptors(int32 InSeed,int32 Count){
 TArray<FCourseRoomDesc> G;if(Count<1||Count>MaxRooms)return G;
 FRandomStream Stream(InSeed);
 for(int32 I=0;I<Count;++I){FCourseRoomDesc D;D.Id=I;D.Location=FVector(I*640,0,0);D.Type=Stream.RandRange(0,2);if(I>0)D.Links.Add(I-1);if(I+1<Count)D.Links.Add(I+1);G.Add(D);}return G;
}
bool ARoomCourseGenerator::Validate(const TArray<FCourseRoomDesc>& G,int32 Start,int32 Exit,FString& Reason){
 // LAB10_BOUNDS_BEGIN
 // TODO: reject empty/oversized G, invalid Start/Exit, non-dense IDs,
 // and every link whose index is outside G. Set a helpful Reason.

 // LAB10_BOUNDS_END
 // LAB10_BFS_BEGIN
 // TODO: BFS with a visited array and queue head index. Mark on enqueue.
 // Accept only if Exit is reached; terminate safely even with cycles.
 Reason=TEXT("Lab unfinished: implement bounds and BFS");return false;

 // LAB10_BFS_END
}
FString ARoomCourseGenerator::Summary(const TArray<FCourseRoomDesc>& G,int32 InSeed){
 FString S=FString::Printf(TEXT("seed=%d version=%d count=%d"),InSeed,GeneratorVersion,G.Num());
 for(const auto& D:G){S+=FString::Printf(TEXT("|id=%d x=%.0f type=%d links="),D.Id,D.Location.X,D.Type);for(int32 N:D.Links)S+=FString::Printf(TEXT("%d,"),N);}return S;
}
bool ARoomCourseGenerator::TryReplace(const TArray<FCourseRoomDesc>& G,int32 Start,int32 Exit){
 // LAB10_TRANSACTION_BEGIN
 // TODO: LastReport begins with Summary(G,Seed). Validate before spawning.
 // Reject and keep Rooms/LastGood on failure. Call supplied SpawnValidated
 // only for a valid graph, then update LastGood and log the outcome.
 LastReport=TEXT("Lab unfinished: known-good rooms retained");return false;

 // LAB10_TRANSACTION_END
}
bool ARoomCourseGenerator::SpawnValidated(const TArray<FCourseRoomDesc>& G){
 TArray<TObjectPtr<AActor>> Staged;
 UClass* RC=LoadClass<ACourseRoom>(nullptr,TEXT("/Game/Course/Rooms/BP_Room.BP_Room_C"));
 if(!RC)RC=LoadClass<ACourseRoom>(nullptr,TEXT("/Game/Course/BP_Room.BP_Room_C"));
 if(!RC)return false;
 for(const auto& D:G){
  FActorSpawnParameters P;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  auto* R=GetWorld()->SpawnActor<ACourseRoom>(RC,D.Location,FRotator::ZeroRotator,P);
  if(!R){for(auto A:Staged)if(IsValid(A))A->Destroy();return false;}
  Staged.Add(R);
  // Certified horizontal connector: remove internal walls, keep continuous floors.
  if(D.Id>0){R->LeftWallCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);R->LeftWallVisual->SetVisibility(false);}
  if(D.Id+1<G.Num()){R->RightWallCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);R->RightWallVisual->SetVisibility(false);}
  R->Background->SetSpriteColor(FLinearColor(.6f+.15f*D.Type,.75f,1.f));
 }
 for(auto Old:Rooms)if(IsValid(Old))Old->Destroy();Rooms=MoveTemp(Staged);return true;
}
void ARoomCourseGenerator::InstallKnownGood(){auto G=BuildDescriptors(0,2);if(SpawnValidated(G)){LastGood=G;LastReport=TEXT("Known-good two-room baseline installed");}}
void ARoomCourseGenerator::Generate(bool Malformed){auto G=BuildDescriptors(Seed,RoomCount);if(Malformed&&!G.IsEmpty())G[0].Links.Add(999);TryReplace(G,0,G.Num()-1);}
bool ARoomCourseGenerator::PhysicalConnectorClear(int32 Left) const{
 if(Left<0||Left+1>=Rooms.Num())return false;
 const float Boundary=(Left+1)*640;
 FHitResult Hit;FCollisionQueryParams Q(SCENE_QUERY_STAT(RoomConnector),false);
 return !GetWorld()->SweepSingleByChannel(Hit,FVector(Boundary-30,0,34),FVector(Boundary+30,0,34),FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(10,16),Q);
}

bool ARoomCourseGenerator::RunSeedBatch(FString& Report){
 // LAB10_BATCH_BEGIN
 // TODO: for seeds 0 through 9, build twice, validate, compare Summary,
 // and log seed/version/result. Set Report. Any failure returns false.
 Report=TEXT("Lab unfinished: implement ten-seed batch");return false;

 // LAB10_BATCH_END
}
