// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ArcheryTypes.h"
#include "ArcheryCharacterBase.generated.h"

class UBowComponent;
class UStealthKnifeComponent;

/**
 * Shared base for Player and AI archers.
 * Implements unified 5-zone EHitZone resolution, PM_ArmorLeather attenuation,
 * wound/bleed-out state, bow & stealth knife components, and scavengeable arrow pool.
 */
UCLASS(Abstract, Blueprintable)
class TEST1_API AArcheryCharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	AArcheryCharacterBase();

	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Combat")
	virtual FArrowHitResultData ReceiveArrowHit(
		const FHitResult& Hit,
		const FVector& ShotDirection,
		float DrawEnergy,
		float AngleOffNormalDeg,
		bool bArmorSurface,
		AActor* Attacker);

	UFUNCTION(BlueprintCallable, Category = "Combat")
	virtual bool ReceiveKnifeHit(bool bSilentRearTakedown, AActor* Attacker);

	UFUNCTION(BlueprintPure, Category = "Combat")
	EHitZone ResolveHitZone(const FHitResult& Hit) const;

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsWounded() const { return bIsWounded; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	bool IsDead() const { return bIsDead; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	virtual bool IsUnawareForStealth() const { return false; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	UBowComponent* GetBowComponent() const { return BowComponent; }

	UFUNCTION(BlueprintPure, Category = "Combat")
	UStealthKnifeComponent* GetKnifeComponent() const { return KnifeComponent; }

	UFUNCTION(BlueprintCallable, Category = "Combat")
	int32 TakeScavengeableArrows();

	FSimpleMulticastDelegate OnWound;

	UFUNCTION(BlueprintPure, Category = "Combat")
	int32 GetScavengeableArrows() const { return ScavengeableArrows; }

protected:
	virtual void HandleDeath(const FVector& ImpulseDir, FName HitBone, AActor* Killer);
	virtual void UpdateMovementSpeed();

	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void OnHitReactionBP(const FArrowHitResultData& HitData);

	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void OnWoundedChangedBP(bool bNowWounded);

	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void OnCharacterDiedBP(const FVector& ImpulseDir, FName HitBone);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBowComponent> BowComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStealthKnifeComponent> KnifeComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float BaseWalkSpeedCmS = 360.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float WoundedSpeedScale = 0.58f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float VitalBleedOutDelaySec = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float ArmorMinEnergyToPenetrate = 0.40f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float ArmorGlanceAngleDeg = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	int32 ScavengeableArrows = 3;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	bool bIsWounded = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	bool bIsDead = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	bool bLegWounded = false;

private:
	bool bBleedOutPending = false;
	float BleedOutTimer = 0.f;
	FVector PendingDeathImpulse = FVector::ZeroVector;
	FName PendingDeathBone = NAME_None;
	TWeakObjectPtr<AActor> PendingKiller;
};
