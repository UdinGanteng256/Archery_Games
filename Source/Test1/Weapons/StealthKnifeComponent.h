// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ArcheryTypes.h"
#include "StealthKnifeComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnKnifeStrike, AActor*, Target, bool, bSilentTakedown, bool, bCausedKill);

/**
 * Lean stealth hunting knife fallback:
 * 1) Quiet rear takedown against unaware/investigating targets (recovers arrows)
 * 2) Desperate CQB slash/stab (cooldown + stamina, 2 hits healthy / 1 hit wounded)
 * Strictly NO combos, parries, or melee trees per GDD.
 */
UCLASS(ClassGroup = (Weapons), meta = (BlueprintSpawnableComponent))
class TEST1_API UStealthKnifeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStealthKnifeComponent();
	bool CanTakedown(const FVector& Origin, const FVector& Direction) const;
private:
	AActor* SweepTarget(const FVector& Origin, const FVector& Direction) const;
	bool IsStealthTarget(const AActor* Candidate) const;
public:

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Knife")
	bool TryKnifeAction(const FVector& Origin, const FVector& ForwardDir);

	UFUNCTION(BlueprintPure, Category = "Knife")
	bool CanAttack() const { return CooldownRemaining <= 0.f; }

	UFUNCTION(BlueprintPure, Category = "Knife")
	float GetSwingAlpha() const { return SwingAlpha; }

	UFUNCTION(BlueprintPure, Category = "Knife")
	bool WasLastStrikeStealth() const { return bLastStrikeStealth; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Knife")
	FKnifeAttackParams KnifeParams;

	UPROPERTY(BlueprintAssignable, Category = "Knife")
	FOnKnifeStrike OnKnifeStrike;

private:
	float CooldownRemaining = 0.f;
	float SwingAlpha = 0.f;
	bool bLastStrikeStealth = false;
};
