// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ArcheryTypes.h"
#include "ArcheryDataAssets.generated.h"

class AArrowProjectile;

UCLASS(BlueprintType)
class TEST1_API UBowConfigDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Draw", meta = (ClampMin = "0.1"))
	float FullDrawTimeSec = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Draw", meta = (ClampMin = "0.05", ClampMax = "0.9"))
	float MinDrawToFire = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Draw", meta = (ClampMin = "0.0"))
	float ComfortHoldWindowSec = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Draw", meta = (ClampMin = "0.0"))
	float OverholdStaminaDrainPerSec = 0.28f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Draw", meta = (ClampMin = "0.0"))
	float StaminaRegenPerSec = 0.24f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Draw", meta = (ClampMin = "0.2"))
	float MaxBreathHoldSec = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Draw", meta = (ClampMin = "0.0"))
	float TremorMaxDegrees = 2.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Quiver", meta = (ClampMin = "0"))
	int32 StartingArrowCount = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ChestCam")
	float FreeAimDeadzoneYawDeg = 18.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ChestCam")
	float FreeAimDeadzonePitchDeg = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ChestCam")
	float CantAngleDeg = 24.f;
};

UCLASS(BlueprintType)
class TEST1_API UArrowConfigDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistics")
	FArrowBallisticParams BallisticParams;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TSubclassOf<AArrowProjectile> ArrowClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual", meta = (ClampMin = "10.0"))
	float ShaftLengthCm = 78.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ballistics", meta = (ClampMin = "1.0"))
	float MaxLifetimeSec = 90.f;
};

UCLASS(BlueprintType)
class TEST1_API USurfaceResponseDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	USurfaceResponseDataAsset();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Surfaces")
	TMap<TEnumAsByte<EPhysicalSurface>, FSurfaceImpactResponse> SurfaceResponses;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Surfaces")
	FSurfaceImpactResponse DefaultResponse;

	UFUNCTION(BlueprintPure, Category = "Surfaces")
	FSurfaceImpactResponse GetResponseForSurface(EPhysicalSurface SurfaceType) const;

	static FSurfaceImpactResponse MakeDefaultResponse(EPhysicalSurface SurfaceType);
};
