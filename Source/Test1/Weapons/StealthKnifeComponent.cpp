// Copyright Epic Games, Inc. All Rights Reserved.

#include "StealthKnifeComponent.h"
#include "ArcheryCharacterBase.h"
#include "BowComponent.h"
#include "Test1GameMode.h"
#include "Test1.h"
#include "Engine/World.h"
#include "Perception/AISense_Hearing.h"

UStealthKnifeComponent::UStealthKnifeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UStealthKnifeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	CooldownRemaining = FMath::Max(0.f, CooldownRemaining - DeltaTime);
	const float T = 1.f - CooldownRemaining / FMath::Max(.01f, KnifeParams.AttackCooldownSec);
	const float Return = FMath::Clamp((T - .28f) / .72f, 0.f, 1.f);
	SwingAlpha = T < .28f ? FMath::InterpEaseInOut(0.f, 1.f, T / .28f, 2.f)
		: FMath::Square(1.f - Return) * (1.f - 1.32f * Return);
}

bool UStealthKnifeComponent::TryKnifeAction(const FVector& Origin, const FVector& ForwardDir)
{
	if (CooldownRemaining > 0.f || !GetWorld())
	{
		return false;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return false;
	}

	CooldownRemaining = KnifeParams.AttackCooldownSec;
	SwingAlpha = 0.f;
	bLastStrikeStealth = false;

	AActor* Candidate = SweepTarget(Origin, ForwardDir);
	if (!Candidate)
	{
		UAISense_Hearing::ReportNoiseEvent(
			this,
			Origin,
			0.3f,
			Owner,
			KnifeParams.NoiseRadiusCm * 0.5f,
			TEXT("KnifeSlash"));
		return false;
	}

	AArcheryCharacterBase* Target = Cast<AArcheryCharacterBase>(Candidate);
	if (!Target || Target->IsDead())
	{
		return false;
	}

	const bool bIsStealthTakedown = IsStealthTarget(Target);
	bLastStrikeStealth = bIsStealthTakedown;

	bool bKilled = false;
	if (bIsStealthTakedown)
	{
		bKilled = Target->ReceiveKnifeHit(true, Owner);

		// Recover any arrows on the downed target silently
		if (bKilled)
		{
			if (AArcheryCharacterBase* AttackerChar = Cast<AArcheryCharacterBase>(Owner))
			{
				const int32 Recovered = Target->TakeScavengeableArrows();
				if (Recovered > 0 && AttackerChar->GetBowComponent())
				{
					AttackerChar->GetBowComponent()->AddArrows(Recovered);
				}
			}

			if (ATest1GameMode* GM = GetWorld()->GetAuthGameMode<ATest1GameMode>())
			{
				GM->RecordStealthTakedown();
			}
		}

		UAISense_Hearing::ReportNoiseEvent(
			this,
			Target->GetActorLocation(),
			0.25f,
			Owner,
			KnifeParams.StealthNoiseRadiusCm,
			TEXT("StealthTakedown"));
	}
	else
	{
		bKilled = Target->ReceiveKnifeHit(false, Owner);
		UAISense_Hearing::ReportNoiseEvent(
			this,
			Target->GetActorLocation(),
			0.75f,
			Owner,
			KnifeParams.NoiseRadiusCm,
			TEXT("KnifeSlash"));
	}

	UE_LOG(LogNock, Log, TEXT("Knife strike on %s stealth=%d killed=%d"),
		*Target->GetName(), bIsStealthTakedown ? 1 : 0, bKilled ? 1 : 0);

	OnKnifeStrike.Broadcast(Target, bIsStealthTakedown, bKilled);
	return true;
}

AActor* UStealthKnifeComponent::SweepTarget(const FVector& Origin, const FVector& Direction) const
{
	FHitResult Hit;
	GetWorld()->SweepSingleByChannel(Hit, Origin, Origin + Direction.GetSafeNormal() * KnifeParams.ReachCm,
		FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(28.f),
		FCollisionQueryParams(SCENE_QUERY_STAT(StealthKnifeSweep), false, GetOwner()));
	return Hit.GetActor();
}

bool UStealthKnifeComponent::IsStealthTarget(const AActor* Candidate) const
{
	const auto* Target = Cast<AArcheryCharacterBase>(Candidate);
	if (!Target || Target->IsDead() || !Target->IsUnawareForStealth()) return false;
	const FVector Toward = (Target->GetActorLocation() - GetOwner()->GetActorLocation()).GetSafeNormal2D();
	return FVector::DotProduct(Target->GetActorForwardVector().GetSafeNormal2D(), Toward) >= KnifeParams.StealthBackDotThreshold;
}

bool UStealthKnifeComponent::CanTakedown(const FVector& Origin, const FVector& Direction) const
{
	return CanAttack() && IsStealthTarget(SweepTarget(Origin, Direction));
}
