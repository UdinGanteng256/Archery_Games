// Copyright Epic Games, Inc. All Rights Reserved.

#include "BowComponent.h"
#include "ArrowProjectile.h"
#include "ArcheryDataAssets.h"
#include "Test1GameMode.h"
#include "Engine/World.h"
#include "Perception/AISense_Hearing.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

UBowComponent::UBowComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UBowComponent::BeginPlay()
{
	Super::BeginPlay();
	if (BowConfig)
	{
		ArrowCount = BowConfig->StartingArrowCount;
	}
	OnArrowCountChanged.Broadcast(ArrowCount);
}

float UBowComponent::GetFullDrawTime() const { return BowConfig ? BowConfig->FullDrawTimeSec : 0.85f; }
float UBowComponent::GetMinDrawToFire() const { return BowConfig ? BowConfig->MinDrawToFire : 0.25f; }
float UBowComponent::GetComfortWindow() const { return BowConfig ? BowConfig->ComfortHoldWindowSec : 2.0f; }
float UBowComponent::GetStaminaDrain() const { return BowConfig ? BowConfig->OverholdStaminaDrainPerSec : 0.28f; }
float UBowComponent::GetStaminaRegen() const { return BowConfig ? BowConfig->StaminaRegenPerSec : 0.24f; }
float UBowComponent::GetMaxBreathHold() const { return BowConfig ? BowConfig->MaxBreathHoldSec : 2.5f; }
float UBowComponent::GetTremorMaxDeg() const { return BowConfig ? BowConfig->TremorMaxDegrees : 2.6f; }

void UBowComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const float OldDraw = DrawAlpha, OldArm = ArmStamina, OldBreath = BreathHoldSec;
	const bool bOldHold = bBreathHoldActive, bOldFatigue = IsOverheld();
	NoiseClock += DeltaTime;
	ReleaseRecoilImpulse = FMath::FInterpTo(ReleaseRecoilImpulse, 0.f, DeltaTime, 12.f);
	BreathGaspCooldown = FMath::Max(0.f, BreathGaspCooldown - DeltaTime);

	if (bIsDrawing)
	{
		const float DrawRate = DrawSpeedMultiplier / FMath::Max(0.1f, GetFullDrawTime());
		DrawAlpha = FMath::Clamp(DrawAlpha + DrawRate * DeltaTime, 0.f, 1.f);

		if (DrawAlpha >= 0.96f)
		{
			FullDrawHoldSec += DeltaTime;
			if (FullDrawHoldSec > GetComfortWindow())
			{
				ArmStamina = FMath::Clamp(ArmStamina - GetStaminaDrain() * DeltaTime, 0.f, 1.f);
			}
		}

		// Breath hold stabilizes tremor for ~2.5s before rebound gasp
		bBreathHoldActive = bBreathHoldRequested && (BreathGaspCooldown <= 0.f) && (BreathHoldSec < GetMaxBreathHold());
		if (bBreathHoldActive)
		{
			BreathHoldSec += DeltaTime;
			BreathHoldAlpha = FMath::FInterpTo(BreathHoldAlpha, 1.f, DeltaTime, 10.f);
		}
		else
		{
			if (bOldHold && BreathHoldSec >= GetMaxBreathHold())
			{
				BreathGaspCooldown = 1.6f;
				ReleaseRecoilImpulse = FMath::Max(ReleaseRecoilImpulse, 0.45f); // gasp jolt
			}
			BreathHoldAlpha = FMath::FInterpTo(BreathHoldAlpha, 0.f, DeltaTime, 8.f);
		}

		// Tremor ramps past comfort window or low stamina
		const float FatigueFactor = 1.f - ArmStamina;
		const float OverholdFactor = FMath::Clamp((FullDrawHoldSec - GetComfortWindow()) / 2.2f, 0.f, 1.f);
		const float BaseTremor = FMath::Clamp(FMath::Max(FatigueFactor * 0.9f, OverholdFactor), 0.f, 1.f);
		const float StabilizedTremor = BaseTremor * FMath::Lerp(1.f, 0.18f, BreathHoldAlpha);
		TremorAmount = FMath::FInterpTo(TremorAmount, StabilizedTremor, DeltaTime, 6.f);

		// Multi-frequency organic tremor curve
		const float MaxDeg = GetTremorMaxDeg();
		const float TX = (0.6f * FMath::Sin(NoiseClock * 7.3f) + 0.4f * FMath::Sin(NoiseClock * 13.9f + 1.1f)) * TremorAmount * MaxDeg;
		const float TY = (0.55f * FMath::Cos(NoiseClock * 6.1f + 0.7f) + 0.45f * FMath::Sin(NoiseClock * 11.4f)) * TremorAmount * MaxDeg;
		CurrentTremorDeg = FVector2D(TX, TY);

		TensionSoundParam = FMath::Clamp(DrawAlpha * 0.75f + OverholdFactor * 0.25f, 0.f, 1.f);
	}
	else
	{
		DrawAlpha = FMath::FInterpTo(DrawAlpha, 0.f, DeltaTime, 14.f);
		FullDrawHoldSec = 0.f;
		ArmStamina = FMath::Clamp(ArmStamina + GetStaminaRegen() * DeltaTime, 0.f, 1.f);
		BreathHoldSec = FMath::Max(0.f, BreathHoldSec - DeltaTime * 1.1f);
		BreathHoldAlpha = FMath::FInterpTo(BreathHoldAlpha, 0.f, DeltaTime, 8.f);
		bBreathHoldActive = false;
		TremorAmount = FMath::FInterpTo(TremorAmount, 0.f, DeltaTime, 10.f);
		CurrentTremorDeg = FVector2D::ZeroVector;
		TensionSoundParam = 0.f;
	}
	if (OldDraw != DrawAlpha || OldArm != ArmStamina || OldBreath != BreathHoldSec ||
		bOldHold != bBreathHoldActive || bOldFatigue != IsOverheld())
		OnTensionChanged.Broadcast();
}

