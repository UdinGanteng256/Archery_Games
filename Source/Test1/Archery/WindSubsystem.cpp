// Copyright Epic Games, Inc. All Rights Reserved.

#include "WindSubsystem.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Engine/World.h"

void UWindSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	BaseWindDirection = BaseWindDirection.GetSafeNormal();
	if (BaseWindDirection.IsNearlyZero())
	{
		BaseWindDirection = FVector::ForwardVector;
	}
	CurrentWindVelocityCmS = BaseWindDirection * BaseWindSpeedCmS;
}

void UWindSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	WindTimeSec += DeltaTime;

	const float GustWave =
		0.55f * FMath::Sin(WindTimeSec * 0.43f) +
		0.30f * FMath::Sin(WindTimeSec * 1.17f + 1.3f) +
		0.15f * FMath::Sin(WindTimeSec * 2.31f + 0.4f);

	const float Speed = FMath::Max(0.f, BaseWindSpeedCmS + GustWave * GustAmplitudeCmS);
	CurrentWindVelocityCmS = BaseWindDirection * Speed;

	if (EnvironmentMPC && GetWorld())
	{
		if (UMaterialParameterCollectionInstance* MPCInst = GetWorld()->GetParameterCollectionInstance(EnvironmentMPC))
		{
			const float NormalizedStrength = FMath::Clamp(Speed / 1000.f, 0.f, 2.f);
			MPCInst->SetVectorParameterValue(
				TEXT("WindDirectionAndStrength"),
				FLinearColor(BaseWindDirection.X, BaseWindDirection.Y, BaseWindDirection.Z, NormalizedStrength));
			MPCInst->SetScalarParameterValue(TEXT("GlobalWetness"), GlobalWetness);
		}
	}
}

TStatId UWindSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UWindSubsystem, STATGROUP_Tickables);
}

bool UWindSubsystem::DoesSupportWorldType(EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

FVector UWindSubsystem::SampleWindAtLocation(const FVector& WorldLocation) const
{
	// Subtle spatial variation across the ravine so gusts roll through pockets
	const float SpatialPhase = (WorldLocation.X * 0.00045f) + (WorldLocation.Y * 0.00031f);
	const float LocalGust = 1.0f + 0.22f * FMath::Sin(WindTimeSec * 0.65f + SpatialPhase);
	return CurrentWindVelocityCmS * LocalGust;
}

void UWindSubsystem::SetBaseWind(const FVector& Direction, float StrengthCmS)
{
	BaseWindDirection = Direction.GetSafeNormal();
	if (BaseWindDirection.IsNearlyZero())
	{
		BaseWindDirection = FVector::ForwardVector;
	}
	BaseWindSpeedCmS = FMath::Max(0.f, StrengthCmS);
}

void UWindSubsystem::SetEnvironmentMPC(UMaterialParameterCollection* InMPC)
{
	EnvironmentMPC = InMPC;
}

void UWindSubsystem::SetGlobalWetness(float InWetness)
{
	GlobalWetness = FMath::Clamp(InWetness, 0.f, 1.f);
}
