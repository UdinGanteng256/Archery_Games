// Copyright Epic Games, Inc. All Rights Reserved.

#include "ArcherCharacter.h"
#include "ArcherAIController.h"
#include "BowComponent.h"
#include "Test1GameMode.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/World.h"

AArcherCharacter::AArcherCharacter()
{
	AIControllerClass = AArcherAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	Tags.Add(TEXT("AIArcher"));

	BaseWalkSpeedCmS = 310.f;
	ScavengeableArrows = 3;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Body(TEXT("/Game/Environment/Ravine/SM_NockRanger/StaticMeshes/SM_NockRanger.SM_NockRanger"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Boot(TEXT("/Game/Environment/Ravine/SM_NockBoot/StaticMeshes/SM_NockBoot.SM_NockBoot"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sleeve(TEXT("/Game/Environment/Ravine/SM_NockSleeve/StaticMeshes/SM_NockSleeve.SM_NockSleeve"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Bow(TEXT("/Game/Weapons/SM_Forma_RecurveBow/StaticMeshes/SM_Forma_RecurveBow.SM_Forma_RecurveBow"));
	auto Dress = [this](FName Name,UStaticMesh* Asset,FVector Offset)
	{
		auto* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(GetRootComponent());
		Part->SetRelativeLocation(Offset);
		Part->SetStaticMesh(Asset);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Part;
	};
	Ranger = Dress(TEXT("Ranger"),Body.Object,FVector::ZeroVector);
	LeftBoot = Dress(TEXT("LeftBoot"),Boot.Object,FVector(0,-11,-8));
	RightBoot = Dress(TEXT("RightBoot"),Boot.Object,FVector(0,11,-8));
	LeftSleeve = Dress(TEXT("LeftSleeve"),Sleeve.Object,FVector(0,-21,40));
	RightSleeve = Dress(TEXT("RightSleeve"),Sleeve.Object,FVector(0,21,40));
	Recurve = Dress(TEXT("Recurve"),Bow.Object,FVector(46,-18,36));
	Recurve->SetRelativeRotation(FRotator(0,180,16));
	RightSleeve->SetRelativeRotation(FRotator(-65,0,0));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylAsset(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeAsset(TEXT("/Engine/BasicShapes/Cone.Cone"));

	auto SetupPart = [this](UStaticMeshComponent* Comp, const FVector& Loc, const FVector& Scale, const FRotator& Rot, const TCHAR* ZoneTag, const TCHAR* SurfaceTag)
	{
		Comp->SetupAttachment(GetRootComponent());
		Comp->SetVisibility(false);
		Comp->SetRelativeLocation(Loc);
		Comp->SetRelativeScale3D(Scale);
		Comp->SetRelativeRotation(Rot);
		Comp->ComponentTags.Add(ZoneTag);
		Comp->ComponentTags.Add(SurfaceTag);
		Comp->SetCollisionResponseToAllChannels(ECR_Ignore);
		Comp->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	};

	GreyboxHead = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GreyboxHead"));
	SetupPart(GreyboxHead, FVector(0.f, 0.f, 68.f), FVector(0.24f, 0.22f, 0.27f), FRotator::ZeroRotator, TEXT("Zone_HeadNeck"), TEXT("PM_Flesh"));

	GreyboxHood = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GreyboxHood"));
	SetupPart(GreyboxHood, FVector(-4.f, 0.f, 74.f), FVector(0.32f, 0.30f, 0.32f), FRotator(-14.f, 0.f, 0.f), TEXT("Zone_HeadNeck"), TEXT("PM_ArmorLeather"));

	GreyboxChest = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GreyboxChest"));
	SetupPart(GreyboxChest, FVector(0.f, 0.f, 30.f), FVector(0.26f, 0.44f, 0.48f), FRotator::ZeroRotator, TEXT("Zone_VitalTorso"), TEXT("PM_ArmorLeather"));

	GreyboxPelvis = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GreyboxPelvis"));
	SetupPart(GreyboxPelvis, FVector(0.f, 0.f, -4.f), FVector(0.24f, 0.38f, 0.24f), FRotator::ZeroRotator, TEXT("Zone_LowerTorso"), TEXT("PM_Flesh"));

	GreyboxLeftLeg = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GreyboxLeftLeg"));
	SetupPart(GreyboxLeftLeg, FVector(0.f, -12.f, -48.f), FVector(0.15f, 0.15f, 0.72f), FRotator::ZeroRotator, TEXT("Zone_Limb"), TEXT("PM_Flesh"));

	GreyboxRightLeg = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GreyboxRightLeg"));
	SetupPart(GreyboxRightLeg, FVector(0.f, 12.f, -48.f), FVector(0.15f, 0.15f, 0.72f), FRotator::ZeroRotator, TEXT("Zone_Limb"), TEXT("PM_Flesh"));

	GreyboxBowArm = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GreyboxBowArm"));
	SetupPart(GreyboxBowArm, FVector(22.f, -22.f, 38.f), FVector(0.46f, 0.13f, 0.13f), FRotator(0.f, 12.f, 0.f), TEXT("Zone_BowArm"), TEXT("PM_Flesh"));

	GreyboxBowMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GreyboxBowMesh"));
	SetupPart(GreyboxBowMesh, FVector(46.f, -18.f, 40.f), FVector(0.045f, 0.045f, 1.25f), FRotator(0.f, 0.f, -16.f), TEXT("Zone_BowArm"), TEXT("PM_Wood"));

	GreyboxQuiver = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GreyboxQuiver"));
	SetupPart(GreyboxQuiver, FVector(-18.f, 10.f, 32.f), FVector(0.11f, 0.11f, 0.52f), FRotator(12.f, 0.f, -22.f), TEXT("Zone_VitalTorso"), TEXT("PM_ArmorLeather"));

	if (SphereAsset.Succeeded()) GreyboxHead->SetStaticMesh(SphereAsset.Object);
	if (ConeAsset.Succeeded()) GreyboxHood->SetStaticMesh(ConeAsset.Object);
	if (CubeAsset.Succeeded())
	{
		GreyboxChest->SetStaticMesh(CubeAsset.Object);
		GreyboxPelvis->SetStaticMesh(CubeAsset.Object);
		GreyboxBowArm->SetStaticMesh(CubeAsset.Object);
	}
	if (CylAsset.Succeeded())
	{
		GreyboxLeftLeg->SetStaticMesh(CylAsset.Object);
		GreyboxRightLeg->SetStaticMesh(CylAsset.Object);
		GreyboxBowMesh->SetStaticMesh(CylAsset.Object);
		GreyboxQuiver->SetStaticMesh(CylAsset.Object);
	}
}

void AArcherCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Enforce upright orientation so mis-rotated map actors can never hover upside down.
	SetActorRotation(FRotator(0.f, GetActorRotation().Yaw, 0.f));

	// Keep tagged visibility collision intact for localized arrow hits.
	const bool bSkinned = GetMesh() && GetMesh()->GetSkeletalMeshAsset();
	for (auto* Part : { Ranger.Get(), LeftBoot.Get(), RightBoot.Get(), LeftSleeve.Get(), RightSleeve.Get(), Recurve.Get() })
	{
		Part->SetVisibility(!bSkinned);
	}
	{
		for (UStaticMeshComponent* Part : { GreyboxHead, GreyboxHood, GreyboxChest, GreyboxPelvis, GreyboxLeftLeg, GreyboxRightLeg, GreyboxBowArm, GreyboxBowMesh, GreyboxQuiver })
		{
			if (Part)
			{
				Part->SetVisibility(false);
				if (bSkinned) Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
		}
	}

	if (ATest1GameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ATest1GameMode>() : nullptr)
	{
		GM->RegisterArcher(this);
	}
}

void AArcherCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bIsDead || (GetMesh() && GetMesh()->GetSkeletalMeshAsset()))
	{
		return;
	}

	// Procedural leg stride + limp asymmetry when wounded
	const float Speed2D = GetVelocity().Size2D();
	if (Speed2D > 20.f)
	{
		StridePhase += DeltaTime * (Speed2D / 42.f);
		const float SwingL = FMath::Sin(StridePhase) * (bLegWounded ? 12.f : 24.f);
		const float SwingR = -FMath::Sin(StridePhase) * 24.f;
		GreyboxLeftLeg->SetRelativeRotation(FRotator(SwingL, 0.f, 0.f));
		GreyboxRightLeg->SetRelativeRotation(FRotator(SwingR, 0.f, 0.f));
	}
	else
	{
		GreyboxLeftLeg->SetRelativeRotation(FMath::RInterpTo(GreyboxLeftLeg->GetRelativeRotation(), FRotator::ZeroRotator, DeltaTime, 8.f));
		GreyboxRightLeg->SetRelativeRotation(FMath::RInterpTo(GreyboxRightLeg->GetRelativeRotation(), FRotator::ZeroRotator, DeltaTime, 8.f));
	}

	LeftBoot->SetRelativeRotation(GreyboxLeftLeg->GetRelativeRotation());
	RightBoot->SetRelativeRotation(GreyboxRightLeg->GetRelativeRotation());

	// Telegraph enemy bow draw clearly in silhouette
	const float DrawAlpha = BowComponent ? BowComponent->GetDrawAlpha() : 0.f;
	const float BowPitch = FMath::Lerp(-14.f, 6.f, DrawAlpha);
	const float BowRoll = FMath::Lerp(-16.f, -28.f, DrawAlpha);
	GreyboxBowArm->SetRelativeLocation(FVector(FMath::Lerp(22.f, 34.f, DrawAlpha), FMath::Lerp(-22.f, -12.f, DrawAlpha), FMath::Lerp(34.f, 44.f, DrawAlpha)));
	GreyboxBowMesh->SetRelativeLocation(FVector(FMath::Lerp(46.f, 56.f, DrawAlpha), FMath::Lerp(-18.f, -8.f, DrawAlpha), FMath::Lerp(36.f, 46.f, DrawAlpha)));
	GreyboxBowMesh->SetRelativeRotation(FRotator(BowPitch, 0.f, BowRoll));
	const FVector Grip = GreyboxBowMesh->GetRelativeLocation();
	Recurve->SetRelativeLocationAndRotation(Grip, GreyboxBowMesh->GetRelativeRotation().Quaternion() * FRotator(0,180,0).Quaternion());
	auto Reach = [](UStaticMeshComponent* Arm, const FVector& Hand)
	{
		const FVector Span = Hand - Arm->GetRelativeLocation();
		Arm->SetRelativeRotation(Span.Rotation());
		Arm->SetRelativeScale3D(FVector(Span.Length()/49.,1,1));
	};
	Reach(LeftSleeve,Grip);
	Reach(RightSleeve,FMath::Lerp(FVector(22,21,-4), FVector(13,1,58),DrawAlpha));
}

bool AArcherCharacter::IsUnawareForStealth() const
{
	return !bIsDead && (AIState == EArcherAIState::Patrol || AIState == EArcherAIState::Investigate);
}

void AArcherCharacter::SetAIState(EArcherAIState NewState)
{
	AIState = NewState;
}

void AArcherCharacter::HandleDeath(const FVector& ImpulseDir, FName HitBone, AActor* Killer)
{
	Super::HandleDeath(ImpulseDir, HitBone, Killer);

	AIState = EArcherAIState::Dead;

	if (!GetMesh() || !GetMesh()->GetSkeletalMeshAsset())
	{
		SetActorRotation(FRotator(-82.f, GetActorRotation().Yaw, 0.f));
		AddActorWorldOffset(FVector(0.f, 0.f, -62.f));
	}

	if (ATest1GameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ATest1GameMode>() : nullptr)
	{
		GM->NotifyArcherDied(this);
	}
}
