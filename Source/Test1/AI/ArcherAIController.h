// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "ArcheryTypes.h"
#include "ArcherAIController.generated.h"

class UAIPerceptionComponent;
class UAISenseConfig_Sight;
class UAISenseConfig_Hearing;

/**
 * Built-in UE AI Perception + Hierarchical FSM tactical archery controller (GDD Section 11).
 * States: Patrol -> Investigate -> CoverEngage / Flank (capped max 2 flankers) -> Wounded -> Dead.
 * Includes progressive stealth awareness (distance + fog + crouch + concealment),
 * audible bow-draw telegraph, moving-target lead + human spread, cover peeking, and stuck recovery.
 */
UCLASS(Blueprintable)
class TEST1_API AArcherAIController : public AAIController
{
	GENERATED_BODY()

public:
	AArcherAIController();

	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "AI")
	void AlertToLocation(const FVector& WorldLocation, float ImmediateAwareness = 0.45f);

	UFUNCTION(BlueprintCallable, Category = "AI")
	void BroadcastSquadAlert(const FVector& ThreatLocation);

	UFUNCTION(BlueprintPure, Category = "AI")
	FVector GetLastKnownTargetLocation() const { return LastKnownTargetLocation; }

	UFUNCTION(BlueprintPure, Category = "AI")
	float GetAwareness() const { return Awareness; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stealth")
	float FogSightScale = 0.72f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stealth")
	float SquadShoutRadiusCm = 2400.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stealth")
	float BaseAwarenessFillRate = 0.78f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stealth")
	float AwarenessDecayRate = 0.14f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float MinDrawTimeBeforeShotSec = 0.95f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float ReloadCooldownSec = 2.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AimSpreadDegrees = 2.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float EngageMaxRangeCm = 4600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	int32 MaxSimultaneousFlankers = 2;

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	TObjectPtr<UAIPerceptionComponent> ArcherPerception;

	UPROPERTY()
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	UPROPERTY()
	TObjectPtr<UAISenseConfig_Hearing> HearingConfig;

private:
	UFUNCTION()
	void HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	void TransitionToState(EArcherAIState NewState);
	void UpdatePerception(float DeltaTime);
	void TickPatrol(float DeltaTime);
	void TickInvestigate(float DeltaTime);
	void TickCoverEngage(float DeltaTime);
	void TickFlank(float DeltaTime);
	void TickWounded(float DeltaTime);

	void MoveTowardPoint(const FVector& TargetPoint, float AcceptanceRadiusCm);
	void UpdateStuckGuard(float DeltaTime);
	bool PickCoverPosition(const FVector& ThreatPos, FVector& OutCoverPos) const;
	bool PickFlankPosition(const FVector& ThreatPos, FVector& OutFlankPos) const;
	void FaceLocationSmooth(const FVector& WorldLoc, float DeltaTime, float TurnRate = 6.f);
	void FireBallisticArrowAtTarget(const FVector& TargetPos, const FVector& TargetVel);
	int32 CountActiveFlankers() const;

	bool bHasVisualOnPlayer = false;
	bool bHasMoveGoal = false;
	bool bIsPeekingToShoot = false;
	float Awareness = 0.f;
	float TimeSinceLastStimulus = 0.f;
	float StateElapsedSec = 0.f;
	float PatrolPauseTimer = 0.f;
	float ShotCooldownTimer = 0.f;
	float DrawHoldTimer = 0.f;
	float StuckCheckTimer = 0.f;
	int32 PatrolIndex = 0;

	FVector SpawnOrigin = FVector::ZeroVector;
	FVector LastKnownTargetLocation = FVector::ZeroVector;
	FVector CurrentMoveGoal = FVector::ZeroVector;
	FVector LastStuckCheckPos = FVector::ZeroVector;
	TWeakObjectPtr<AActor> PerceivedPlayer;
};
