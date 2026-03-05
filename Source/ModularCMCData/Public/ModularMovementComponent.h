// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MovementComponentData.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ModularMovementComponent.generated.h"


class FNetworkPredictionData_Client_Modular: public FNetworkPredictionData_Client_Character
{
	using Super = FNetworkPredictionData_Client_Character;

public:
	FNetworkPredictionData_Client_Modular(const UCharacterMovementComponent& ClientMovement)
		: Super(ClientMovement) {}

protected:
	/// Start - FNetworkPredictionData_Client_Character
	virtual FSavedMovePtr AllocateNewMove() override;
	/// End - FNetworkPredictionData_Client_Character
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class MODULARCMCDATA_API UModularMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()
	
	FCharacterMoveResponseDataContainer_Modular ModularMoveResponseContainer;
	FCharacterNetworkMoveDataContainer_Modular ModularMoveDataContainer;

public:
	// Sets default values for this component's properties
	UModularMovementComponent();
	
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
	
	virtual void ClientHandleMoveResponse(const FCharacterMoveResponseDataContainer& MoveResponse) override;
	virtual void MoveAutonomous(float ClientTimeStamp, float DeltaTime, uint8 CompressedFlags, const FVector& NewAccel) override;
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;
	
	virtual bool ClientUpdatePositionAfterServerUpdate() override;

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;
	
	
	
	virtual void OnSimProxyUpdateStates(const FReplicatedStateCollection& PreviousStates, const FReplicatedStateCollection& NewStates) {}
	
	virtual void GatherInputs();
	
	
	//Saved and sent & Client driven
	//	--	Server receives and respects these values from the Controlling Client; This is also replicated to the SimProxies through the server
	UPROPERTY()
	FReplicatedStateCollection ReplicatedInputs; 

	//Saved only
	//	-- This is restored on rollback but not replicated
	UPROPERTY()
	FReplicatedStateCollection SavedStatesList; 

	//Saved AND replicated
	//	--	This is replicated from the server to anyone. It is of course, also restored/combined on rollback (@TODO - Check if it is ever restored )
	UPROPERTY()
	FReplicatedStateCollection ReplicatedStateList; 
};
