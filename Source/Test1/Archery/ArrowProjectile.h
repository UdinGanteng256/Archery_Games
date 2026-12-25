// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArcheryTypes.h"
#include "ArrowProjectile.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UArrowConfigDataAsset;
class USurfaceResponseDataAsset;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnArrowImpact, AArrowProjectile*, Arrow, const FHitResult&, HitResult, EPhysicalSurface, SurfaceType);

/**
 * Fixed-step substepped ballistic arrow actor.
 * Supports gravity, quadratic air drag, ravine wind field, archer's paradox vibration,
 * ricochet/break on stone, embed + jiggle spring on wood/flesh/mud, and retrieval.
 */
UCLASS(Blueprintable)
class TEST1_API AArrowProjectile : public AActor
{
	GENERATED_BODY()

public:
	AArrowProjectile();

	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Arrow")
	void Launch(
		const FVector& StartLocation,
		const FVector& LaunchVelocityCmS,
		float DrawEnergy,
		AActor* InOwnerShooter,
		const UArrowConfigDataAsset* ArrowConfig = nullptr,
		const USurfaceResponseDataAsset* SurfaceConfig = nullptr);

	UFUNCTION(BlueprintCallable, Category = "Arrow")
	bool TryRetrieve(AActor* Retriever);

	UFUNCTION(BlueprintPure, Category = "Arrow")
	bool CanBeRetrieved() const { return SimState.State == EArrowState::Embedded && bRetrievable; }

	UFUNCTION(BlueprintPure, Category = "Arrow")
	const FArrowSimState& GetSimState() const { return SimState; }

	UFUNCTION(BlueprintPure, Category = "Arrow")
	EArrowState GetArrowState() const { return SimState.State; }

	UPROPERTY(BlueprintAssignable, Category = "Arrow")
	FOnArrowImpact OnArrowImpact;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> VisualPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> ShaftMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> FletchingMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arrow")
	FArrowBallisticParams BallisticParams;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arrow")
	TObjectPtr<const USurfaceResponseDataAsset> SurfaceResponseConfig;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arrow")
	FArrowSimState SimState;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arrow")
	float MaxLifetimeSec = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arrow")
	float ShaftLengthCm = 78.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arrow")
	bool bDrawDebugTrail = false;

private:
	void SimulateSubstep(float SubDt);
	void HandleImpact(const FHitResult& Hit, const FVector& ImpactVelocity);
	void UpdateEmbedJiggle(float DeltaTime);
	void ReportImpactNoise(const FVector& Location, float NoiseRadiusCm);

	static constexpr float FixedSubstepDt = 1.f / 240.f;
	static constexpr float MaxAccumulatedDt = 0.08f;

	float SubstepAccumulator = 0.f;
	float EmbedJiggleTime = 0.f;
	bool bRetrievable = false;
	bool bIsJiggling = false;
	FRotator BaseEmbedRotation = FRotator::ZeroRotator;

	UPROPERTY()
	TWeakObjectPtr<AActor> ShooterActor;
};
