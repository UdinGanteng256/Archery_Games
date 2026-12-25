// Copyright Epic Games, Inc. All Rights Reserved.

#include "ArrowProjectile.h"
#include "ArcheryDataAssets.h"
#include "ArcheryCharacterBase.h"
#include "BowComponent.h"
#include "WindSubsystem.h"
#include "Test1.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Perception/AISense_Hearing.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

AArrowProjectile::AArrowProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	VisualPivot = CreateDefaultSubobject<USceneComponent>(TEXT("VisualPivot"));
	VisualPivot->SetupAttachment(Root);

	ShaftMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShaftMesh"));
	ShaftMesh->SetupAttachment(VisualPivot);
	ShaftMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ShaftMesh->SetCastShadow(true);

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
	HeadMesh->SetupAttachment(VisualPivot);
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	FletchingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FletchingMesh"));
	FletchingMesh->SetupAttachment(VisualPivot);
	FletchingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Arrow(TEXT("/Game/Weapons/SM_Forma_WoodArrow/StaticMeshes/SM_Forma_WoodArrow.SM_Forma_WoodArrow"));
	ShaftMesh->SetStaticMesh(Arrow.Object);
	ShaftMesh->SetRelativeLocation(FVector(-5.8, 0, 0)); // align steel tip to trace

}

void AArrowProjectile::BeginPlay()
{
	Super::BeginPlay();
	SetLifeSpan(MaxLifetimeSec);
}

void AArrowProjectile::Launch(
	const FVector& StartLocation,
	const FVector& LaunchVelocityCmS,
	float DrawEnergy,
	AActor* InOwnerShooter,
	const UArrowConfigDataAsset* ArrowConfig,
	const USurfaceResponseDataAsset* SurfaceConfig)
{
	if (ArrowConfig)
	{
		BallisticParams = ArrowConfig->BallisticParams;
		ShaftLengthCm = ArrowConfig->ShaftLengthCm;
		MaxLifetimeSec = ArrowConfig->MaxLifetimeSec;
		SetLifeSpan(MaxLifetimeSec);
	}

	if (SurfaceConfig)
	{
		SurfaceResponseConfig = SurfaceConfig;
	}

	ShooterActor = InOwnerShooter;
	SetOwner(InOwnerShooter);

	SimState.Position = StartLocation;
	SimState.Velocity = LaunchVelocityCmS;
	SimState.AgeSec = 0.f;
	SimState.OscillationPhase = 0.f;
	SimState.LaunchDrawEnergy = FMath::Clamp(DrawEnergy, 0.f, 1.f);
	SimState.State = EArrowState::InFlight;

	bRetrievable = false;
	bIsJiggling = false;
	SubstepAccumulator = 0.f;

	SetActorLocationAndRotation(StartLocation, LaunchVelocityCmS.Rotation());
}

void AArrowProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (SimState.State == EArrowState::InFlight)
	{
		SubstepAccumulator = FMath::Min(SubstepAccumulator + DeltaTime, MaxAccumulatedDt);
		while (SubstepAccumulator >= FixedSubstepDt && SimState.State == EArrowState::InFlight)
		{
			SimulateSubstep(FixedSubstepDt);
			SubstepAccumulator -= FixedSubstepDt;
		}
		return;
	}

	if (SimState.State == EArrowState::Embedded && bIsJiggling)
	{
		UpdateEmbedJiggle(DeltaTime);
	}
}

void AArrowProjectile::SimulateSubstep(float SubDt)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector PrevPos = SimState.Position;

	// Sample ravine wind field
	FVector WindVelCmS = FVector::ZeroVector;
	if (const UWindSubsystem* WindSub = World->GetSubsystem<UWindSubsystem>())
	{
		WindVelCmS = WindSub->SampleWindAtLocation(PrevPos);
	}

	// Relative airflow velocity in meters/sec for physical quadratic drag
	const FVector RelVelCmS = SimState.Velocity - (WindVelCmS * BallisticParams.WindInfluence);
	const FVector RelVelMS = RelVelCmS * 0.01f;
	const float RelSpeedMS = RelVelMS.Size();

	FVector DragAccelCmS2 = FVector::ZeroVector;
	if (RelSpeedMS > KINDA_SMALL_NUMBER && BallisticParams.MassKg > KINDA_SMALL_NUMBER)
	{
		const float DragForceN = 0.5f * BallisticParams.AirDensityKgM3 * RelSpeedMS * RelSpeedMS
			* BallisticParams.DragCoefficient * BallisticParams.CrossSectionAreaM2;
		const float DragAccelMS2 = DragForceN / BallisticParams.MassKg;
		DragAccelCmS2 = -RelVelMS.GetSafeNormal() * (DragAccelMS2 * 100.f);
	}

	const FVector GravityAccelCmS2(0.f, 0.f, -BallisticParams.GravityCmS2);
	const FVector TotalAccel = GravityAccelCmS2 + DragAccelCmS2;

	// Semi-implicit Euler integration
	SimState.Velocity += TotalAccel * SubDt;
	const FVector NextPos = PrevPos + SimState.Velocity * SubDt;
	SimState.AgeSec += SubDt;

	// Swept segment trace returning physical material & bone info
	FHitResult Hit;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ArrowBallisticTrace), true, this);
	QueryParams.bReturnPhysicalMaterial = true;
	if (ShooterActor.IsValid() && SimState.AgeSec < 0.12f)
	{
		QueryParams.AddIgnoredActor(ShooterActor.Get());
	}

	const bool bHit = World->LineTraceSingleByChannel(
		Hit,
		PrevPos,
		NextPos,
		ECC_Visibility,
		QueryParams);

	if (bDrawDebugTrail)
	{
		DrawDebugLine(World, PrevPos, bHit ? Hit.ImpactPoint : NextPos, FColor::Yellow, false, 3.f, 0, 0.6f);
	}

	if (bHit)
	{
		HandleImpact(Hit, SimState.Velocity);
		return;
	}

	SimState.Position = NextPos;

	// Velocity alignment + archer's paradox sinusoidal shaft wobble early in flight
	FRotator FlightRot = SimState.Velocity.Rotation();
	const float WobbleDecay = FMath::Exp(-SimState.AgeSec * 5.2f);
	SimState.OscillationPhase += SubDt * 38.f;
	const float YawWobble = FMath::Sin(SimState.OscillationPhase) * 2.8f * WobbleDecay;
	VisualPivot->SetRelativeRotation(FRotator(0.f, YawWobble, 0.f));

	SetActorLocationAndRotation(SimState.Position, FlightRot);
}

