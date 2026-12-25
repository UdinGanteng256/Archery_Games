// Copyright Epic Games, Inc. All Rights Reserved.

#include "ArcheryCharacterBase.h"
#include "BowComponent.h"
#include "NockFeelComponent.h"
#include "StealthKnifeComponent.h"
#include "Test1GameMode.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

AArcheryCharacterBase::AArcheryCharacterBase()
{
	PrimaryActorTick.bCanEverTick = true;

	BowComponent = CreateDefaultSubobject<UBowComponent>(TEXT("BowComponent"));
	KnifeComponent = CreateDefaultSubobject<UStealthKnifeComponent>(TEXT("KnifeComponent"));

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = BaseWalkSpeedCmS;
		MoveComp->GetNavAgentPropertiesRef().bCanCrouch = true;
	}
}

void AArcheryCharacterBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bBleedOutPending && !bIsDead)
	{
		BleedOutTimer -= DeltaTime;
		if (BleedOutTimer <= 0.f)
		{
			bBleedOutPending = false;
			HandleDeath(PendingDeathImpulse, PendingDeathBone, PendingKiller.Get());
		}
	}
}

EHitZone AArcheryCharacterBase::ResolveHitZone(const FHitResult& Hit) const
{
	// 1) Check bone name for skeletal rigs (UE Mannequin & custom rigs)
	const FString BoneStr = Hit.BoneName.ToString().ToLower();
	if (!BoneStr.IsEmpty() && BoneStr != TEXT("none"))
	{
		if (BoneStr.Contains(TEXT("head")) || BoneStr.Contains(TEXT("neck")))
		{
			return EHitZone::HeadNeck;
		}
		if (BoneStr.Contains(TEXT("spine_03")) || BoneStr.Contains(TEXT("spine_04")) || BoneStr.Contains(TEXT("spine_05")) || BoneStr.Contains(TEXT("chest")))
		{
			return EHitZone::VitalTorso;
		}
		if (BoneStr.Contains(TEXT("spine")) || BoneStr.Contains(TEXT("pelvis")) || BoneStr.Contains(TEXT("hip")))
		{
			return EHitZone::LowerTorso;
		}
		if (BoneStr.Contains(TEXT("upperarm_l")) || BoneStr.Contains(TEXT("lowerarm_l")) || BoneStr.Contains(TEXT("hand_l")) || BoneStr.Contains(TEXT("clavicle_l")))
		{
			return EHitZone::BowArm;
		}
		return EHitZone::Limb;
	}

	// 2) Check component tags for M1 greybox target dummies
	if (Hit.Component.IsValid())
	{
		if (Hit.Component->ComponentHasTag(TEXT("Zone_HeadNeck"))) return EHitZone::HeadNeck;
		if (Hit.Component->ComponentHasTag(TEXT("Zone_VitalTorso"))) return EHitZone::VitalTorso;
		if (Hit.Component->ComponentHasTag(TEXT("Zone_LowerTorso"))) return EHitZone::LowerTorso;
		if (Hit.Component->ComponentHasTag(TEXT("Zone_BowArm"))) return EHitZone::BowArm;
		if (Hit.Component->ComponentHasTag(TEXT("Zone_Limb"))) return EHitZone::Limb;
	}

	// 3) Fallback by capsule vertical fraction (for bare greybox capsules)
	if (const UCapsuleComponent* Cap = GetCapsuleComponent())
	{
		const float HalfH = Cap->GetScaledCapsuleHalfHeight();
		if (HalfH > KINDA_SMALL_NUMBER)
		{
			const float RelZ = (Hit.ImpactPoint.Z - (GetActorLocation().Z - HalfH)) / (2.f * HalfH);
			if (RelZ >= 0.80f) return EHitZone::HeadNeck;
			if (RelZ >= 0.56f) return EHitZone::VitalTorso;
			if (RelZ >= 0.38f) return EHitZone::LowerTorso;
			return EHitZone::Limb;
		}
	}

	return EHitZone::LowerTorso;
}

