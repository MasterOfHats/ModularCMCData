// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MovementComponentData.h"
#include "GameFramework/Character.h"
#include "ModularDataCharacter.generated.h"

UCLASS()
class MODULARCMCDATA_API AModularDataCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AModularDataCharacter(const FObjectInitializer& Init);

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	
	
	
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	//------------------------------
	// Replication for Sim Proxies
	//------------------------------
	UPROPERTY(ReplicatedUsing = OnRep_SimProxyStates)
	FReplicatedStateCollection SimProxyStates;

	/** Inputs that are replicated to the simulated proxy because they impact the movement of the character directly */
	UPROPERTY(ReplicatedUsing = OnRep_SimProxyInputs)
	FReplicatedStateCollection SimProxyInputs;

	UFUNCTION()
	virtual void OnRep_SimProxyStates();

	UFUNCTION()
	virtual void OnRep_SimProxyInputs();

};
