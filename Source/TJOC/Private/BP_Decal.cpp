// Fill out your copyright notice in the Description page of Project Settings.


#include "BP_Decal.h"
#include "Components/DecalComponent.h"


// Sets default values
ABP_Decal::ABP_Decal()
{
	PrimaryActorTick.bCanEverTick = false;
}

// Called when the game starts or when spawned
void ABP_Decal::BeginPlay()
{
	Super::BeginPlay();
	if (DecalComp)
	{
		// 游戏开始时隐藏，但编辑器里仍可见
		DecalComp->SetHiddenInGame(true);
	}
}

// Called every frame
void ABP_Decal::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void ABP_Decal::Show() {
	if (DecalComp)
	{
		// 游戏开始时隐藏，但编辑器里仍可见
		DecalComp->SetHiddenInGame(false);
	}
}