FArrowHitResultData AArcheryCharacterBase::ReceiveArrowHit(
	const FHitResult& Hit,
	const FVector& ShotDirection,
	float DrawEnergy,
	float AngleOffNormalDeg,
	bool bArmorSurface,
	AActor* Attacker)
{
	FArrowHitResultData Data;
	Data.HitZone = ResolveHitZone(Hit);
	Data.DrawEnergy = DrawEnergy;
	Data.HitLocation = Hit.ImpactPoint;
	Data.ShotDirection = ShotDirection;
	Data.BoneName = Hit.BoneName;

	if (bIsDead)
	{
		return Data;
	}

	if (Attacker && Attacker->ActorHasTag(TEXT("Player")))
	{
		if (ATest1GameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ATest1GameMode>() : nullptr)
		{
			GM->RecordShotHit();
		}
	}

	// PM_ArmorLeather rule: low draw (<0.40) OR steep glancing angle (>60 deg off normal) downgrades VitalTorso -> LowerTorso
	if (bArmorSurface && Data.HitZone == EHitZone::VitalTorso &&
		(DrawEnergy < ArmorMinEnergyToPenetrate || AngleOffNormalDeg > ArmorGlanceAngleDeg))
	{
		Data.HitZone = EHitZone::LowerTorso;
		Data.bArmorAttenuated = true;
	}

	switch (Data.HitZone)
	{
	case EHitZone::HeadNeck:
		Data.bCausedKill = true;
		HandleDeath(ShotDirection, Hit.BoneName, Attacker);
		break;

	case EHitZone::VitalTorso:
		if (bIsWounded || VitalBleedOutDelaySec <= 0.05f)
		{
			Data.bCausedKill = true;
			HandleDeath(ShotDirection, Hit.BoneName, Attacker);
		}
		else
		{
			// Short visceral bleed-out stagger (<1.5s) before collapse
			Data.bCausedWound = true;
			Data.bCausedKill = true;
			bIsWounded = true;
			bBleedOutPending = true;
			BleedOutTimer = FMath::Clamp(VitalBleedOutDelaySec, 0.2f, 1.45f);
			PendingDeathImpulse = ShotDirection;
			PendingDeathBone = Hit.BoneName;
			PendingKiller = Attacker;
			if (BowComponent) BowComponent->CancelDraw();
			UpdateMovementSpeed();
			OnWoundedChangedBP(true);
		}
		break;

	case EHitZone::LowerTorso:
		if (bIsWounded)
		{
			Data.bCausedKill = true;
			HandleDeath(ShotDirection, Hit.BoneName, Attacker);
		}
		else
		{
			Data.bCausedWound = true;
			bIsWounded = true;
			bLegWounded = true;
			if (BowComponent) BowComponent->CancelDraw();
			UpdateMovementSpeed();
			OnWoundedChangedBP(true);
		}
		break;

	case EHitZone::BowArm:
		if (BowComponent && BowComponent->IsDrawing())
		{
			BowComponent->CancelDraw();
			Data.bInterruptedDraw = true;
		}
		if (bIsWounded)
		{
			Data.bCausedKill = true;
			HandleDeath(ShotDirection, Hit.BoneName, Attacker);
		}
		else
		{
			Data.bCausedWound = true;
			bIsWounded = true;
			if (BowComponent) BowComponent->SetDrawSpeedMultiplier(0.72f);
			OnWoundedChangedBP(true);
		}
		break;

	case EHitZone::Limb:
		if (bIsWounded)
		{
			Data.bCausedKill = true;
			HandleDeath(ShotDirection, Hit.BoneName, Attacker);
		}
		else
		{
			Data.bCausedWound = true;
			bIsWounded = true;
			bLegWounded = true;
			UpdateMovementSpeed();
			OnWoundedChangedBP(true);
		}
		break;
	}

	if (Data.bCausedWound) OnWound.Broadcast();
	if (Attacker && (Data.HitZone == EHitZone::HeadNeck || Data.HitZone == EHitZone::VitalTorso))
	{
		if (auto* Feel = Attacker->FindComponentByClass<UNockFeelComponent>())
			Feel->TriggerFeedback(ENockTier::Large, Hit.ImpactPoint, TEXT("VITAL HIT"));
	}
	OnHitReactionBP(Data);
	return Data;
}

bool AArcheryCharacterBase::ReceiveKnifeHit(bool bSilentRearTakedown, AActor* Attacker)
{
	if (bIsDead)
	{
		return false;
	}

	// Rear silent takedown OR hit on already-wounded/unaware target kills in 1 strike
	if (bSilentRearTakedown || bIsWounded || IsUnawareForStealth())
	{
		HandleDeath(Attacker ? Attacker->GetActorForwardVector() : -GetActorForwardVector(), NAME_None, Attacker);
		return true;
	}

	// First CQB slash on alert healthy target wounds & interrupts draw
	bIsWounded = true;
	bLegWounded = true;
	if (BowComponent) BowComponent->CancelDraw();
	UpdateMovementSpeed();
	OnWoundedChangedBP(true);
	OnWound.Broadcast();
	return false;
}

void AArcheryCharacterBase::HandleDeath(const FVector& ImpulseDir, FName HitBone, AActor* Killer)
{
	if (bIsDead)
	{
		return;
	}

	bIsDead = true;
	bBleedOutPending = false;

	if (BowComponent)
	{
		BowComponent->CancelDraw();
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->DisableMovement();
	}

	// Enable simple ragdoll collapse if a simulated PhysicsAsset exists on SkeletalMesh
	if (USkeletalMeshComponent* SkelMesh = GetMesh())
	{
		if (SkelMesh->GetSkeletalMeshAsset() && SkelMesh->GetPhysicsAsset())
		{
			SkelMesh->SetCollisionProfileName(TEXT("Ragdoll"));
			SkelMesh->SetSimulatePhysics(true);
			SkelMesh->AddImpulseAtLocation(ImpulseDir.GetSafeNormal() * 4200.f, GetActorLocation(), HitBone);
		}
	}

	if (UCapsuleComponent* Cap = GetCapsuleComponent())
	{
		Cap->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	}

	OnCharacterDiedBP(ImpulseDir, HitBone);
}

void AArcheryCharacterBase::UpdateMovementSpeed()
{
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		const float WoundFactor = bLegWounded ? WoundedSpeedScale : 1.0f;
		MoveComp->MaxWalkSpeed = BaseWalkSpeedCmS * WoundFactor;
	}
}

int32 AArcheryCharacterBase::TakeScavengeableArrows()
{
	const int32 Taken = ScavengeableArrows;
	ScavengeableArrows = 0;
	return Taken;
}
