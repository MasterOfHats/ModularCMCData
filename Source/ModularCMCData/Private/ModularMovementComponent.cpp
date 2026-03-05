// Fill out your copyright notice in the Description page of Project Settings.


#include "ModularMovementComponent.h"

#include "GameFramework/Character.h"


FSavedMovePtr FNetworkPredictionData_Client_Modular::AllocateNewMove()
{
	return MakeShared<FSavedMove_Modular>();
}

// Sets default values for this component's properties
UModularMovementComponent::UModularMovementComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
	SetMoveResponseDataContainer(ModularMoveResponseContainer);
	SetNetworkMoveDataContainer(ModularMoveDataContainer);
}

FNetworkPredictionData_Client* UModularMovementComponent::GetPredictionData_Client() const
{
	if (ClientPredictionData == nullptr)
	{
		UModularMovementComponent* MutableThis = const_cast<UModularMovementComponent*>(this);
		MutableThis->ClientPredictionData = new FNetworkPredictionData_Client_Modular(*this);
	}

	return ClientPredictionData;
}

void UModularMovementComponent::ClientHandleMoveResponse(const FCharacterMoveResponseDataContainer& MoveResponse)
{
	Super::ClientHandleMoveResponse(MoveResponse);
	
	const FCharacterMoveResponseDataContainer_Modular* const MoveResponseAOG =
		static_cast<const FCharacterMoveResponseDataContainer_Modular*>(&MoveResponse);


	if(MoveResponse.IsCorrection())
	{
		ReplicatedStateList = MoveResponseAOG->ReplicatedStates;
	}
}

void UModularMovementComponent::MoveAutonomous(float ClientTimeStamp, float DeltaTime, uint8 CompressedFlags,
	const FVector& NewAccel)
{
	FCharacterNetworkMoveData_Modular const* MoveData_Modular = static_cast<FCharacterNetworkMoveData_Modular*>(GetCurrentNetworkMoveData());
	if(MoveData_Modular)
	{
		ReplicatedInputs = MoveData_Modular->ReplicatedInputs;
	}
	
	Super::MoveAutonomous(ClientTimeStamp, DeltaTime, CompressedFlags, NewAccel);
}

void UModularMovementComponent::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	if (CharacterOwner->IsLocallyControlled() && GetCharacterOwner()->bClientUpdating == false)
	{
		GatherInputs();
	}
	
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);
}

bool UModularMovementComponent::ClientUpdatePositionAfterServerUpdate()
{
	const auto RealInputs = ReplicatedInputs;
	
	const bool bSuperReturnValue = Super::ClientUpdatePositionAfterServerUpdate();
	
	ReplicatedInputs = RealInputs;
	
	return bSuperReturnValue;
}


// Called when the game starts
void UModularMovementComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}


// Called every frame
void UModularMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                              FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UModularMovementComponent::GatherInputs()
{
	
}

