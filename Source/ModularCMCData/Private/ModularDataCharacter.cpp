// Fill out your copyright notice in the Description page of Project Settings.


#include "ModularDataCharacter.h"

#include "ModularMovementComponent.h"
#include "Net/UnrealNetwork.h"


// Sets default values
AModularDataCharacter::AModularDataCharacter()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
}

// Called when the game starts or when spawned
void AModularDataCharacter::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AModularDataCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

// Called to bind functionality to input
void AModularDataCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

void AModularDataCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	
	FDoRepLifetimeParams Params;
	Params.Condition = COND_SimulatedOnly;
	
	DOREPLIFETIME_WITH_PARAMS_FAST(AModularDataCharacter, SimProxyStates, Params); //Only for sim proxies
	DOREPLIFETIME_WITH_PARAMS_FAST(AModularDataCharacter, SimProxyInputs, Params); //Only for sim proxies
}

void AModularDataCharacter::OnRep_SimProxyStates()
{
	UModularMovementComponent* AOGMovementComponent = Cast<UModularMovementComponent>(GetCharacterMovement());

	if(AOGMovementComponent)
	{
		AOGMovementComponent->OnSimProxyUpdateStates(AOGMovementComponent->ReplicatedStateList, SimProxyStates);
	
		AOGMovementComponent->ReplicatedStateList = SimProxyStates;
	}
}

void AModularDataCharacter::OnRep_SimProxyInputs()
{
	
}

