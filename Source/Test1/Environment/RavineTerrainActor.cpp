// Copyright Epic Games, Inc. All Rights Reserved.

#include "RavineTerrainActor.h"
#include "ProceduralMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ARavineTerrainActor::ARavineTerrainActor()
{
	PrimaryActorTick.bCanEverTick = false;

	TerrainMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("TerrainMesh"));
	SetRootComponent(TerrainMesh);
	TerrainMesh->bUseComplexAsSimpleCollision = true;
	TerrainMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	TerrainMesh->SetCollisionResponseToAllChannels(ECR_Block);
	TerrainMesh->ComponentTags.Add(TEXT("PM_Mud"));
	TerrainMesh->SetCastShadow(true);

	CreekWaterMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("CreekWaterMesh"));
	CreekWaterMesh->SetupAttachment(TerrainMesh);
	CreekWaterMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CreekWaterMesh->SetCastShadow(false);

	PineTrunksHISM = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("PineTrunksHISM"));
	PineTrunksHISM->SetupAttachment(TerrainMesh);
	PineTrunksHISM->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	PineTrunksHISM->SetCollisionResponseToAllChannels(ECR_Block);
	PineTrunksHISM->ComponentTags.Add(TEXT("PM_Wood"));

	PineCanopiesHISM = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("PineCanopiesHISM"));
	PineCanopiesHISM->SetupAttachment(TerrainMesh);
	PineCanopiesHISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	BouldersHISM = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("BouldersHISM"));
	BouldersHISM->SetupAttachment(TerrainMesh);
	BouldersHISM->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	BouldersHISM->SetCollisionResponseToAllChannels(ECR_Block);
	BouldersHISM->ComponentTags.Add(TEXT("PM_Stone"));

	FallenLogsHISM = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("FallenLogsHISM"));
	FallenLogsHISM->SetupAttachment(TerrainMesh);
	FallenLogsHISM->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	FallenLogsHISM->SetCollisionResponseToAllChannels(ECR_Block);
	FallenLogsHISM->ComponentTags.Add(TEXT("PM_Wood"));

	FernsHISM = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("FernsHISM"));
	FernsHISM->SetupAttachment(TerrainMesh);
	FernsHISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FernsHISM->SetCastShadow(false);

	Sedge = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("Sedge"));
	LeafLitter = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("LeafLitter"));
	for (auto* Part : {Sedge.Get(), LeafLitter.Get()})
	{
		Part->SetupAttachment(TerrainMesh);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCanEverAffectNavigation(false);
		Part->SetCastShadow(false);
	}
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Pine(TEXT("/Game/Environment/Meshes/SM_Proc_PineTrunk.SM_Proc_PineTrunk"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Boulder(TEXT("/Game/Environment/Ravine/SM_NockBoulder/StaticMeshes/SM_NockBoulder.SM_NockBoulder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Crown(TEXT("/Game/Environment/Ravine/SM_NockFir/StaticMeshes/SM_NockFir.SM_NockFir"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Shrub(TEXT("/Game/Environment/Ravine/SM_NockFern/StaticMeshes/SM_NockFern.SM_NockFern"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Grass(TEXT("/Game/Environment/Ravine/SM_NockSedge/StaticMeshes/SM_NockSedge.SM_NockSedge"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Leaves(TEXT("/Game/Environment/Ravine/SM_NockLitter/StaticMeshes/SM_NockLitter.SM_NockLitter"));
	Fir = Crown.Object;
	Fern = Shrub.Object;
	PineTrunksHISM->SetStaticMesh(Pine.Object);
	FallenLogsHISM->SetStaticMesh(Pine.Object);
	BouldersHISM->SetStaticMesh(Boulder.Object);
	Sedge->SetStaticMesh(Grass.Object);
	LeafLitter->SetStaticMesh(Leaves.Object);

}

void ARavineTerrainActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RegenerateTerrain();
}

void ARavineTerrainActor::BeginPlay()
{
	Super::BeginPlay();
	if (!TerrainMesh->GetNumSections() || !Sedge->GetInstanceCount() || PineCanopiesHISM->GetStaticMesh() != Fir ||
		!BouldersHISM->GetStaticMesh() || BouldersHISM->GetStaticMesh()->GetName() != TEXT("SM_NockBoulder"))
	{
		RegenerateTerrain();
	}
}

float ARavineTerrainActor::SmoothStep(float Edge0, float Edge1, float X) const
{
	// Several masks deliberately run downhill. Preserve the sign of the interval.
	const float Span = Edge1 - Edge0;
	const float T = FMath::IsNearlyZero(Span) ? 0.f : FMath::Clamp((X-Edge0)/Span,0.f,1.f);
	return T * T * (3.f - 2.f * T);
}

float ARavineTerrainActor::Fbm2D(float X, float Y, int32 Octaves) const
{
	float Sum = 0.f;
	float Amp = 0.5f;
	float Freq = 1.f;
	float Norm = 0.f;

	const float SeedOffsetX = static_cast<float>((Seed * 137) % 10000) * 0.13f;
	const float SeedOffsetY = static_cast<float>((Seed * 251) % 10000) * 0.17f;

	for (int32 i = 0; i < Octaves; ++i)
	{
		const float N = FMath::PerlinNoise2D(FVector2D((X + SeedOffsetX) * Freq, (Y + SeedOffsetY) * Freq));
		Sum += N * Amp;
		Norm += Amp;
		Amp *= 0.48f;
		Freq *= 2.08f;
	}

	return (Norm > KINDA_SMALL_NUMBER) ? (Sum / Norm) : 0.f;
}

float ARavineTerrainActor::GetCreekCenterY(float LocalX) const
{
	const float T = FMath::Clamp(LocalX / FMath::Max(1.f, LengthCm), 0.f, 1.f);
	return FMath::Sin(T * UE_PI * 1.85f + 0.35f) * 780.f + FMath::Sin(T * UE_PI * 3.7f) * 210.f;
}

float ARavineTerrainActor::SampleLocalHeight(float LocalX, float LocalY) const
{
	const float CreekY = GetCreekCenterY(LocalX);
	const float DistFromCreek = LocalY - CreekY;
	const float AbsCreek = FMath::Abs(DistFromCreek);

	const float CreekFactor = 1.f - SmoothStep(380.f, 1450.f, AbsCreek);
	float Height = -CreekDepthCm * CreekFactor;

	if (DistFromCreek < 0.f)
	{
		const float W = -DistFromCreek;
		const float BaseSlope = SmoothStep(550.f, 3900.f, W) * WestSlopeHeightCm;
		const float TerraceWave = FMath::Sin(W * 0.0028f) * 65.f * SmoothStep(800.f, 2200.f, W);
		Height += BaseSlope + TerraceWave;
	}
	else
	{
		const float E = DistFromCreek;
		const float LedgeRise = SmoothStep(750.f, 1650.f, E) * EastCliffLedgeHeightCm;
		const float RimRise = SmoothStep(2550.f, 3900.f, E) * (OuterRimHeightCm - EastCliffLedgeHeightCm);
		Height += LedgeRise + RimRise;
	}

	const float MacroNoise = Fbm2D(LocalX * 0.00028f, LocalY * 0.00028f, 4);
	const float DetailNoise = Fbm2D(LocalX * 0.0011f, LocalY * 0.0011f, 3);
	const float Ridge = (1.f - FMath::Abs(MacroNoise)) * 0.45f;
	float Organic = (MacroNoise * 0.85f + DetailNoise * 0.35f + Ridge * 0.30f) * NoiseHeightCm;

	Organic *= FMath::Lerp(0.28f, 1.0f, 1.f - CreekFactor);

	// Flatten South Calibration Clearing around spawn (X=0..1800, Y=-700..700)
	const float ClearingDistX = FMath::Max(0.f, LocalX - 700.f);
	const float ClearingDistY = FMath::Abs(LocalY);
	const float ClearingRadial = FMath::Sqrt(ClearingDistX * ClearingDistX + ClearingDistY * ClearingDistY * 1.6f);
	const float ClearingFlatten = 1.f - SmoothStep(450.f, 1450.f, ClearingRadial);
	Height = FMath::Lerp(Height + Organic, 0.f, ClearingFlatten * 0.88f);

	if (LocalX < 250.f)
	{
		Height += SmoothStep(250.f, -150.f, LocalX) * 180.f;
	}

	const float NorthBank = SmoothStep(LengthCm - 1800.f, LengthCm, LocalX) * SmoothStep(700.f, 2600.f, AbsCreek) * 420.f;
	Height += NorthBank;

	// Extend a steep, forested rim behind spawn and past the playable banks.
	const float Outside = FMath::Max3(-LocalX, LocalX-LengthCm, FMath::Abs(LocalY)-WidthCm*.5f);
	return Height + SmoothStep(0.f, 1550.f, Outside)*(1480.f + 610.f * MacroNoise);
}

float ARavineTerrainActor::SampleWorldHeight(float WorldX, float WorldY) const
{
	const FVector Local = GetActorTransform().InverseTransformPosition(FVector(WorldX, WorldY, 0.f));
	const float LocalZ = SampleLocalHeight(Local.X, Local.Y);
	return GetActorTransform().TransformPosition(FVector(Local.X, Local.Y, LocalZ)).Z;
}

FVector ARavineTerrainActor::SampleWorldNormal(float WorldX, float WorldY) const
{
	const float Eps = 50.f;
	const float HX0 = SampleWorldHeight(WorldX - Eps, WorldY);
	const float HX1 = SampleWorldHeight(WorldX + Eps, WorldY);
	const float HY0 = SampleWorldHeight(WorldX, WorldY - Eps);
	const float HY1 = SampleWorldHeight(WorldX, WorldY + Eps);
	const FVector dX(2.f * Eps, 0.f, HX1 - HX0);
	const FVector dY(0.f, 2.f * Eps, HY1 - HY0);
	FVector N = FVector::CrossProduct(dX, dY).GetSafeNormal();
	return N.Z < 0.f ? -N : N;
}

void ARavineTerrainActor::RegenerateTerrain()
{
	BuildTerrainGeometry();
	BuildCreekWaterRibbon();
	PopulateRavineScenery();
}

void ARavineTerrainActor::BuildTerrainGeometry()
{
	if (!TerrainMesh)
	{
		return;
	}

	constexpr float Apron = 1800.f;
	const int32 NumX = FMath::Max(8, FMath::RoundToInt((LengthCm+Apron*2) / CellSizeCm)) + 1;
	const int32 NumY = FMath::Max(8, FMath::RoundToInt((WidthCm+Apron*2) / CellSizeCm)) + 1;
	const float HalfW = WidthCm * 0.5f;

	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> VertexColors;
	TArray<FProcMeshTangent> Tangents;

	const int32 VertCount = NumX * NumY;
	Vertices.Reserve(VertCount);
	Normals.Reserve(VertCount);
	UVs.Reserve(VertCount);
	VertexColors.Reserve(VertCount);
	Tangents.Reserve(VertCount);
	Triangles.Reserve((NumX - 1) * (NumY - 1) * 6);

	const float StepX = (LengthCm+Apron*2) / static_cast<float>(NumX - 1);
	const float StepY = (WidthCm+Apron*2) / static_cast<float>(NumY - 1);

	for (int32 ix = 0; ix < NumX; ++ix)
	{
		const float X = ix * StepX - Apron;
		const float CreekY = GetCreekCenterY(X);

		for (int32 iy = 0; iy < NumY; ++iy)
		{
			const float Y = -HalfW - Apron + iy * StepY;
			const float Z = SampleLocalHeight(X, Y);

			Vertices.Emplace(X, Y, Z);
			UVs.Emplace(X / 400.f, Y / 400.f);

			const float HX0 = SampleLocalHeight(X - StepX * 0.5f, Y);
			const float HX1 = SampleLocalHeight(X + StepX * 0.5f, Y);
			const float HY0 = SampleLocalHeight(X, Y - StepY * 0.5f);
			const float HY1 = SampleLocalHeight(X, Y + StepY * 0.5f);

			const FVector dX(StepX, 0.f, HX1 - HX0);
			const FVector dY(0.f, StepY, HY1 - HY0);
			const FVector N = FVector::CrossProduct(dX, dY).GetSafeNormal();
			Normals.Add(N.Z < 0.f ? -N : N);
			Tangents.Emplace(dX.GetSafeNormal(), false);

			const float DistToCreek = FMath::Abs(Y - CreekY);
			const float WetMudMask = 1.f - SmoothStep(260.f, 920.f, DistToCreek);
			const float CliffRockMask = SmoothStep(0.84f, 0.62f, FMath::Abs(N.Z));
			const float WestBias = SmoothStep(400.f, -1400.f, Y - CreekY);
			const float MossMask = FMath::Clamp((1.f - CliffRockMask) * (0.35f + 0.55f * WestBias) * (1.f - WetMudMask * 0.65f), 0.f, 1.f);

			VertexColors.Emplace(WetMudMask, CliffRockMask, MossMask, 1.f);
		}
	}

	// Verified upward-facing (+Z) winding for UE ProceduralMeshComponent
	for (int32 ix = 0; ix < NumX - 1; ++ix)
	{
		for (int32 iy = 0; iy < NumY - 1; ++iy)
		{
			const int32 V00 = ix * NumY + iy;
			const int32 V10 = (ix + 1) * NumY + iy;
			const int32 V01 = ix * NumY + (iy + 1);
			const int32 V11 = (ix + 1) * NumY + (iy + 1);

			Triangles.Add(V00);
			Triangles.Add(V01);
			Triangles.Add(V11);

			Triangles.Add(V00);
			Triangles.Add(V11);
			Triangles.Add(V10);
		}
	}

	TerrainMesh->ClearAllMeshSections();
	TerrainMesh->CreateMeshSection_LinearColor(0, Vertices, Triangles, Normals, UVs, VertexColors, Tangents, true);

	if (TerrainMaterial)
	{
		TerrainMesh->SetMaterial(0, TerrainMaterial);
	}
	if (TerrainPhysMaterial)
	{
		TerrainMesh->SetPhysMaterialOverride(TerrainPhysMaterial);
	}
}

void ARavineTerrainActor::BuildCreekWaterRibbon()
{
	if (!CreekWaterMesh)
	{
		return;
	}

	const int32 SegsX = 64;
	const float WaterHalfWidth = 920.f;
	const float WaterLevelOffset = -152.f; // Sits naturally in the carved creek trough (-185cm)

	TArray<FVector> Verts;
	TArray<int32> Tris;
	TArray<FVector> Norms;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;
	TArray<FProcMeshTangent> Tangents;

	for (int32 i = 0; i <= SegsX; ++i)
	{
		const float X = -350.f + (LengthCm + 780.f) * (static_cast<float>(i) / SegsX);
		const float Cy = GetCreekCenterY(X);
		const float Z = WaterLevelOffset;

		Verts.Emplace(X, Cy - WaterHalfWidth, Z);
		Verts.Emplace(X, Cy + WaterHalfWidth, Z);
		Norms.Add(FVector::UpVector);
		Norms.Add(FVector::UpVector);
		UVs.Emplace(X / 300.f, 0.f);
		UVs.Emplace(X / 300.f, 3.f);
		Colors.Add(FLinearColor::White);
		Colors.Add(FLinearColor::White);
		Tangents.Emplace(FVector::ForwardVector, false);
		Tangents.Emplace(FVector::ForwardVector, false);
	}

	for (int32 i = 0; i < SegsX; ++i)
	{
		const int32 L0 = i * 2;
		const int32 R0 = L0 + 1;
		const int32 L1 = L0 + 2;
		const int32 R1 = L0 + 3;

		Tris.Add(L0);
		Tris.Add(R0);
		Tris.Add(R1);

		Tris.Add(L0);
		Tris.Add(R1);
		Tris.Add(L1);
	}

	CreekWaterMesh->ClearAllMeshSections();
	CreekWaterMesh->CreateMeshSection_LinearColor(0, Verts, Tris, Norms, UVs, Colors, Tangents, false);
	if (WaterMaterial)
	{
		CreekWaterMesh->SetMaterial(0, WaterMaterial);
	}
}

void ARavineTerrainActor::PopulateRavineScenery()
{
	PineTrunksHISM->ClearInstances();
	PineCanopiesHISM->ClearInstances();
	BouldersHISM->ClearInstances();
	FallenLogsHISM->ClearInstances();
	FernsHISM->ClearInstances();
	Sedge->ClearInstances();
	LeafLitter->ClearInstances();
	PineCanopiesHISM->SetStaticMesh(Fir);
	FernsHISM->SetStaticMesh(Fern);
	FallenLogsHISM->SetStaticMesh(PineTrunksHISM->GetStaticMesh());
	Sedge->SetCullDistances(2600,4200);
	LeafLitter->SetCullDistances(1300,2300);
	FernsHISM->SetCullDistances(3400,5700);
	GeneratedCoverPoints.Reset();

	if (BarkMaterial)
	{
		PineTrunksHISM->SetMaterial(0, BarkMaterial);
		FallenLogsHISM->SetMaterial(0, BarkMaterial);
	}
	if (FoliageMaterial)
	{
		PineCanopiesHISM->SetMaterial(0, FoliageMaterial);
		FernsHISM->SetMaterial(0, FoliageMaterial);
		Sedge->SetMaterial(0, FoliageMaterial);
		LeafLitter->SetMaterial(0, FoliageMaterial);
	}
	if (RockMaterial)
	{
		BouldersHISM->SetMaterial(0, RockMaterial);
	}
	if (WoodPhysMaterial)
	{
		PineTrunksHISM->SetPhysMaterialOverride(WoodPhysMaterial);
		FallenLogsHISM->SetPhysMaterialOverride(WoodPhysMaterial);
	}
	if (StonePhysMaterial)
	{
		BouldersHISM->SetPhysMaterialOverride(StonePhysMaterial);
	}

	FRandomStream Rng(Seed * 7919 + 31);
	const float HalfW = WidthCm * 0.5f;

	auto IsSpawnSightlineClear = [](float X, float Y) -> bool
	{
		// Keep South Calibration Clearing & 12m stump sightline open
		return (X < 1850.f && FMath::Abs(Y) < 420.f);
	};

	// The trunk and crown meshes share a ground pivot. Normalize to actual
	// centimeters instead of scaling them like centered engine primitives.
	auto PlantFir = [this](float X, float Y, float Height, float Radius, FRotator Rotation)
	{
		const float Ground = SampleLocalHeight(X,Y);
		const FVector Base(X,Y,Ground-10);
		const float H = Height/1020;
		const float R = Radius/34;
		PineTrunksHISM->AddInstance(FTransform(Rotation,Base,FVector(R,R,H)));
		PineCanopiesHISM->AddInstance(FTransform(Rotation,Base,FVector(H,H,H)));
	};

	// 1) Procedural layered pine forest (dense west pine slope + scattered ravine ridges)
	int32 PlacedTrees = 0;
	for (int32 Attempt = 0; Attempt < PineTreeCount * 4 && PlacedTrees < PineTreeCount; ++Attempt)
	{
		const float X = Rng.FRandRange(300.f, LengthCm - 350.f);
		// Bias density toward west pine slope & outer ridges
		float Y = Rng.FRandRange(-HalfW + 300.f, HalfW - 300.f);
		if (Rng.FRand() < 0.52f)
		{
			Y = Rng.FRandRange(-HalfW + 350.f, GetCreekCenterY(X) - 420.f);
		}
		if (IsSpawnSightlineClear(X, Y)) continue;

		const float CreekDist = FMath::Abs(Y - GetCreekCenterY(X));
		if (CreekDist < 540.f || (X<4100 && FMath::Abs(Y - X*.08f)<380)) continue; // Keep creek bed unobstructed

		const float Z = SampleLocalHeight(X, Y);
		const FVector N = SampleWorldNormal(X, Y);
		if (N.Z < 0.62f) continue; // Skip vertical cliff faces

		const float HeightScale = Rng.FRandRange(7.5f, 13.5f);
		const float RadiusScale = Rng.FRandRange(0.42f, 0.72f);
		const float LeanPitch = Rng.FRandRange(-3.5f, 3.5f);
		const float LeanRoll = Rng.FRandRange(-3.5f, 3.5f);
		const float Yaw = Rng.FRandRange(0.f, 360.f);

		PlantFir(X,Y,HeightScale*96,RadiusScale*52,FRotator(LeanPitch,Yaw,LeanRoll));

		// Register usable tree-trunk cover points for tactical AI
		if (X > 2200.f && X < 10800.f && FMath::Abs(Y) < 3100.f)
		{
			GeneratedCoverPoints.Add(GetActorTransform().TransformPosition(FVector(X, Y, Z)));
		}
		++PlacedTrees;
	}

	// 2) Mossy cliff boulders & tactical cover rocks along creek banks & east ledge
	for (int32 i = 0; i < BoulderCount; ++i)
	{
		const float X = Rng.FRandRange(700.f, LengthCm - 400.f);
		float Y = Rng.FRandRange(-HalfW + 400.f, HalfW - 400.f);
		if (i < BoulderCount / 2)
		{
			// Cluster half along creek banks & east cliff edge for tactical cover
			const float Side = Rng.FRand() < 0.5f ? -1.f : 1.f;
			Y = GetCreekCenterY(X) + Side * Rng.FRandRange(420.f, 2200.f);
		}
		if (IsSpawnSightlineClear(X, Y) || FMath::Abs(Y-GetCreekCenterY(X)) < 330.f) continue;

		const float Z = SampleLocalHeight(X, Y);
		const float SX = Rng.FRandRange(1.1f, 3.2f);
		const float SY = Rng.FRandRange(0.95f, 2.8f);
		const float SZ = Rng.FRandRange(0.65f, 1.95f);

		const FVector SlopeN = SampleWorldNormal(X, Y);
		const FQuat SlopeAlign = FQuat::FindBetweenNormals(FVector::UpVector, FMath::Lerp(FVector::UpVector, SlopeN, 0.55f).GetSafeNormal());
		const FRotator Jitter(Rng.FRandRange(-14.f, 14.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(-14.f, 14.f));
		const FTransform RockTf(
			SlopeAlign * Jitter.Quaternion(),
			FVector(X, Y, Z - SZ * 34.f),
			FVector(SX*.54f, SY*.54f, SZ*.64f));
		BouldersHISM->AddInstance(RockTf);

		if (SX >= 1.7f && X > 2200.f && X < 10800.f)
		{
			GeneratedCoverPoints.Add(GetActorTransform().TransformPosition(FVector(X, Y, Z)));
		}
	}

	// 3) Fallen logs spanning creek banks & stealth lanes
	for (int32 i = 0; i < FallenLogCount; ++i)
	{
		const float X = Rng.FRandRange(1900.f, LengthCm - 800.f);
		const float Y = GetCreekCenterY(X) + Rng.FRandRange(-2100.f, 1400.f);
		const float Z = SampleLocalHeight(X, Y);
		const float LogLen = Rng.FRandRange(3.2f, 6.2f);
		const float LogRad = Rng.FRandRange(0.38f, 0.62f);

		if (FMath::Abs(Y-GetCreekCenterY(X)) < 440) continue;
		const FVector Axis = FRotator(0,Rng.FRandRange(0.f,360.f),0).Vector() * (LogLen*50);
		FVector A = FVector(X,Y,Z) - Axis, B = FVector(X,Y,Z) + Axis;
		A.Z = SampleLocalHeight(A.X,A.Y)+10;
		B.Z = SampleLocalHeight(B.X,B.Y)+10;
		if (FMath::Abs(B.Z-A.Z)>145.f) continue;
		FallenLogsHISM->AddInstance(FTransform(FRotationMatrix::MakeFromZ(B-A).Rotator(), A,
			FVector(LogRad*1.45,LogRad*1.45,(B-A).Size()/1020.)));
		GeneratedCoverPoints.Add(GetActorTransform().TransformPosition(FVector(X, Y, Z)));
	}

	// Draw distant trees outside the original rectangle to enclose the skyline.
	FRandomStream Plants(Seed+1703);
	for (int32 I=0; I<196; ++I)
	{
		const float Side = (I%2==0) ? 1.f : -1.f;
		const float Depth = Plants.FRandRange(240,1570);
		const float X = I%4 < 2 ? Plants.FRandRange(-800,LengthCm+800) : (Side>0 ? LengthCm+Depth : -Depth);
		const float Y = I%4 < 2 ? Side*(HalfW+Depth) : Plants.FRandRange(-HalfW,HalfW);
		PlantFir(X,Y,Plants.FRandRange(880,1720),Plants.FRandRange(22,43),FRotator(0,Plants.FRandRange(0,360),0));
	}

	for (int32 I=0; I<FernClusterCount*38; ++I)
	{
		const float X = Plants.FRandRange(50,LengthCm-80);
		const float Y = Plants.FRandRange(-HalfW+80,HalfW-80);
		const float Z = SampleLocalHeight(X,Y);
		if (Z < -149 || (X<1860 && FMath::Abs(Y)<94)) continue;
		const FVector N = SampleWorldNormal(X,Y);
		if (N.Z < .68) continue;
		const float Angle = Plants.FRandRange(0,360);
		const FQuat Rot = FQuat::FindBetweenNormals(FVector::UpVector,N)*FRotator(0,Angle,0).Quaternion();
		const float S = Plants.FRandRange(.54f,1.36f);
		if (I%4==0)
			FernsHISM->AddInstance(FTransform(Rot,FVector(X,Y,Z-3),FVector(S,S,S*1.23)));
		else
			Sedge->AddInstance(FTransform(Rot,FVector(X,Y,Z-4),FVector(S)));
	}

	for (int32 I=0; I<720; ++I)
	{
		const float X = Plants.FRandRange(0,LengthCm);
		const float Y = Plants.FRandRange(-2250,2250);
		const float Z = SampleLocalHeight(X,Y);
		if (Z < -148) continue;
		const FQuat Rot = FQuat::FindBetweenNormals(FVector::UpVector,SampleWorldNormal(X,Y))
			* FRotator(0,Plants.FRandRange(0,360),0).Quaternion();
		LeafLitter->AddInstance(FTransform(Rot,FVector(X,Y,Z+1),FVector(Plants.FRandRange(.6f,1.35f))));
	}
}
