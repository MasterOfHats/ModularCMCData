// Fill out your copyright notice in the Description page of Project Settings.


#include "MovementComponentData.h"

#include "ModularMovementComponent.h"
#include "GameFramework/Character.h"

DEFINE_LOG_CATEGORY_STATIC(ModularCMCData, Log, All);

FReplicatedStateCollection::FReplicatedStateCollection()
{
}

bool FReplicatedStateCollection::IsImportant(const FReplicatedStateCollection& OtherCollection) const
{
	for(const TInstancedStruct<FReplicatedStateBase>& Data : ReplicatedStates)
	{
		const FReplicatedStateBase* Other = OtherCollection.FindDataByStruct(Data.GetScriptStruct());

		if(!Other) return true;
		
		//@TODO - Do away with this copy
		TInstancedStruct<FReplicatedStateBase> Copy;
		Copy.InitializeAsScriptStruct(Data.GetScriptStruct(), (uint8*)Other);
		if(Data.Get<FReplicatedStateBase>().IsImportant(Copy))
		{
			return true;
		}
	}

	return false;
}

void FReplicatedStateCollection::Empty()
{
	for(auto State : ReplicatedStates)
	{
		State.Reset();
	}

	ReplicatedStates.Empty();
}

FReplicatedStateCollection& FReplicatedStateCollection::operator=(const FReplicatedStateCollection& Other)
{
	if(this != &Other)
	{
		ReplicatedStates.Empty(Other.ReplicatedStates.Num());
		for (int i = 0; i < Other.ReplicatedStates.Num(); ++i)
		{
			if (Other.ReplicatedStates[i].IsValid())
			{
				TInstancedStruct<FReplicatedStateBase> CopyOfSource;
				CopyOfSource.InitializeAsScriptStruct(Other.ReplicatedStates[i].GetScriptStruct(), Other.ReplicatedStates[i].GetMemory());
				ReplicatedStates.Add(CopyOfSource);
			}
			else
			{
				UE_LOG(ModularCMCData, Warning, TEXT("FReplicatedStateCollection::operator= trying to copy invalid Other DataArray element"));
			}
		}
	}

	return *this;
}

bool FReplicatedStateCollection::IsEqual(const FReplicatedStateCollection& Other) const
{
	for(const TInstancedStruct<FReplicatedStateBase>& Data : ReplicatedStates)
	{

		const FReplicatedStateBase* OtherStruct = Other.FindDataByStruct(Data.GetScriptStruct());

		if(!OtherStruct) return false;

		//@TODO - Do away with this copy
		TInstancedStruct<FReplicatedStateBase> Copy;
		Copy.InitializeAsScriptStruct(Data.GetScriptStruct(), (uint8*)OtherStruct);
		if(!Data.Get<FReplicatedStateBase>().IsEqual(Copy))
		{
			return false;
		}
	}

	return true;
}

bool FReplicatedStateCollection::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	NetSerializeDataArray(Ar);
	return true;
}

void FReplicatedStateCollection::NetSerializeDataArray(FArchive& Ar)
{
	uint8 NumDataStructsToSerialize;
	if (Ar.IsSaving())
	{
		NumDataStructsToSerialize = ReplicatedStates.Num();
	}

	Ar << NumDataStructsToSerialize;
	if (Ar.IsLoading())
	{
		ReplicatedStates.SetNumZeroed(NumDataStructsToSerialize);
	}
	
	for (int32 i = 0; i < NumDataStructsToSerialize && !Ar.IsError(); ++i)
	{
		TCheckedObjPtr<UScriptStruct> ScriptStruct = const_cast<UScriptStruct*>(ReplicatedStates[i].IsValid() ? ReplicatedStates[i].GetScriptStruct() : nullptr); //Can't serialise a non const ptr wtf
		const UScriptStruct* ScriptStructLocal = ScriptStruct.Get();

		Ar << ScriptStruct;

		if(ScriptStruct.IsValid())
		{
			bool bIsDerivedFromBase = false;
			UStruct* CurrentSuperStruct = ScriptStruct->GetSuperStruct();
			while (CurrentSuperStruct)
			{
				if (CurrentSuperStruct == FReplicatedStateBase::StaticStruct())
				{
					bIsDerivedFromBase = true;
					break;
				}
				CurrentSuperStruct = CurrentSuperStruct->GetSuperStruct();
			}


			if(bIsDerivedFromBase)
			{
				if (Ar.IsLoading())
				{
					if (ReplicatedStates[i].IsValid() && ScriptStructLocal == ScriptStruct.Get())
					{
						// What we have locally is the same type as we're being serialized into, so we don't need to
						// reallocate - just use existing structure
					}
					else
					{
						// For now, just reset/reallocate the data when loading.
						// Longer term if we want to generalize this and use it for property replication, we should support
						// only reallocating when necessary
						//FMoverDataStructBase* NewDataBlock = (FMoverDataStructBase*)FMemory::Malloc(ScriptStruct->GetCppStructOps()->GetSize());
						//ScriptStruct->InitializeStruct(NewDataBlock);

						TInstancedStruct<FReplicatedStateBase> Base;
						Base.InitializeAsScriptStruct(ScriptStruct.Get());

						ReplicatedStates[i] = Base;
					}
				}

				bool bIgnoredSuccess = false;
				ReplicatedStates[i].GetMutablePtr<FReplicatedStateBase>()->NetSerialize(Ar, nullptr, bIgnoredSuccess);
			}
		}
	}
}