void UBowComponent::BeginDraw()
{
	if (bIsDrawing || ArrowCount <= 0)
	{
		return;
	}

	bIsDrawing = true;
	FullDrawHoldSec = 0.f;

	// Subtle wood creak AI noise close by + audible bow draw foley
	if (AActor* Owner = GetOwner())
	{
		if (USoundBase* DrawSfx = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX_BowDraw.SFX_BowDraw")))
		{
			if (Owner->ActorHasTag(TEXT("Player")))
				UGameplayStatics::PlaySound2D(this, DrawSfx, 0.55f, FMath::FRandRange(0.95f, 1.05f));
			else
				UGameplayStatics::PlaySoundAtLocation(this, DrawSfx, Owner->GetActorLocation(), 0.72f, FMath::FRandRange(0.92f, 1.08f));
		}
		UAISense_Hearing::ReportNoiseEvent(
			this,
			Owner->GetActorLocation(),
			0.35f,
			Owner,
			320.f,
			TEXT("BowCreak"));
	}
}

void UBowComponent::ReleaseDraw(const FVector& MuzzleLocation, const FVector& AimDirection)
{
	// Apply tremor perturbation to release direction
	FRotator LaunchRot = AimDirection.GetSafeNormal().Rotation();
	LaunchRot.Yaw += CurrentTremorDeg.X;
	LaunchRot.Pitch += CurrentTremorDeg.Y;

	ReleaseAimed(MuzzleLocation, LaunchRot.Vector());
}

// The player's AimPivot already includes tremor. AI uses ReleaseDraw above.
void UBowComponent::ReleaseAimed(const FVector& MuzzleLocation, const FVector& AimDirection)
{
	if (!bIsDrawing)
	{
		return;
	}

	const float ReleaseAlpha = DrawAlpha;
	bIsDrawing = false;
	DrawAlpha = 0.f;
	FullDrawHoldSec = 0.f;
	bBreathHoldActive = false;
	OnTensionChanged.Broadcast();

	if (ArrowCount <= 0)
	{
		return;
	}

	// Weak dry-drop before minimum threshold
	if (ReleaseAlpha < GetMinDrawToFire())
	{
		OnDryDrop.Broadcast();
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TSubclassOf<AArrowProjectile> SpawnClass = DefaultArrowClass;
	if (!SpawnClass && ArrowConfig && ArrowConfig->ArrowClass)
	{
		SpawnClass = ArrowConfig->ArrowClass;
	}
	if (!SpawnClass)
	{
		SpawnClass = AArrowProjectile::StaticClass();
	}

	const FRotator LaunchRot = AimDirection.Rotation();

	const float MaxSpeed = ArrowConfig ? ArrowConfig->BallisticParams.MaxLaunchSpeedCmS : 6500.f;
	const float DrawEnergy = FMath::Pow(FMath::Clamp(ReleaseAlpha, 0.f, 1.f), 1.15f);
	const float LaunchSpeed = FMath::Lerp(MaxSpeed * 0.28f, MaxSpeed, DrawEnergy);
	const FVector LaunchVelocity = LaunchRot.Vector() * LaunchSpeed;

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = GetOwner();
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AArrowProjectile* Arrow = World->SpawnActor<AArrowProjectile>(
		SpawnClass,
		MuzzleLocation,
		LaunchRot,
		SpawnParams);

	if (Arrow)
	{
		Arrow->Launch(MuzzleLocation, LaunchVelocity, DrawEnergy, GetOwner(), ArrowConfig, SurfaceResponseConfig);
		ArrowCount = FMath::Max(0, ArrowCount - 1);
		ReleaseRecoilImpulse = FMath::Lerp(0.35f, 1.0f, DrawEnergy);

		if (ATest1GameMode* GM = World->GetAuthGameMode<ATest1GameMode>())
		{
			if (GetOwner() && GetOwner()->ActorHasTag(TEXT("Player")))
			{
				GM->RecordShotFired();
			}
		}

		// Subtle bowstring twang noise + spatialized release foley for AI archers
		if (AActor* Owner = GetOwner())
		{
			if (!Owner->ActorHasTag(TEXT("Player")))
			{
				if (USoundBase* RelSfx = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX_BowRelease.SFX_BowRelease")))
					UGameplayStatics::PlaySoundAtLocation(this, RelSfx, Owner->GetActorLocation(), 0.85f, FMath::FRandRange(0.92f, 1.06f));
			}
			UAISense_Hearing::ReportNoiseEvent(
				this,
				Owner->GetActorLocation(),
				0.55f,
				Owner,
				650.f,
				TEXT("BowTwang"));
		}

		OnArrowCountChanged.Broadcast(ArrowCount);
		OnArrowFired.Broadcast(Arrow, DrawEnergy);
	}
}

void UBowComponent::CancelDraw()
{
	if (!bIsDrawing)
	{
		return;
	}
	bIsDrawing = false;
	FullDrawHoldSec = 0.f;
	OnDrawCancelled.Broadcast();
}

void UBowComponent::SetBreathHold(bool bActive)
{
	bBreathHoldRequested = bActive;
}

void UBowComponent::AddArrows(int32 Count)
{
	if (Count == 0)
	{
		return;
	}
	ArrowCount = FMath::Max(0, ArrowCount + Count);
	OnArrowCountChanged.Broadcast(ArrowCount);
}

int32 UBowComponent::DrainAllArrows()
{
	const int32 Taken = ArrowCount;
	ArrowCount = 0;
	OnArrowCountChanged.Broadcast(0);
	return Taken;
}
