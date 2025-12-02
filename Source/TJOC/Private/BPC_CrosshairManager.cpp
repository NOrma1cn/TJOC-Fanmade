// Fill out your copyright notice in the Description page of Project Settings.


#include "BPC_CrosshairManager.h"
#include "BPC_DetectInteractable.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"

// Sets default values for this component's properties
UBPC_CrosshairManager::UBPC_CrosshairManager()
{
	// Enable tick to detect pawn changes
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f; // Check every 0.1 seconds
}


// Called when the game starts
void UBPC_CrosshairManager::BeginPlay()
{
	Super::BeginPlay();

	// Auto-create widget if enabled
	if (bAutoCreateWidget)
	{
		CreateCrosshairWidget();
	}

	// Try to bind to detection component events
	if (AActor* Owner = GetOwner())
	{
		if (UBPC_DetectInteractable* DetectComponent = Owner->FindComponentByClass<UBPC_DetectInteractable>())
		{
			// Bind to state change event
			DetectComponent->OnInteractableStateChanged.AddDynamic(this, &UBPC_CrosshairManager::OnInteractableStateChanged);
			
			UE_LOG(LogTemp, Log, TEXT("[CrosshairManager] Bound to DetectInteractable component"));
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("[CrosshairManager] No BPC_DetectInteractable component found on owner"));
		}
	}

	// Cache initial player character reference
	if (APlayerController* PC = Cast<APlayerController>(GetOwner()))
	{
		if (APawn* CurrentPawn = PC->GetPawn())
		{
			// Only cache if it's a character
			if (Cast<ACharacter>(CurrentPawn))
			{
				PlayerCharacter = CurrentPawn;
				UE_LOG(LogTemp, Log, TEXT("[CrosshairManager] Cached player character: %s"), *PlayerCharacter->GetName());
			}
		}
	}

	// Initial mode check (delayed to ensure pawn is possessed)
	FTimerHandle DelayHandle;
	GetWorld()->GetTimerManager().SetTimer(DelayHandle, [this]()
	{
		CheckAndUpdateMode();
	}, 0.1f, false);
}

void UBPC_CrosshairManager::CreateCrosshairWidget()
{
	// Don't create if already exists
	if (CrosshairWidget)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CrosshairManager] Widget already exists"));
		return;
	}

	// Check if widget class is set
	if (!CrosshairWidgetClass)
	{
		UE_LOG(LogTemp, Error, TEXT("[CrosshairManager] CrosshairWidgetClass is not set!"));
		return;
	}

	// Create widget
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
	{
		CrosshairWidget = CreateWidget<UUserWidget>(PC, CrosshairWidgetClass);
		
		if (CrosshairWidget)
		{
			// Add to viewport
			CrosshairWidget->AddToViewport();
			
			UE_LOG(LogTemp, Log, TEXT("[CrosshairManager] Crosshair widget created and added to viewport"));
			
			// Initialize widget state
			UpdateCrosshairDisplay();
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("[CrosshairManager] Failed to create widget"));
		}
	}
}

void UBPC_CrosshairManager::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Only check if we have a cached character reference
	if (!PlayerCharacter)
		return;

	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC)
		return;

	APawn* CurrentPawn = PC->GetPawn();
	if (!CurrentPawn)
		return;

	// Check if currently possessing the character (FPS mode) or something else (Mouse mode)
	bool bShouldBeFPSMode = (CurrentPawn == PlayerCharacter);
	bool bShouldBeMouseMode = !bShouldBeFPSMode;

	// Only update if mode changed
	if (bShouldBeMouseMode != bIsMouseMode)
	{
		UE_LOG(LogTemp, Log, TEXT("[CrosshairManager] Mode changed: %s (Pawn: %s)"),
			bShouldBeMouseMode ? TEXT("Mouse") : TEXT("FPS"),
			*CurrentPawn->GetName());

		SetMouseMode(bShouldBeMouseMode);

		// Update DetectInteractable
		if (UBPC_DetectInteractable* DetectComponent = PC->FindComponentByClass<UBPC_DetectInteractable>())
		{
			DetectComponent->DetectByMouse = bShouldBeMouseMode;
		}
	}
}

