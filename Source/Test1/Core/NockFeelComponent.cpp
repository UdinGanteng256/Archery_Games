#include "NockFeelComponent.h"
#include "GameFramework/WorldSettings.h"
#include "Engine/World.h"

UNockFeelComponent::UNockFeelComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bTickEvenWhenPaused = true;
}

void UNockFeelComponent::Stop(double Now, float Speed, double Duration)
{
	auto* Settings = GetWorld()->GetWorldSettings();
	if (!Deadline)
	{
		Previous = Settings->TimeDilation;
		SpeedLimit = Previous;
	}
	SpeedLimit = FMath::Min(Speed, SpeedLimit);
	Deadline = FMath::Max(Deadline, Now + Duration);
	Settings->SetTimeDilation(SpeedLimit);
}

void UNockFeelComponent::TriggerFeedback(ENockTier Tier, const FVector& Position, FName Cue)
{
	const double Now = FPlatformTime::Seconds();
	Advance(Now);
	const bool Large = Tier == ENockTier::Large;
	const bool Medium = Tier == ENockTier::Medium;
	const bool Hover = Cue == TEXT("Hover");
	Trauma = FMath::Min(1.f, Trauma + (Large ? .78f : Medium ? .34f : Hover ? 0.f : .08f));
	if (Large)
	{
		Stop(Now, .05f, .10);
		if (Now - LastPulse >= .36) LastPulse = Now;
	}
	else if (Medium && Cue == TEXT("RICOCHET") && FVector::DistSquared(Position, GetOwner()->GetActorLocation()) < FMath::Square(450.))
	{
		Stop(Now, .15f, .045);
	}
	if (Cue == TEXT("RELEASE") || Cue == TEXT("DRY DROP"))
	{
		Released = Now;
		KickScale = Medium ? 1.f : .24f;
	}
	if (!Hover && Cue != TEXT("Step") && Cue != TEXT("RELEASE") && Cue != TEXT("DRY DROP")) OnCue.Broadcast(Cue);
}

void UNockFeelComponent::Advance(double Now)
{
	if (Deadline && Now >= Deadline)
	{
		GetWorld()->GetWorldSettings()->SetTimeDilation(Previous);
		Deadline = 0;
	}
	Trauma = FMath::Max(0.f, Trauma - 1.8f * float(Now - LastUpdate));
	LastUpdate = Now;
	const auto* Pref = GetDefault<UNockPreferences>();
	const float A = FMath::Square(Trauma) * FMath::Clamp(Pref->ShakeStrength, 0.f, 1.f);
	const double T = Now * 23.;
	Shake = FRotator(A * (FMath::Sin(T) + .4 * FMath::Sin(T*2.13)),
		A * (.7 * FMath::Cos(T*.83) + .3 * FMath::Sin(T*1.7)),
		Pref->bReduceCameraMotion ? 0. : A * FMath::Sin(T*.64));
	const float Age = float(Now - Released);
	const float U = FMath::Clamp(Age / .34f, 0.f, 1.f);
	Kick = KickScale * FMath::Square(1.f - U) * (1.f - 2.f * U);
	Ring = U < 1.f ? KickScale * FMath::Sin(Age * 93.f) * FMath::Exp(-12.f * Age) : 0.f;
	const float P = FMath::Clamp(float(Now - LastPulse) / .36f, 0.f, 1.f);
	Pulse = Pref->bReduceFlashing ? (P < 1.f ? .16f : 0.f) : .45f * FMath::Square(1.f - P);
}

void UNockFeelComponent::TickComponent(float Dt, ELevelTick Tick, FActorComponentTickFunction* Fn)
{
	Super::TickComponent(Dt, Tick, Fn);
	Advance(FPlatformTime::Seconds());
}

void UNockFeelComponent::ResetEffects()
{
	if (Deadline && GetWorld()) GetWorld()->GetWorldSettings()->SetTimeDilation(Previous);
	LastPulse = Released = -10;
	Deadline = LastUpdate = 0;
	Trauma = Kick = KickScale = Ring = Pulse = 0;
	Shake = FRotator::ZeroRotator;
}

void UNockFeelComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	ResetEffects();
	Super::EndPlay(Reason);
}
