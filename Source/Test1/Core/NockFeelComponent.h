#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "NockFeelComponent.generated.h"

UCLASS(Config=GameUserSettings)
class UNockPreferences : public UObject
{
	GENERATED_BODY()
public:
	UPROPERTY(Config) float ShakeStrength = 1.f;
	UPROPERTY(Config) bool bReduceFlashing = false;
	UPROPERTY(Config) bool bReduceCameraMotion = false;
	UPROPERTY(Config) float MouseSensitivity = 1.15f;
};

enum class ENockTier : uint8 { Small, Medium, Large };

UCLASS()
class TEST1_API UNockFeelComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UNockFeelComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick Tick, FActorComponentTickFunction* Fn) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	DECLARE_MULTICAST_DELEGATE_OneParam(FCue, FName);
	FCue OnCue;
	void TriggerFeedback(ENockTier Tier, const FVector& Position, FName Cue);
	void Stop(double Now, float Speed, double Duration);
	void Advance(double Now);
	void ResetEffects();
	float GetTrauma() const { return Trauma; }
	FRotator Shake = FRotator::ZeroRotator;
	float Pulse = 0.f;
	float Kick = 0.f;
	float Ring = 0.f;
private:
	double Deadline = 0, LastUpdate = 0, LastPulse = -10, Released = -10;
	float Previous = 0, SpeedLimit = 0, Trauma = 0, KickScale = 0;
};