void AArrowProjectile::HandleImpact(const FHitResult& Hit, const FVector& ImpactVelocity)
{
	const FVector ImpactDir = ImpactVelocity.GetSafeNormal();
	const FVector Normal = Hit.ImpactNormal.GetSafeNormal();

	EPhysicalSurface SurfaceType = SurfaceType_Default;
	if (Hit.PhysMaterial.IsValid())
	{
		SurfaceType = Hit.PhysMaterial->SurfaceType;
	}
	else if (Hit.Component.IsValid())
	{
		if (Hit.Component->ComponentHasTag(TEXT("PM_Stone"))) SurfaceType = NockSurfaceTypes::Stone;
		else if (Hit.Component->ComponentHasTag(TEXT("PM_Wood"))) SurfaceType = NockSurfaceTypes::Wood;
		else if (Hit.Component->ComponentHasTag(TEXT("PM_Mud"))) SurfaceType = NockSurfaceTypes::Mud;
		else if (Hit.Component->ComponentHasTag(TEXT("PM_Flesh"))) SurfaceType = NockSurfaceTypes::Flesh;
		else if (Hit.Component->ComponentHasTag(TEXT("PM_ArmorLeather"))) SurfaceType = NockSurfaceTypes::ArmorLeather;
	}

	const FSurfaceImpactResponse Response = SurfaceResponseConfig
		? SurfaceResponseConfig->GetResponseForSurface(SurfaceType)
		: USurfaceResponseDataAsset::MakeDefaultResponse(SurfaceType);

	// Grazing angle measured from surface plane (0 deg = parallel graze, 90 deg = perpendicular)
	const float NormalDot = FMath::Clamp(FMath::Abs(FVector::DotProduct(ImpactDir, Normal)), 0.f, 1.f);
	const float ImpactAngleFromSurfaceDeg = FMath::RadiansToDegrees(FMath::Asin(NormalDot));
	const float AngleOffNormalDeg = 90.f - ImpactAngleFromSurfaceDeg;

	SimState.Position = Hit.ImpactPoint;
	ReportImpactNoise(Hit.ImpactPoint, Response.NoiseRadiusCm);

	const TCHAR* SfxPath = TEXT("/Game/Audio/SFX_MudImpact.SFX_MudImpact");
	if (SurfaceType == NockSurfaceTypes::Wood) SfxPath = TEXT("/Game/Audio/SFX_WoodImpact.SFX_WoodImpact");
	else if (SurfaceType == NockSurfaceTypes::Stone) SfxPath = TEXT("/Game/Audio/SFX_StoneImpact.SFX_StoneImpact");
	else if (SurfaceType == NockSurfaceTypes::Flesh || SurfaceType == NockSurfaceTypes::ArmorLeather) SfxPath = TEXT("/Game/Audio/SFX_FleshImpact.SFX_FleshImpact");
	if (USoundBase* HitSfx = LoadObject<USoundBase>(nullptr, SfxPath))
	{
		UGameplayStatics::PlaySoundAtLocation(this, HitSfx, Hit.ImpactPoint, 0.85f, FMath::FRandRange(0.92f, 1.08f));
	}

	// Apply unified 5-zone hit handling if target is an archery character
	if (AArcheryCharacterBase* HitChar = Cast<AArcheryCharacterBase>(Hit.GetActor()))
	{
		const bool bHitArmor = (SurfaceType == NockSurfaceTypes::ArmorLeather);
		FArrowHitResultData HitData = HitChar->ReceiveArrowHit(
			Hit,
			ImpactDir,
			SimState.LaunchDrawEnergy,
			AngleOffNormalDeg,
			bHitArmor,
			ShooterActor.Get());

		UE_LOG(LogNock, Log, TEXT("Arrow hit %s zone=%d armorAtten=%d wound=%d kill=%d energy=%.2f"),
			*HitChar->GetName(),
			static_cast<int32>(HitData.HitZone),
			HitData.bArmorAttenuated ? 1 : 0,
			HitData.bCausedWound ? 1 : 0,
			HitData.bCausedKill ? 1 : 0,
			SimState.LaunchDrawEnergy);
	}

	// Ricochet on glancing hard surfaces (e.g., stone or glancing armor)
	const bool bShouldRicochet = (!Response.bCanEmbed || SurfaceType == NockSurfaceTypes::Stone)
		&& ImpactAngleFromSurfaceDeg < Response.RicochetAngleThresholdDeg
		&& ImpactVelocity.Size() > 900.f;

	if (bShouldRicochet)
	{
		const FVector ReflectedDir = FMath::GetReflectionVector(ImpactDir, Normal);
		SimState.Velocity = ReflectedDir * (ImpactVelocity.Size() * Response.RicochetSpeedRetention);
		SimState.Position = Hit.ImpactPoint + Normal * 3.f;
		SetActorLocationAndRotation(SimState.Position, SimState.Velocity.Rotation());
		OnArrowImpact.Broadcast(this, Hit, SurfaceType);
		return;
	}

	// Hard perpendicular stone hit can break shaft
	const float BreakChance = (SurfaceType == NockSurfaceTypes::Stone)
		? BallisticParams.StoneBreakProbability
		: Response.BreakChance;

	if (!Response.bCanEmbed || (BreakChance > 0.f && FMath::FRand() < BreakChance))
	{
		SimState.State = EArrowState::Broken;
		bRetrievable = false;
		SimState.Velocity = FVector::ZeroVector;
		SetActorLocationAndRotation(Hit.ImpactPoint, ImpactDir.Rotation());
		VisualPivot->SetRelativeRotation(FRotator(0.f, 0.f, 0.f));
		ShaftMesh->SetRelativeScale3D(FVector(0.5f, 1.f, 1.f)); // visually snapped shaft
		SetLifeSpan(12.f);
		OnArrowImpact.Broadcast(this, Hit, SurfaceType);
		return;
	}

	// Embed along impact tangent with micro-jiggle spring oscillation
	SimState.State = EArrowState::Embedded;
	SimState.Velocity = FVector::ZeroVector;
	bRetrievable = Response.bRetrievable;
	bIsJiggling = true;
	EmbedJiggleTime = 0.f;

	const FVector EmbedLocation = Hit.ImpactPoint + ImpactDir * Response.PenetrationDepthCm;
	const FRotator EmbedRotation = ImpactDir.Rotation();
	SetActorLocationAndRotation(EmbedLocation, EmbedRotation);
	BaseEmbedRotation = VisualPivot->GetRelativeRotation();
	VisualPivot->SetRelativeRotation(FRotator::ZeroRotator);

	if (Hit.Component.IsValid())
	{
		AttachToComponent(
			Hit.Component.Get(),
			FAttachmentTransformRules::KeepWorldTransform,
			Hit.BoneName);
	}

	OnArrowImpact.Broadcast(this, Hit, SurfaceType);
}

