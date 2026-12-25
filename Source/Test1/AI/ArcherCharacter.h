// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ArcheryCharacterBase.h"
#include "ArcherCharacter.generated.h"

class UStaticMeshComponent;

/**
 * Tactical forest archer AI pawn (BP_AI_ForestArcher base).
 * Renders a grounded hooded ranger silhouette (legs, armored torso, cloak/hood, quiver, bow)
 * that visibly lifts and draws its bow before firing; automatically hides proxies when a
 * full SkeletalMesh is assigned.
 */
UCLASS(Blueprintable)
class TEST1_API AArcherCharacter : public AArcheryCharacterBase
{
	GENERATED_BODY()

public:
	AArcherCharacter();

	virtual void Tick(float DeltaTime) override;
	virtual bool IsUnawareForStealth() const override;

	UFUNCTION(BlueprintCallable, Category = "AI")
	void SetAIState(EArcherAIState NewState);

	UFUNCTION(BlueprintPure, Category = "AI")
	EArcherAIState GetAIState() const { return AIState; }

	UFUNCTION(BlueprintCallable, Category = "AI")
	void SetAwareness(float InAwareness) { Awareness = FMath::Clamp(InAwareness, 0.f, 1.f); }

	UFUNCTION(BlueprintPure, Category = "AI")
	float GetAwareness() const { return Awareness; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
	TArray<FVector> PatrolWaypoints;

protected:
	virtual void BeginPlay() override;
	virtual void HandleDeath(const FVector& ImpulseDir, FName HitBone, AActor* Killer) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Silhouette")
	TObjectPtr<UStaticMeshComponent> GreyboxHead;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Silhouette")
	TObjectPtr<UStaticMeshComponent> GreyboxHood;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Silhouette")
	TObjectPtr<UStaticMeshComponent> GreyboxChest;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Silhouette")
	TObjectPtr<UStaticMeshComponent> GreyboxPelvis;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Silhouette")
	TObjectPtr<UStaticMeshComponent> GreyboxLeftLeg;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Silhouette")
	TObjectPtr<UStaticMeshComponent> GreyboxRightLeg;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Silhouette")
	TObjectPtr<UStaticMeshComponent> GreyboxBowArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Silhouette")
	TObjectPtr<UStaticMeshComponent> GreyboxBowMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Silhouette")
	TObjectPtr<UStaticMeshComponent> GreyboxQuiver;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	EArcherAIState AIState = EArcherAIState::Patrol;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "AI")
	float Awareness = 0.f;

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Ranger;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> LeftBoot;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> RightBoot;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> LeftSleeve;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> RightSleeve;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Recurve;

	float StridePhase = 0.f;
};
