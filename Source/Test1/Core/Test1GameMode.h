// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Test1GameMode.generated.h"

class AArcherCharacter;

USTRUCT(BlueprintType)
struct FSectorStats
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 TotalArchers = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 RemainingArchers = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 ShotsFired = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 ShotsHit = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	int32 StealthTakedowns = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	float ElapsedTimeSec = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	bool bSectorCleared = false;

	UPROPERTY(BlueprintReadOnly, Category = "Stats")
	bool bPlayerDead = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSectorStateChanged, const FSectorStats&, Stats);

UCLASS()
class TEST1_API ATest1GameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATest1GameMode();
	FSimpleMulticastDelegate OnObjectiveChanged;

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "Sector")
	void RegisterArcher(AArcherCharacter* Archer);

	UFUNCTION(BlueprintCallable, Category = "Sector")
	void NotifyArcherDied(AArcherCharacter* Archer);

	UFUNCTION(BlueprintCallable, Category = "Sector")
	void NotifyPlayerDied();

	UFUNCTION(BlueprintCallable, Category = "Sector")
	void RecordShotFired();

	UFUNCTION(BlueprintCallable, Category = "Sector")
	void RecordShotHit();

	UFUNCTION(BlueprintCallable, Category = "Sector")
	void RecordStealthTakedown();

	UFUNCTION(BlueprintCallable, Category = "Sector")
	void RestartSector();

	UFUNCTION(BlueprintPure, Category = "Sector")
	const FSectorStats& GetSectorStats() const { return SectorStats; }

	UPROPERTY(BlueprintAssignable, Category = "Sector")
	FOnSectorStateChanged OnSectorCleared;

	UPROPERTY(BlueprintAssignable, Category = "Sector")
	FOnSectorStateChanged OnPlayerFailed;

private:
	void PublishCleared();
	UPROPERTY()
	TArray<TWeakObjectPtr<AArcherCharacter>> RegisteredArchers;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sector", meta = (AllowPrivateAccess = "true"))
	FSectorStats SectorStats;
};
