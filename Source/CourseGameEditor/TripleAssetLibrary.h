#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TripleAssetLibrary.generated.h"
UCLASS()
class COURSEGAMEEDITOR_API UTripleAssetLibrary:public UBlueprintFunctionLibrary {
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable,Category="Course Build") static UObject* CreateWidgetAsset(bool Pause);
 UFUNCTION(BlueprintCallable,Category="Course Build") static UObject* CreateGuardTree();
};
