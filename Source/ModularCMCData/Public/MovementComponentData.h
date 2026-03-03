// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/CharacterMovementReplication.h"
#include "StructUtils/InstancedStruct.h"
#include "UObject/Object.h"
#include "MovementComponentData.generated.h"

USTRUCT()
struct FReplicatedStateBase
{
	GENERATED_BODY()
	virtual ~FReplicatedStateBase() {}
	
	virtual bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
	{
		bOutSuccess = true;
		return true;
	}

	//By default no replicated state is important - Usually discrepancies will be found by a discrepancy of the movement so no need for another check
	virtual bool IsImportant(const TInstancedStruct<FReplicatedStateBase>& OtherState) const
	{
		return false;
	}

	virtual bool IsEqual(const TInstancedStruct<FReplicatedStateBase>& OtherState) const PURE_VIRTUAL(FReplicatedStateBase::IsEqual, return false; );

};

USTRUCT()
struct FReplicatedStateCollection
{
	GENERATED_BODY()
	FReplicatedStateCollection();
	virtual ~FReplicatedStateCollection() {}

	virtual bool IsImportant(const FReplicatedStateCollection& OtherCollection) const;

	void Empty();
	FReplicatedStateCollection& operator=(const FReplicatedStateCollection& Other);

	bool IsEqual(const FReplicatedStateCollection& Other) const;
	bool NetSerialize(FArchive& Ar, class UPackageMap* Map, bool& bOutSuccess);
	
	//----------------------------
	// Utility functions for generating data
	//----------------------------
	template<typename T>
	bool RemoveNetDataOfType()
	{
		for(int i = 0; i < ReplicatedStates.Num(); ++i)
		{
			TInstancedStruct<FReplicatedStateBase>& ReplicatedState = ReplicatedStates[i];
			if(ReplicatedState.GetScriptStruct() == T::StaticStruct())
			{
				ReplicatedStates.RemoveAt(i);
				return true;
			}
		}
		return false;
	}
	
	template<typename T>
	T* FindMutableNetData() const
	{
		for(const TInstancedStruct<FReplicatedStateBase>& ReplicatedState : ReplicatedStates)
		{
			if(ReplicatedState.GetScriptStruct() == T::StaticStruct())
			{
				return const_cast<TInstancedStruct<FReplicatedStateBase>*>(&ReplicatedState)->GetMutablePtr<T>();
			}
		}
		return nullptr;
	}

	
	template<typename T>
	T* FindOrAddMutableNetData()
	{
		if(auto ExistingData = FindMutableNetData<T>())
		{
			return ExistingData;
		}
		const int ID = ReplicatedStates.Add(TInstancedStruct<T>::Make());
		return ReplicatedStates[ID].GetMutablePtr<T>();;
	}

	template<typename T>
	const T* FindNetData() const
	{
		for(const TInstancedStruct<FReplicatedStateBase>& ReplicatedState : ReplicatedStates)
		{
			if(ReplicatedState.GetScriptStruct() == T::StaticStruct())
			{
				return ReplicatedState.GetPtr<T>();
			}
		}
		return nullptr;
	}

	const FReplicatedStateBase* FindDataByStruct(const UScriptStruct* Struct) const
	{
		for(const TInstancedStruct<FReplicatedStateBase>& ReplicatedState : ReplicatedStates)
		{
			if(ReplicatedState.GetScriptStruct() == Struct)
			{
				return ReplicatedState.GetPtr<FReplicatedStateBase>();
			}
		}
		
		return nullptr;
	}

	
	template<typename T>
	const T* FindOrAddNetData()
	{
		if(auto ExistingData = FindMutableNetData<T>())
		{
			return ExistingData;
		}
		const int ID = ReplicatedStates.Add(TInstancedStruct<T>::Make());
		return ReplicatedStates[ID].GetPtr<T>();;
	}

	void NetSerializeDataArray(FArchive& Ar);

private:
	UPROPERTY()
	TArray<TInstancedStruct<FReplicatedStateBase>> ReplicatedStates;
};

template<>
struct TStructOpsTypeTraits<FReplicatedStateCollection> : public TStructOpsTypeTraitsBase2<FReplicatedStateCollection>
{
	enum
	{
		WithNetSerializer = true,
		//WithNetSharedSerialization = true,
	};
};


//Client move that is sent to the server
struct FCharacterNetworkMoveData_Modular : public FCharacterNetworkMoveData
{
public:
	bool bBaseHasChanged = false;
	
	FReplicatedStateCollection ReplicatedInputs;

	virtual void ClientFillNetworkMoveData(const FSavedMove_Character& ClientMove, ENetworkMoveType MoveType) override;
	virtual bool Serialize(UCharacterMovementComponent& CharacterMovement, FArchive& Ar, UPackageMap* PackageMap, ENetworkMoveType MoveType) override;
};

// Network RPC between client/server
struct FCharacterNetworkMoveDataContainer_Modular : public FCharacterNetworkMoveDataContainer
{
	using Super = FCharacterNetworkMoveDataContainer;
	
	FCharacterNetworkMoveDataContainer_Modular()
	{
		NewMoveData		= &ArchitectMoveData[0];
		PendingMoveData	= &ArchitectMoveData[1];
		OldMoveData		= &ArchitectMoveData[2];
	}

	FCharacterNetworkMoveData_Modular ArchitectMoveData[3];
};

//Response from the server to the client
struct FCharacterMoveResponseDataContainer_Modular : public FCharacterMoveResponseDataContainer
{
	virtual void ServerFillResponseData(const UCharacterMovementComponent& CharacterMovement, const FClientAdjustment& PendingAdjustment) override;
	virtual bool Serialize(UCharacterMovementComponent& CharacterMovement, FArchive& Ar, UPackageMap* PackageMap) override;

	FReplicatedStateCollection ReplicatedStates;
};

//------------------------
// Generic data
//------------------------

class FSavedMove_Modular : public FSavedMove_Character
{
	using Super = FSavedMove_Character;

public:
	FReplicatedStateCollection ReplicatedInputs;

	FReplicatedStateCollection InitialState;

	/** States that can be corrected by the server */
	FReplicatedStateCollection ReplicatedStates;

	//FReplicatedStateCollection InputState; //Saved but not sent

	//For server @note THIS ISNT SENT - It's used to fill the ClientResponseData
	virtual void SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData) override;
	virtual void PostUpdate(ACharacter* C, EPostUpdateMode PostUpdateMode) override;
	virtual bool IsImportantMove(const FSavedMovePtr& LastAckedMove) const override;

	//For client (When reverting from a correction)
	virtual void PrepMoveFor(ACharacter* C) override;

	virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const override;
	
	virtual void CombineWith(const FSavedMove_Character* OldMove, ACharacter* InCharacter, APlayerController* PC, const FVector& OldStartLocation) override;

	//Misc
	
};