#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BPI_Interactable.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UBPI_Interactable : public UInterface
{
    GENERATED_BODY()
};


class TJOC_API IBPI_Interactable
{
    GENERATED_BODY()

public:


	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void InteractTrigging(APawn* FromPawn);

	/** Please add a function description */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void InteractBack();

	// 获取交互的 Pawn (Get the interacting Pawn)
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	bool GetInteractingPawn(TSubclassOf<APawn> PawnClass);

};
