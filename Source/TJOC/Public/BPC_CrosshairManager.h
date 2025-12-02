// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Blueprint/UserWidget.h"
#include "BPC_CrosshairManager.generated.h"

/**
 * Crosshair Manager Component
 * Manages crosshair UI state and animations based on detection and mode
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class TJOC_API UBPC_CrosshairManager : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UBPC_CrosshairManager();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	// Called every frame to detect pawn changes
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

public:	
	// ========== Configuration ==========
	
	/**
	 * Crosshair widget class to spawn
	 * Set this in the editor to your crosshair UMG blueprint
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair")
	TSubclassOf<UUserWidget> CrosshairWidgetClass;

	/**
	 * Whether to auto-create and show the widget on BeginPlay
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crosshair")
	bool bAutoCreateWidget = true;

	// ========== Widget Management ==========

	/**
	 * Manually create and add the crosshair widget to viewport
	 */
	UFUNCTION(BlueprintCallable, Category = "Crosshair")
	void CreateCrosshairWidget();

	/**
	 * Get the current crosshair widget instance
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Crosshair")
	UUserWidget* GetCrosshairWidget() const { return CrosshairWidget; }

	// ========== State Management ==========

	/**
	 * Called when detection component detects interactable state change
	 * This is automatically bound to BPC_DetectInteractable events
	 */
	UFUNCTION(BlueprintCallable, Category = "Crosshair")
	void OnInteractableStateChanged(bool bHasInteractable);

	/**
	 * Set whether in mouse mode (affects crosshair behavior)
	 * Mouse mode: always visible, scales on interact
	 * FPS mode: fades in/out based on interact
	 */
	UFUNCTION(BlueprintCallable, Category = "Crosshair")
	void SetMouseMode(bool bEnabled);

	/**
	 * Get current mouse mode state
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Crosshair")
	bool IsMouseMode() const { return bIsMouseMode; }

	/**
	 * Update crosshair state (calls widget's UpdateCrosshairState function if it exists)
	 */
	UFUNCTION(BlueprintCallable, Category = "Crosshair")
	void UpdateCrosshairDisplay();

	/**
	 * Check current pawn type and auto-update mode
	 * Character = FPS mode, Others = Mouse mode
	 */
	UFUNCTION(BlueprintCallable, Category = "Crosshair")
	void CheckAndUpdateMode();

private:
	// Current crosshair widget instance
	UPROPERTY()
	UUserWidget* CrosshairWidget;

	// Current mode
	bool bIsMouseMode = false;

	// Current interactable state
	bool bHasInteractable = false;

	// Reference to player's initial character (cached for comparison)
	UPROPERTY()
	APawn* PlayerCharacter = nullptr;

	/**
	 * Call a function on the widget by name
	 */
	void CallWidgetFunction(FName FunctionName, bool bHasInteract, bool bMouseMode);
};
