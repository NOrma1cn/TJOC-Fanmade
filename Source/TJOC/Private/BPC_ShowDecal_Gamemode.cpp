// Fill out your copyright notice in the Description page of Project Settings.


#include "BPC_ShowDecal_Gamemode.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "EngineUtils.h"
#include "BP_Decal.h"


// Sets default values for this component's properties
UBPC_ShowDecal_Gamemode::UBPC_ShowDecal_Gamemode()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.2f;
}


// Called when the game starts
void UBPC_ShowDecal_Gamemode::BeginPlay()
{
	Super::BeginPlay();
	PC = GetWorld()->GetFirstPlayerController();
	FindAllDecals();
}


// Called every frame
void UBPC_ShowDecal_Gamemode::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (enable) {
		bool bResult = GetFirstBlockedDecal();
		if (bResult) {
			OnDecalBlocked.Broadcast(bResult);
			enable = false;
		}
		
	}
}

void UBPC_ShowDecal_Gamemode::FindAllDecals() {
	AllDecals.Empty();

	UWorld* World = GetWorld();
	if (!World) return;

	//±éÀú
	for (TActorIterator <ABP_Decal> It(World); It; ++It){
		AllDecals.Add(*It);
	}
	//GEngine->AddOnScreenDebugMessage(-1, 3, FColor::Red, FString::Printf(TEXT("Suceess!,NUM: %d"), AllDecals.Num()));
}

bool UBPC_ShowDecal_Gamemode::GetFirstBlockedDecal() {
	APlayerCameraManager* CAM = PC->PlayerCameraManager;
	if (CAM == nullptr) return false;

	for (int32 i = 0; i < AllDecals.Num(); i++) {
		ABP_Decal* Decal = AllDecals[i]; 
		FVector ToTarget = (Decal->GetActorLocation() - CAM->GetCameraLocation()).GetSafeNormal();
		FVector Forward = CAM->GetActorForwardVector();

		float Dot = FVector::DotProduct(Forward, ToTarget);
		bool isBack = Dot < -0.5f;
		if (isBack) {
			//GEngine->AddOnScreenDebugMessage(-1, 3, FColor::Red, FString::Printf(TEXT("Show: %s"), *Decal -> GetName()));
			Decal->Show();
			AllDecals.RemoveAt(i);

			return true;
		}
		else; //GEngine->AddOnScreenDebugMessage(-1, 3, FColor::Red, TEXT("Failed."));
	}
	return false;
}

void UBPC_ShowDecal_Gamemode::EnableFunc() {
	enable = true;
}