void AArrowProjectile::UpdateEmbedJiggle(float DeltaTime)
{
	EmbedJiggleTime += DeltaTime;
	const float Decay = FMath::Exp(-EmbedJiggleTime * 9.5f);
	if (Decay < 0.015f)
	{
		VisualPivot->SetRelativeRotation(FRotator::ZeroRotator);
		bIsJiggling = false;
		return;
	}

	const float PitchWobble = FMath::Sin(EmbedJiggleTime * 68.f) * 3.8f * Decay;
	const float YawWobble = FMath::Cos(EmbedJiggleTime * 54.f) * 2.2f * Decay;
	VisualPivot->SetRelativeRotation(FRotator(PitchWobble, YawWobble, 0.f));
}

void AArrowProjectile::ReportImpactNoise(const FVector& Location, float NoiseRadiusCm)
{
	if (NoiseRadiusCm <= 0.f)
	{
		return;
	}
	UAISense_Hearing::ReportNoiseEvent(
		this,
		Location,
		1.0f,
		ShooterActor.IsValid() ? ShooterActor.Get() : this,
		NoiseRadiusCm,
		TEXT("ArrowImpact"));
}

bool AArrowProjectile::TryRetrieve(AActor* Retriever)
{
	if (!CanBeRetrieved() || !Retriever)
	{
		return false;
	}

	if (AArcheryCharacterBase* Char = Cast<AArcheryCharacterBase>(Retriever))
	{
		if (UBowComponent* Bow = Char->GetBowComponent())
		{
			Bow->AddArrows(1);
			bRetrievable = false;
			Destroy();
			return true;
		}
	}
	return false;
}
