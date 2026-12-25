// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "WindSubsystem.generated.h"

class UMaterialParameterCollection;

/**
 * Deterministic ravine wind field with smooth multi-frequency gusts.
 * Drives arrow ballistics and optionally syncs MPC_Environment parameters.
 */
UCLASS(BlueprintType)
class TEST1_API UWindSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

	UFUNCTION(BlueprintPure, Category = "Wind")
	FVector SampleWindAtLocation(const FVector& WorldLocation) const;

	UFUNCTION(BlueprintPure, Category = "Wind")
	FVector GetCurrentBaseWindVelocityCmS() const { return CurrentWindVelocityCmS; }

	UFUNCTION(BlueprintCallable, Category = "Wind")
	void SetBaseWind(const FVector& Direction, float StrengthCmS);

	UFUNCTION(BlueprintCallable, Category = "Wind")
	void SetEnvironmentMPC(UMaterialParameterCollection* InMPC);

	UFUNCTION(BlueprintCallable, Category = "Wind")
	void SetGlobalWetness(float InWetness);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wind")
	FVector BaseWindDirection = FVector(0.85f, 0.52f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wind", meta = (ClampMin = "0.0"))
	float BaseWindSpeedCmS = 320.f; // ~3.2 m/s light ravine crosswind

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wind", meta = (ClampMin = "0.0"))
	float GustAmplitudeCmS = 140.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wind", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GlobalWetness = 0.72f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wind")
	TObjectPtr<UMaterialParameterCollection> EnvironmentMPC;

private:
	float WindTimeSec = 0.f;
	FVector CurrentWindVelocityCmS = FVector::ZeroVector;
};
