// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Chaos/ChaosEngineInterface.h"
#include "ArcheryTypes.generated.h"

namespace NockSurfaceTypes
{
	inline constexpr EPhysicalSurface Wood = SurfaceType1;
	inline constexpr EPhysicalSurface Stone = SurfaceType2;
	inline constexpr EPhysicalSurface Mud = SurfaceType3;
	inline constexpr EPhysicalSurface Flesh = SurfaceType4;
	inline constexpr EPhysicalSurface ArmorLeather = SurfaceType5;
}

namespace NockCollisionChannels
{
	inline constexpr ECollisionChannel Concealment = ECC_GameTraceChannel1;
	inline constexpr ECollisionChannel ArrowTrace = ECC_GameTraceChannel2;
}

UENUM(BlueprintType)
enum class EArrowState : uint8
{
	Nocked,
	InFlight,
	Embedded,
	Broken
};

UENUM(BlueprintType)
enum class EHitZone : uint8
{
	HeadNeck,
	VitalTorso,
	LowerTorso,
	BowArm,
	Limb
};

UENUM(BlueprintType)
enum class EArcherAIState : uint8
{
	Patrol,
	Investigate,
	CoverEngage,
	Flank,
	Wounded,
	Dead
};

UENUM(BlueprintType)
enum class EWeaponMode : uint8
{
	Bow,
	Knife
};

USTRUCT(BlueprintType)
struct FArrowBallisticParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ballistics", meta = (ClampMin = "0.005"))
	float MassKg = 0.032f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ballistics", meta = (ClampMin = "0.0"))
	float DragCoefficient = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ballistics", meta = (ClampMin = "100.0"))
	float MaxLaunchSpeedCmS = 6500.f; // ~65 m/s traditional recurve/longbow

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ballistics", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MinDrawToFire = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ballistics", meta = (ClampMin = "0.1"))
	float OptimalDrawTimeSec = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ballistics", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StoneBreakProbability = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ballistics", meta = (ClampMin = "0.0"))
	float GravityCmS2 = 981.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ballistics", meta = (ClampMin = "0.0"))
	float WindInfluence = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ballistics", meta = (ClampMin = "0.001"))
	float CrossSectionAreaM2 = 0.00012f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ballistics", meta = (ClampMin = "0.1"))
	float AirDensityKgM3 = 1.225f;
};

USTRUCT(BlueprintType)
struct FArrowSimState
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arrow")
	FVector Position = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arrow")
	FVector Velocity = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arrow")
	float AgeSec = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arrow")
	float OscillationPhase = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arrow")
	float LaunchDrawEnergy = 1.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arrow")
	EArrowState State = EArrowState::Nocked;
};

USTRUCT(BlueprintType)
struct FSurfaceImpactResponse
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	float PenetrationDepthCm = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact", meta = (ClampMin = "0.0", ClampMax = "90.0"))
	float RicochetAngleThresholdDeg = 22.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BreakChance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact", meta = (ClampMin = "0.0"))
	float NoiseRadiusCm = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	bool bRetrievable = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact")
	bool bCanEmbed = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Impact", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RicochetSpeedRetention = 0.45f;
};

USTRUCT(BlueprintType)
struct FKnifeAttackParams
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knife", meta = (ClampMin = "50.0"))
	float ReachCm = 160.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knife", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float StealthBackDotThreshold = 0.55f; // ~56 deg rear cone

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knife", meta = (ClampMin = "0.1"))
	float AttackCooldownSec = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knife", meta = (ClampMin = "0.0"))
	float NoiseRadiusCm = 450.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knife", meta = (ClampMin = "0.0"))
	float StealthNoiseRadiusCm = 160.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knife", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StaminaCost = 0.22f;
};

USTRUCT(BlueprintType)
struct FArrowHitResultData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Hit")
	EHitZone HitZone = EHitZone::LowerTorso;

	UPROPERTY(BlueprintReadOnly, Category = "Hit")
	bool bArmorAttenuated = false;

	UPROPERTY(BlueprintReadOnly, Category = "Hit")
	bool bCausedKill = false;

	UPROPERTY(BlueprintReadOnly, Category = "Hit")
	bool bCausedWound = false;

	UPROPERTY(BlueprintReadOnly, Category = "Hit")
	bool bInterruptedDraw = false;

	UPROPERTY(BlueprintReadOnly, Category = "Hit")
	float DrawEnergy = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Hit")
	FVector HitLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "Hit")
	FVector ShotDirection = FVector::ForwardVector;

	UPROPERTY(BlueprintReadOnly, Category = "Hit")
	FName BoneName = NAME_None;
};
