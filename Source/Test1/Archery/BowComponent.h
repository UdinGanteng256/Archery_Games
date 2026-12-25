// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ArcheryTypes.h"
#include "BowComponent.generated.h"

class AArrowProjectile;
class UBowConfigDataAsset;
class UArrowConfigDataAsset;
class USurfaceResponseDataAsset;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnBowArrowFired, AArrowProjectile*, Arrow, float, DrawEnergy);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBowArrowCountChanged, int32, NewArrowCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBowEvent);

/**
 * Traditional bow state machine: draw curve, fatigue/comfort window, breath-hold,
 * procedural tremor, release recoil, and substepped ballistic arrow spawning.
 */
UCLASS(ClassGroup = (Archery), meta = (BlueprintSpawnableComponent))
class TEST1_API UBowComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBowComponent();

	FSimpleMulticastDelegate OnTensionChanged;
	bool IsOverheld() const { return FullDrawHoldSec > GetComfortWindow(); }
	bool IsHoldingBreath() const { return bBreathHoldActive; }
	float BreathRemaining() const { return 1.f - FMath::Clamp(BreathHoldSec / FMath::Max(.01f, GetMaxBreathHold()), 0.f, 1.f); }
	void ReleaseAimed(const FVector& MuzzleLocation, const FVector& FinalDirection);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Bow")
	void BeginDraw();

	UFUNCTION(BlueprintCallable, Category = "Bow")
	void ReleaseDraw(const FVector& MuzzleLocation, const FVector& AimDirection);

	UFUNCTION(BlueprintCallable, Category = "Bow")
	void CancelDraw();

	UFUNCTION(BlueprintCallable, Category = "Bow")
	void SetBreathHold(bool bActive);

	UFUNCTION(BlueprintCallable, Category = "Bow")
	void AddArrows(int32 Count);

	UFUNCTION(BlueprintCallable, Category = "Bow")
	int32 DrainAllArrows();

	UFUNCTION(BlueprintPure, Category = "Bow")
	bool IsDrawing() const { return bIsDrawing; }

	UFUNCTION(BlueprintPure, Category = "Bow")
	float GetDrawAlpha() const { return DrawAlpha; }

	UFUNCTION(BlueprintPure, Category = "Bow")
	float GetArmStamina() const { return ArmStamina; }

	UFUNCTION(BlueprintPure, Category = "Bow")
	float GetTremorAmount() const { return TremorAmount; }

	UFUNCTION(BlueprintPure, Category = "Bow")
	float GetBreathHoldAlpha() const { return BreathHoldAlpha; }

	UFUNCTION(BlueprintPure, Category = "Bow")
	float GetTensionSoundParam() const { return TensionSoundParam; }

	UFUNCTION(BlueprintPure, Category = "Bow")
	float GetReleaseRecoilImpulse() const { return ReleaseRecoilImpulse; }

	UFUNCTION(BlueprintPure, Category = "Bow")
	int32 GetArrowCount() const { return ArrowCount; }

	UFUNCTION(BlueprintPure, Category = "Bow")
	bool HasArrows() const { return ArrowCount > 0; }

	UFUNCTION(BlueprintPure, Category = "Bow")
	FVector2D GetTremorOffsetDeg() const { return CurrentTremorDeg; }

	UFUNCTION(BlueprintCallable, Category = "Bow")
	void SetDrawSpeedMultiplier(float Multiplier) { DrawSpeedMultiplier = FMath::Max(0.25f, Multiplier); }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	TObjectPtr<UBowConfigDataAsset> BowConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	TObjectPtr<UArrowConfigDataAsset> ArrowConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	TObjectPtr<USurfaceResponseDataAsset> SurfaceResponseConfig;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Config")
	TSubclassOf<AArrowProjectile> DefaultArrowClass;

	UPROPERTY(BlueprintAssignable, Category = "Bow")
	FOnBowArrowFired OnArrowFired;

	UPROPERTY(BlueprintAssignable, Category = "Bow")
	FOnBowArrowCountChanged OnArrowCountChanged;

	UPROPERTY(BlueprintAssignable, Category = "Bow")
	FOnBowEvent OnDrawCancelled;

	UPROPERTY(BlueprintAssignable, Category = "Bow")
	FOnBowEvent OnDryDrop;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quiver")
	int32 ArrowCount = 10;

private:
	float GetFullDrawTime() const;
	float GetMinDrawToFire() const;
	float GetComfortWindow() const;
	float GetStaminaDrain() const;
	float GetStaminaRegen() const;
	float GetMaxBreathHold() const;
	float GetTremorMaxDeg() const;

	bool bIsDrawing = false;
	bool bBreathHoldRequested = false;
	bool bBreathHoldActive = false;

	float DrawAlpha = 0.f;
	float FullDrawHoldSec = 0.f;
	float ArmStamina = 1.f;
	float BreathHoldSec = 0.f;
	float BreathHoldAlpha = 0.f;
	float BreathGaspCooldown = 0.f;
	float TremorAmount = 0.f;
	float TensionSoundParam = 0.f;
	float ReleaseRecoilImpulse = 0.f;
	float DrawSpeedMultiplier = 1.f;
	float NoiseClock = 0.f;

	FVector2D CurrentTremorDeg = FVector2D::ZeroVector;
};