void UBPC_CrosshairManager::OnInteractableStateChanged(bool bHasInteract)
{
	bHasInteractable = bHasInteract;
	
	UE_LOG(LogTemp, Log, TEXT("[CrosshairManager] Interactable state changed: %s"), 
		bHasInteract ? TEXT("TRUE") : TEXT("FALSE"));
	
	// Update widget display
	UpdateCrosshairDisplay();
}

void UBPC_CrosshairManager::SetMouseMode(bool bEnabled)
{
	if (bIsMouseMode == bEnabled)
		return;
	
	bIsMouseMode = bEnabled;
	
	UE_LOG(LogTemp, Log, TEXT("[CrosshairManager] Mouse mode changed: %s"), 
		bEnabled ? TEXT("ENABLED") : TEXT("DISABLED"));
	
	// Update widget display
	UpdateCrosshairDisplay();
}

void UBPC_CrosshairManager::UpdateCrosshairDisplay()
{
	if (!CrosshairWidget)
		return;

	// Try to call UpdateCrosshairState function on widget
	CallWidgetFunction(FName("UpdateCrosshairState"), bHasInteractable, bIsMouseMode);
}

void UBPC_CrosshairManager::CallWidgetFunction(FName FunctionName, bool bHasInteract, bool bMouseMode)
{
	if (!CrosshairWidget)
		return;

	// Find the function on the widget
	UFunction* Function = CrosshairWidget->FindFunction(FunctionName);
	
	if (!Function)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CrosshairManager] Function '%s' not found on widget"), *FunctionName.ToString());
		return;
	}

	// Prepare parameters
	struct FWidgetParams
	{
		bool bHasInteractable;
		bool bIsMouseMode;
	};
	
	FWidgetParams Params;
	Params.bHasInteractable = bHasInteract;
	Params.bIsMouseMode = bMouseMode;

	// Call the function
	CrosshairWidget->ProcessEvent(Function, &Params);
	
	UE_LOG(LogTemp, Verbose, TEXT("[CrosshairManager] Called %s(bHasInteractable=%s, bIsMouseMode=%s)"), 
		*FunctionName.ToString(),
		bHasInteract ? TEXT("true") : TEXT("false"),
		bMouseMode ? TEXT("true") : TEXT("false"));
}

void UBPC_CrosshairManager::CheckAndUpdateMode()
{
	// Get owner PlayerController
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CrosshairManager] Owner is not a PlayerController"));
		return;
	}

	// Get currently possessed pawn
	APawn* CurrentPawn = PC->GetPawn();
	if (!CurrentPawn)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CrosshairManager] No pawn possessed"));
		return;
	}

	// Cast to Character - if nullptr, it's not a character
	ACharacter* AsCharacter = Cast<ACharacter>(CurrentPawn);
	bool bIsCharacter = (AsCharacter != nullptr);
	
	// FPS mode for Character, Mouse mode for others
	bool bMouseMode = !bIsCharacter;

	UE_LOG(LogTemp, Log, TEXT("[CrosshairManager] Auto-detected mode: %s (Pawn: %s, IsCharacter: %s)"),
		bMouseMode ? TEXT("Mouse") : TEXT("FPS"),
		*CurrentPawn->GetName(),
		bIsCharacter ? TEXT("Yes") : TEXT("No"));

	// Update mode
	SetMouseMode(bMouseMode);

	// Also update DetectInteractable component
	if (UBPC_DetectInteractable* DetectComponent = PC->FindComponentByClass<UBPC_DetectInteractable>())
	{
		DetectComponent->DetectByMouse = bMouseMode;
		UE_LOG(LogTemp, Log, TEXT("[CrosshairManager] Updated DetectInteractable.DetectByMouse to %s"), 
			bMouseMode ? TEXT("true") : TEXT("false"));
	}
}
