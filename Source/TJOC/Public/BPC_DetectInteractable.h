// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BPC_DetectInteractable.generated.h"

// Event delegate for interactable state changes
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnInteractableStateChanged, bool, bHasInteractable);


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class TJOC_API UBPC_DetectInteractable : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UBPC_DetectInteractable();
	UPROPERTY(EditAnywhere)
	bool DetectByMouse = false;
	APlayerController* PC;

	UFUNCTION()
	AActor* DetectActor();

	UFUNCTION(BlueprintCallable)
	bool CheckInteractable(AActor* Actor);

	// Event broadcasted when interactable state changes
	UPROPERTY(BlueprintAssignable, Category = "Detection Events")
	FOnInteractableStateChanged OnInteractableStateChanged;

private:
	// Track last state to detect changes
	bool bLastInteractableState = false;


protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

		
};
