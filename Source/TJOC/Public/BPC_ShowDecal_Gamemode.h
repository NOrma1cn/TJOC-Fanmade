#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BP_Decal.h"
#include "BPC_ShowDecal_Gamemode.generated.h" // 最后一个 include

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDecalBlocked, bool, bBlocked);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class TJOC_API UBPC_ShowDecal_Gamemode : public UActorComponent
{
    GENERATED_BODY()

public:
    // Sets default values for this component's properties
    UBPC_ShowDecal_Gamemode();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDecal")
    TArray<ABP_Decal*> AllDecals;
    bool debugmode = true;
    bool enable = false;
    APlayerController* PC;

    UPROPERTY(BlueprintAssignable, Category = "RandomDecal")
    FOnDecalBlocked OnDecalBlocked;

    UFUNCTION()
    void FindAllDecals();

    UFUNCTION(Category = "RandomDecal")
    bool GetFirstBlockedDecal();

    UFUNCTION(BlueprintCallable, Category = "RandomDecal")
    void EnableFunc();

protected:
    // Called when the game starts
    virtual void BeginPlay() override;

public:
    // Called every frame
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
};
