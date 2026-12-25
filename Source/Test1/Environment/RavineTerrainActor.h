// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RavineTerrainActor.generated.h"

class UProceduralMeshComponent;
class UHierarchicalInstancedStaticMeshComponent;
class UBoxComponent;
class UMaterialInterface;
class UPhysicalMaterial;
class UStaticMesh;

/**
 * Deterministic procedural terrain & forest-cliff ravine generator for L_Ravine_Main (120m x 80m).
 * Generates:
 *  - Sculpted 3-lane terrain mesh (South clearing, Center creek bed, West pine slope, East cliff ledge)
 *  - Creek water surface ribbon following the meandering channel
 *  - Procedural pine forest (multi-tier trunks + conifer canopies), cliff boulders, fallen logs,
 *    and low fern/shrub cover patches aligned to terrain height and slope.
 */
UCLASS(Blueprintable)
class TEST1_API ARavineTerrainActor : public AActor
{
	GENERATED_BODY()

public:
	ARavineTerrainActor();

	virtual void OnConstruction(const FTransform& Transform) override;

	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Terrain")
	void RegenerateTerrain();

	UFUNCTION(BlueprintPure, Category = "Terrain")
	float SampleLocalHeight(float LocalX, float LocalY) const;

	UFUNCTION(BlueprintPure, Category = "Terrain")
	float SampleWorldHeight(float WorldX, float WorldY) const;

	UFUNCTION(BlueprintPure, Category = "Terrain")
	FVector SampleWorldNormal(float WorldX, float WorldY) const;

	UFUNCTION(BlueprintPure, Category = "Terrain")
	float GetCreekCenterY(float LocalX) const;

	UFUNCTION(BlueprintPure, Category = "Terrain")
	const TArray<FVector>& GetCoverPoints() const { return GeneratedCoverPoints; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Shape")
	int32 Seed = 42;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Shape", meta = (ClampMin = "2000.0"))
	float LengthCm = 12000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Shape", meta = (ClampMin = "2000.0"))
	float WidthCm = 8000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Shape", meta = (ClampMin = "50.0", ClampMax = "400.0"))
	float CellSizeCm = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Shape")
	float CreekDepthCm = 185.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Shape")
	float WestSlopeHeightCm = 1050.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Shape")
	float EastCliffLedgeHeightCm = 520.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Shape")
	float OuterRimHeightCm = 1550.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Shape")
	float NoiseHeightCm = 240.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Scenery")
	int32 PineTreeCount = 115;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Scenery")
	int32 BoulderCount = 72;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Scenery")
	int32 FallenLogCount = 18;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Scenery")
	int32 FernClusterCount = 95;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Material")
	TObjectPtr<UMaterialInterface> TerrainMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Material")
	TObjectPtr<UMaterialInterface> WaterMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Material")
	TObjectPtr<UMaterialInterface> BarkMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Material")
	TObjectPtr<UMaterialInterface> FoliageMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Material")
	TObjectPtr<UMaterialInterface> RockMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Material")
	TObjectPtr<UPhysicalMaterial> TerrainPhysMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Material")
	TObjectPtr<UPhysicalMaterial> WoodPhysMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Material")
	TObjectPtr<UPhysicalMaterial> StonePhysMaterial;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> TerrainMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UProceduralMeshComponent> CreekWaterMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> PineTrunksHISM;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> PineCanopiesHISM;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> BouldersHISM;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> FallenLogsHISM;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> FernsHISM;

	UPROPERTY(VisibleAnywhere, Category = "Scenery")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Sedge;

	UPROPERTY(VisibleAnywhere, Category = "Scenery")
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent> LeafLitter;

	UPROPERTY() TObjectPtr<UStaticMesh> Fir;
	UPROPERTY() TObjectPtr<UStaticMesh> Fern;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Terrain|AI")
	TArray<FVector> GeneratedCoverPoints;

private:
	void BuildTerrainGeometry();
	void BuildCreekWaterRibbon();
	void PopulateRavineScenery();

	float Fbm2D(float X, float Y, int32 Octaves) const;
	float SmoothStep(float Edge0, float Edge1, float X) const;
};
