// Fill out your copyright notice in the Description page of Project Settings.


#include "BPC_DetectInteractable.h"
#include "BPI_Interactable.h"

// Sets default values for this component's properties
UBPC_DetectInteractable::UBPC_DetectInteractable()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f;
	// ...
}


// Called when the game starts
void UBPC_DetectInteractable::BeginPlay()
{
	Super::BeginPlay();
	PC = GetWorld()->GetFirstPlayerController();
	
}


// Called every frame
void UBPC_DetectInteractable::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	
	bool bResult = CheckInteractable(DetectActor());
	
	// Detect state change and broadcast event
	if (bResult != bLastInteractableState)
	{
		bLastInteractableState = bResult;
		OnInteractableStateChanged.Broadcast(bResult);
	}
}

bool UBPC_DetectInteractable::CheckInteractable(AActor* Actor)
{
	if (!Actor || !PC || !PC->GetPawn())
		return false;

	if (Actor->GetClass()->ImplementsInterface(UBPI_Interactable::StaticClass()))
	{
		// 安全地传入 Pawn 的类进行接口调用
		UClass* PawnClass = PC->GetPawn()->GetClass();
		bool bResult = IBPI_Interactable::Execute_GetInteractingPawn(Actor, PawnClass);

		return bResult;
	}

	return false;
}


AActor* UBPC_DetectInteractable::DetectActor() {
	UWorld* World = GetWorld();
	if (DetectByMouse) {
		FHitResult Hit;
		bool bHit = PC->GetHitResultUnderCursor(ECC_Visibility, true, Hit);
		
		if (bHit) {
			AActor* Actor = Hit.GetActor();
			return Actor;
		}
		else return nullptr;
	}

	else {
		APlayerCameraManager* Camera = PC -> PlayerCameraManager;
		FVector CameraPosition = Camera->GetCameraLocation();
		FVector End = Camera->GetActorForwardVector() * 100.f + CameraPosition;

		FHitResult Hit;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(PC -> GetPawn());
		Params.bTraceComplex = true;

		bool bHit = World->LineTraceSingleByChannel(
			Hit, 
			CameraPosition, 
			End, 
			ECC_Visibility, 
			Params
		);

		DrawDebugLine(World, CameraPosition, End, FColor::Green, false, 0.05f, 0, 1.f);
		
		if (bHit) {
			AActor* Actor = Hit.GetActor();
			return Actor;
		}
		else return nullptr;
	}
}

