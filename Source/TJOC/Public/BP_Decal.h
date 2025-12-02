// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/DecalActor.h"
#include "BP_Decal.generated.h"


UCLASS()
class TJOC_API ABP_Decal : public ADecalActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ABP_Decal();
	UFUNCTION(BlueprintCallable)
	void Show();

	UPROPERTY()
	UDecalComponent* DecalComp = GetDecal();

protected:
	// Called when the game starts or when spawnedUOI
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

};