void FCharacterNetworkMoveData_Modular::ClientFillNetworkMoveData(const FSavedMove_Character& ClientMove, ENetworkMoveType MoveType)
{
	FCharacterNetworkMoveData::ClientFillNetworkMoveData(ClientMove, MoveType);

	const FSavedMove_Modular* ArchitectMove = static_cast<const FSavedMove_Modular*>(&ClientMove);
	ReplicatedInputs = ArchitectMove->ReplicatedInputs;
}


bool FCharacterNetworkMoveData_Modular::Serialize(UCharacterMovementComponent& CharacterMovement, FArchive& Ar, UPackageMap* PackageMap,
	ENetworkMoveType MoveType)
{
	bool bSuccess = FCharacterNetworkMoveData::Serialize(CharacterMovement, Ar, PackageMap, MoveType);

	ReplicatedInputs.NetSerializeDataArray(Ar);
	
	return bSuccess;
}

void FCharacterMoveResponseDataContainer_Modular::ServerFillResponseData(const UCharacterMovementComponent& CharacterMovement,
	const FClientAdjustment& PendingAdjustment)
{
	FCharacterMoveResponseDataContainer::ServerFillResponseData(CharacterMovement, PendingAdjustment);
	
	const UModularMovementComponent* ModularMovementComponent = static_cast<const UModularMovementComponent*>(&CharacterMovement);
	
	ReplicatedStates = ModularMovementComponent->ReplicatedStateList;
}

bool FCharacterMoveResponseDataContainer_Modular::Serialize(UCharacterMovementComponent& CharacterMovement, FArchive& Ar, UPackageMap* PackageMap)
{
	bool bSuccess = FCharacterMoveResponseDataContainer::Serialize(CharacterMovement, Ar, PackageMap);
	
	if(IsCorrection())
	{
		ReplicatedStates.NetSerialize(Ar, PackageMap, bSuccess);
	}

	return bSuccess;
}


void FSavedMove_Modular::SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData)
{
	FSavedMove_Character::SetMoveFor(C, InDeltaTime, NewAccel, ClientData);
	
	UModularMovementComponent* ModularMovementComponent = static_cast<UModularMovementComponent*>(C->GetCharacterMovement());
	ReplicatedInputs = ModularMovementComponent->ReplicatedInputs;
	InitialState = ModularMovementComponent->SavedStatesList;

	//AOGMovementComponent->ReplicatedInputs.Empty();
}

void FSavedMove_Modular::PostUpdate(ACharacter* C, EPostUpdateMode PostUpdateMode)
{
	FSavedMove_Character::PostUpdate(C, PostUpdateMode);
}

bool FSavedMove_Modular::IsImportantMove(const FSavedMovePtr& LastAckedMove) const
{
	const FSavedMove_Modular* LastMove = static_cast<FSavedMove_Modular*>(LastAckedMove.Get());

	if(ReplicatedInputs.IsImportant(LastMove->ReplicatedInputs))
	{
		return true;
	}

	return FSavedMove_Character::IsImportantMove(LastAckedMove);
}

void FSavedMove_Modular::PrepMoveFor(ACharacter* C)
{
	FSavedMove_Character::PrepMoveFor(C);

	UModularMovementComponent* const ModularMovementComponent = Cast<UModularMovementComponent>(C->GetMovementComponent());

	ModularMovementComponent->SavedStatesList = InitialState;
	ModularMovementComponent->ReplicatedInputs = ReplicatedInputs;



}

bool FSavedMove_Modular::CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const
{
	const FSavedMove_Modular* NewMove_Aog = static_cast<const FSavedMove_Modular*>(NewMove.Get());
	
	//@TODO - Create different rules for combination based on the current states instead of just blanket yes;
	//for some reason the input doesn't actually prevent the combination
	return false; //FSavedMove_Character::CanCombineWith(NewMove, InCharacter, MaxDelta) && ReplicatedInputs.IsEqual(NewMove_Aog->ReplicatedInputs);
}

void FSavedMove_Modular::CombineWith(const FSavedMove_Character* OldMove, ACharacter* InCharacter, APlayerController* PC, const FVector& OldStartLocation)
{
	FSavedMove_Character::CombineWith(OldMove, InCharacter, PC, OldStartLocation);

	const FSavedMove_Modular* OldMove_Modular = static_cast<const FSavedMove_Modular*>(OldMove);
	UModularMovementComponent* const AogMovementComponent = Cast<UModularMovementComponent>(InCharacter->GetMovementComponent());

	
//	AogMovementComponent->ReplicatedStateList = OldMove_Modular->ReplicatedStates;
}