// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ArcheryCharacterBase.h"
#include "InputActionValue.h"
#include "NockSpring.h"
#include "PlayerArcheryCharacter.generated.h"

class USceneComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UInputMappingContext;
class UInputAction;
class AArrowProjectile;
class UNockFeelComponent;
class UProceduralMeshComponent;

enum class ENockPrompt : uint8 { None, Retrieve, Takedown };

struct FNockPose
{
	bool bCrouch = false, bSprint = false, bConcealed = false, bKnife = false;
	ENockPrompt Prompt = ENockPrompt::None;
	bool operator==(const FNockPose&) const = default;
};

/**
 * First-person full-body player character with sternum Chest Cam
 * and decoupled deadzone free-aim (Unrecord / Bodycam style).
 */
UCLASS(Blueprintable)
class TEST1_API APlayerArcheryCharacter : public AArcheryCharacterBase
{
	GENERATED_BODY()

public:
	APlayerArcheryCharacter();
	void InterruptInput();
	virtual void Landed(const FHitResult& Hit) override;
	FVector MuzzleLoc() const;
	FVector AimPoint(double Distance) const { return MuzzleLoc() + WorldAimRotation.Vector() * Distance; }
	const FNockPose& GetPose() const { return Pose; }
	FSimpleMulticastDelegate OnPoseChanged;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UNockFeelComponent> Feel;
	void RefreshPose();
	virtual void OnStartCrouch(float Adjust, float Scaled) override;
	virtual void OnEndCrouch(float Adjust, float Scaled) override;

	virtual void Tick(float DeltaTime) override;
	virtual void PawnClientRestart() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintPure, Category = "ChestCam")
	FRotator GetUpperTorsoAimRotation() const { return WorldAimRotation; }

	UFUNCTION(BlueprintPure, Category = "ChestCam")
	FVector2D GetFreeAimOffsetDeg() const { return FVector2D(AimOffsetYaw, AimOffsetPitch); }

	UFUNCTION(BlueprintPure, Category = "ChestCam")
	float GetWeaponModeAlpha() const { return WeaponMode == EWeaponMode::Knife ? 1.f : 0.f; }

	UFUNCTION(BlueprintPure, Category = "ChestCam")
	float GetWoundVignetteAlpha() const { return WoundVignetteAlpha; }

	UFUNCTION(BlueprintPure, Category = "ChestCam")
	bool IsInConcealment() const { return bIsInConcealment; }

	UFUNCTION(BlueprintCallable, Category = "Stealth")
	void SetInConcealment(bool bConcealed) { bIsInConcealment = bConcealed; RefreshPose(); }

	// Enhanced Input assets (assigned in BP_PlayerArcher or defaults)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_Move;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_Look;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_Crouch;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_Sprint;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_Draw;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_CancelDraw;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_Interact;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_Knife;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> IA_BreathHold;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void HandleDeath(const FVector& ImpulseDir, FName HitBone, AActor* Killer) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USceneComponent> ChestCamMount;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> ChestCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapons")
	TObjectPtr<USceneComponent> AimPivot;

	// Keep the old component names for serialized Blueprint overrides.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GreyboxRig")
	TObjectPtr<USceneComponent> BowRigRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GreyboxRig")
	TObjectPtr<UStaticMeshComponent> BowRiserMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GreyboxRig")
	TObjectPtr<UStaticMeshComponent> BowUpperLimbMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GreyboxRig")
	TObjectPtr<UStaticMeshComponent> BowLowerLimbMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GreyboxRig")
	TObjectPtr<UStaticMeshComponent> NockedArrowMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GreyboxRig")
	TObjectPtr<UStaticMeshComponent> KnifeBladeMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HeroRig")
	TObjectPtr<UStaticMeshComponent> HeroBowMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "HeroRig")
	TObjectPtr<UStaticMeshComponent> HeroKnifeMesh;

	// Chest cam aim tuning: camera tracks 1:1 immediately; weapon sway carries subtle inertia.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChestCam")
	float DeadzoneYawDeg = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChestCam")
	float DeadzonePitchDeg = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChestCam")
	float MaxPitchDeg = 72.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChestCam")
	float LookSensitivity = 1.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChestCam")
	float BodyFollowInterpSpeed = 24.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChestCam")
	float WalkCenteringSpeed = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ChestCam")
	float BowCantDeg = 24.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float SprintSpeedCmS = 540.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float CrouchSpeedCmS = 190.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	float RetrieveRangeCm = 240.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
	bool bShowGymDebug = false;

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BowHand;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BowBracer;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> KnifeHand;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> KnifeBracer;

	friend struct FNockGymCheck;
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> BowString;
	UPROPERTY() TObjectPtr<UMaterialInterface> HideString;
	UPROPERTY() TObjectPtr<UMaterialInterface> Lens;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> LensMID;
	void UpdateString(const FVector& Nock);
	void UpdateLens(float Dt);
	void OnMoveStop();
	void ConsumeBufferedDraw();
	void UpdateContext();
	AActor* FindRetrievable() const;
	UFUNCTION() void Shot(AArrowProjectile* Arrow, float Energy);
	UFUNCTION() void Impact(AArrowProjectile* Arrow, const FHitResult& Hit, EPhysicalSurface Surface);
	UFUNCTION() void Dropped();
	UFUNCTION() void Strike(AActor* Target, bool bSilent, bool bKilled);
	void Wounded();
	FTimerHandle ContextTimer;
	FNockPose Pose;
	ENockPrompt Prompt = ENockPrompt::None;
	double DrawDeadline = 0;
	FNockSpring YawFollow, CenterYaw, CenterPitch, Height, Tuck;
	float MountHeight = 40, TuckAmount = 0;
	// Enhanced Input handlers
	void OnMoveInput(const FInputActionValue& Value);
	void OnLookInput(const FInputActionValue& Value);
	void OnCrouchToggle();
	void OnSprintStart();
	void OnSprintStop();
	void OnDrawStart();
	void OnDrawRelease();
	void OnCancelDraw();
	void OnInteract();
	void OnKnifeAction();
	void OnBreathHoldStart();
	void OnBreathHoldStop();

	// Fallback direct axis/key handlers when Enhanced Input assets are unset
	void FallbackTurn(float Value);
	void FallbackLookUp(float Value);
	void FallbackRestart();
	void PauseMenu();

	void ApplyFreeAimDelta(float DeltaYaw, float DeltaPitch);
	void UpdateChestCamAndRig(float DeltaTime);
	void UpdateFallbackLocomotion(float DeltaTime);

	// Free-aim state
	float BodyYaw = 0.f;
	float CamPitch = 0.f;
	float AimOffsetYaw = 0.f;
	float AimOffsetPitch = 0.f;
	FRotator WorldAimRotation = FRotator::ZeroRotator;

	// Biometrics & motion
	float BreathClock = 0.f;
	float StepBobClock = 0.f;
	float SprintStamina = 1.f;
	float WoundVignetteAlpha = 0.f;
	float LastFootstepNoiseSec = 0.f;
	bool bIsSprinting = false;
	bool bIsInConcealment = false;

	FVector2D CachedMoveInput = FVector2D::ZeroVector;
	EWeaponMode WeaponMode = EWeaponMode::Bow;
};
