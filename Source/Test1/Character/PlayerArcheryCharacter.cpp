// Copyright Epic Games, Inc. All Rights Reserved.

#include "PlayerArcheryCharacter.h"
#include "BowComponent.h"
#include "StealthKnifeComponent.h"
#include "ArrowProjectile.h"
#include "ArcheryDataAssets.h"
#include "Test1GameMode.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputCoreTypes.h"
#include "UObject/ConstructorHelpers.h"
#include "Perception/AISense_Hearing.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "NockFeelComponent.h"
#include "NockHUD.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/AmbientSound.h"

namespace
{
	USoundBase* GetNockSound(const TCHAR* Path)
	{
		return LoadObject<USoundBase>(nullptr, Path);
	}
}

static TAutoConsoleVariable<int32> CVarWeighty(TEXT("nock.Weighty"), 0, TEXT("1 for slower follow and centering"));

APlayerArcheryCharacter::APlayerArcheryCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	Tags.Add(TEXT("Player"));

	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	// Chest cam mount at upper sternum (~22cm below eyes) slightly forward of harness
	ChestCamMount = CreateDefaultSubobject<USceneComponent>(TEXT("ChestCamMount"));
	ChestCamMount->SetupAttachment(GetRootComponent());
	ChestCamMount->SetRelativeLocation(FVector(16.f, 0.f, 40.f));

	ChestCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ChestCamera"));
	ChestCamera->SetupAttachment(ChestCamMount);
	ChestCamera->SetFieldOfView(100.f);
	ChestCamera->bUsePawnControlRotation = false;

	AimPivot = CreateDefaultSubobject<USceneComponent>(TEXT("AimPivot"));
	AimPivot->SetupAttachment(ChestCamMount);

	BowRigRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BowRigRoot"));
	BowRigRoot->SetupAttachment(AimPivot);
	BowRigRoot->SetRelativeLocation(FVector(36.f, -14.f, -8.f));
	BowRigRoot->SetRelativeRotation(FRotator(0.f, 0.f, -BowCantDeg));

	BowRiserMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BowRiserMesh"));
	BowRiserMesh->SetupAttachment(BowRigRoot);
	BowRiserMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BowRiserMesh->SetCastShadow(false);

	BowUpperLimbMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BowUpperLimbMesh"));
	BowUpperLimbMesh->SetupAttachment(BowRigRoot);
	BowUpperLimbMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BowUpperLimbMesh->SetCastShadow(false);

	BowLowerLimbMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BowLowerLimbMesh"));
	BowLowerLimbMesh->SetupAttachment(BowRigRoot);
	BowLowerLimbMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BowLowerLimbMesh->SetCastShadow(false);

	NockedArrowMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NockedArrowMesh"));
	NockedArrowMesh->SetupAttachment(BowRigRoot);
	NockedArrowMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	NockedArrowMesh->SetCastShadow(false);

	KnifeBladeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("KnifeBladeMesh"));
	KnifeBladeMesh->SetupAttachment(AimPivot);
	KnifeBladeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	KnifeBladeMesh->SetCastShadow(false);
	KnifeBladeMesh->SetVisibility(false);

	HeroBowMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeroBowMesh"));
	HeroBowMesh->SetupAttachment(BowRigRoot);
	HeroBowMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeroBowMesh->SetCastShadow(false);

	HeroKnifeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeroKnifeMesh"));
	HeroKnifeMesh->SetupAttachment(AimPivot);
	HeroKnifeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeroKnifeMesh->SetCastShadow(false);
	HeroKnifeMesh->SetVisibility(false);

	// Hand and cuff transforms are local to the weapon rig. They never drive aim.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Left(TEXT("/Game/Environment/Ravine/SM_NockDrawGlove/StaticMeshes/SM_NockDrawGlove.SM_NockDrawGlove"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Right(TEXT("/Game/Environment/Ravine/SM_NockKnifeGlove/StaticMeshes/SM_NockKnifeGlove.SM_NockKnifeGlove"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cuff(TEXT("/Game/Environment/Ravine/SM_NockBracer/StaticMeshes/SM_NockBracer.SM_NockBracer"));
	auto Attach = [this](FName Name, USceneComponent* Parent, UStaticMesh* Asset)
	{
		auto* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Parent);
		Part->SetStaticMesh(Asset);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->SetOnlyOwnerSee(true);
		return Part;
	};
	BowHand = Attach(TEXT("BowHand"), BowRigRoot, Left.Object);
	BowBracer = Attach(TEXT("BowBracer"), BowRigRoot, Cuff.Object);
	BowBracer->SetRelativeLocationAndRotation(FVector(-7,-1.5,-1), FVector(-40,-11,-16).Rotation());
	KnifeHand = Attach(TEXT("KnifeHand"), AimPivot, Right.Object);
	KnifeBracer = Attach(TEXT("KnifeBracer"), AimPivot, Cuff.Object);

	Feel = CreateDefaultSubobject<UNockFeelComponent>(TEXT("Feel"));
	BowString = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("LiveString"));
	BowString->SetupAttachment(BowRigRoot);
	BowString->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BowString->SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Bow(TEXT("/Game/Weapons/SM_Forma_RecurveBow/StaticMeshes/SM_Forma_RecurveBow.SM_Forma_RecurveBow"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Arrow(TEXT("/Game/Weapons/SM_Forma_WoodArrow/StaticMeshes/SM_Forma_WoodArrow.SM_Forma_WoodArrow"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Knife(TEXT("/Game/Weapons/SM_Forma_HuntingKnife/StaticMeshes/SM_Forma_HuntingKnife.SM_Forma_HuntingKnife"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mask(TEXT("/Game/Core/M_NockHideString.M_NockHideString"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Optics(TEXT("/Game/Core/M_NockLens.M_NockLens"));
	HeroBowMesh->SetStaticMesh(Bow.Object);
	HeroKnifeMesh->SetStaticMesh(Knife.Object);
	NockedArrowMesh->SetStaticMesh(Arrow.Object);
	HideString = Mask.Object;
	Lens = Optics.Object;

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = BaseWalkSpeedCmS;
		MoveComp->MaxWalkSpeedCrouched = CrouchSpeedCmS;
		MoveComp->BrakingDecelerationWalking = 1400.f;
		MoveComp->GroundFriction = 6.5f;
	}
}

void APlayerArcheryCharacter::BeginPlay()
{
	Super::BeginPlay();

	BodyYaw = GetActorRotation().Yaw;
	CamPitch = 0.f;

	if (BowComponent && BowComponent->BowConfig)
	{
		DeadzoneYawDeg = BowComponent->BowConfig->FreeAimDeadzoneYawDeg;
		DeadzonePitchDeg = BowComponent->BowConfig->FreeAimDeadzonePitchDeg;
		BowCantDeg = BowComponent->BowConfig->CantAngleDeg;
	}

	for (auto* Part : {BowRiserMesh.Get(), BowUpperLimbMesh.Get(), BowLowerLimbMesh.Get(), KnifeBladeMesh.Get()})
		Part->SetHiddenInGame(true);
	HeroBowMesh->SetCastShadow(false);
	HeroBowMesh->SetRelativeTransform(FTransform(FRotator(0, 180, 0)));
	HeroKnifeMesh->SetRelativeScale3D(FVector::OneVector);
	NockedArrowMesh->SetRelativeTransform(FTransform::Identity);
	const int32 StringSlot = HeroBowMesh->GetMaterialIndex(TEXT("hemp_string"));
	if (ensure(StringSlot != INDEX_NONE))
	{
		BowString->SetMaterial(0, HeroBowMesh->GetMaterial(StringSlot));
		HeroBowMesh->SetMaterial(StringSlot, HideString);
	}
	LensMID = UMaterialInstanceDynamic::Create(Lens, this);
	ChestCamera->AddOrUpdateBlendable(LensMID, 1.f);
	if (GetWorld())
	{
		TActorIterator<AAmbientSound> AmbIt(GetWorld());
		if (!AmbIt)
		{
			if (USoundBase* AmbSfx = GetNockSound(TEXT("/Game/Audio/SFX_RavineAmbience.SFX_RavineAmbience")))
			{
				UGameplayStatics::SpawnSound2D(this, AmbSfx, 0.34f);
			}
		}
	}
	AddTickPrerequisiteComponent(Feel);
	AddTickPrerequisiteComponent(BowComponent);
	BowComponent->OnArrowFired.AddDynamic(this, &ThisClass::Shot);
	BowComponent->OnDryDrop.AddDynamic(this, &ThisClass::Dropped);
	KnifeComponent->OnKnifeStrike.AddDynamic(this, &ThisClass::Strike);
	OnWound.AddUObject(this, &ThisClass::Wounded);
	GetWorldTimerManager().SetTimer(ContextTimer, this, &ThisClass::UpdateContext, .08f, true);
	UpdateChestCamAndRig(0);
	UpdateLens(0);
}

void APlayerArcheryCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (ULocalPlayer* LP = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Sub = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				if (DefaultMappingContext)
				{
					Sub->RemoveMappingContext(DefaultMappingContext);
					Sub->AddMappingContext(DefaultMappingContext, 0);
				}
			}
		}
	}
}

void APlayerArcheryCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// Enhanced Input bindings when assets are provided (preferred)
	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (IA_Move)
		{
			EIC->BindAction(IA_Move, ETriggerEvent::Triggered, this, &ThisClass::OnMoveInput);
			EIC->BindAction(IA_Move, ETriggerEvent::Completed, this, &ThisClass::OnMoveStop);
			EIC->BindAction(IA_Move, ETriggerEvent::Canceled, this, &ThisClass::OnMoveStop);
		}
		if (IA_Look) EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &APlayerArcheryCharacter::OnLookInput);
		if (IA_Crouch) EIC->BindAction(IA_Crouch, ETriggerEvent::Started, this, &APlayerArcheryCharacter::OnCrouchToggle);
		if (IA_Sprint)
		{
			EIC->BindAction(IA_Sprint, ETriggerEvent::Started, this, &APlayerArcheryCharacter::OnSprintStart);
			EIC->BindAction(IA_Sprint, ETriggerEvent::Completed, this, &APlayerArcheryCharacter::OnSprintStop);
			EIC->BindAction(IA_Sprint, ETriggerEvent::Canceled, this, &ThisClass::OnSprintStop);
		}
		if (IA_Draw)
		{
			EIC->BindAction(IA_Draw, ETriggerEvent::Started, this, &APlayerArcheryCharacter::OnDrawStart);
			EIC->BindAction(IA_Draw, ETriggerEvent::Completed, this, &APlayerArcheryCharacter::OnDrawRelease);
			EIC->BindAction(IA_Draw, ETriggerEvent::Canceled, this, &ThisClass::OnCancelDraw);
		}
		if (IA_CancelDraw) EIC->BindAction(IA_CancelDraw, ETriggerEvent::Started, this, &APlayerArcheryCharacter::OnCancelDraw);
		if (IA_Interact) EIC->BindAction(IA_Interact, ETriggerEvent::Started, this, &APlayerArcheryCharacter::OnInteract);
		if (IA_Knife) EIC->BindAction(IA_Knife, ETriggerEvent::Started, this, &APlayerArcheryCharacter::OnKnifeAction);
		if (IA_BreathHold)
		{
			EIC->BindAction(IA_BreathHold, ETriggerEvent::Started, this, &APlayerArcheryCharacter::OnBreathHoldStart);
			EIC->BindAction(IA_BreathHold, ETriggerEvent::Completed, this, &APlayerArcheryCharacter::OnBreathHoldStop);
			EIC->BindAction(IA_BreathHold, ETriggerEvent::Canceled, this, &ThisClass::OnBreathHoldStop);
		}
	}

	// Direct fallback bindings so L_Gym_ArcheryTest is immediately playable even on pure C++ Pawn
	if (!IA_Look)
	{
		PlayerInputComponent->BindAxisKey(EKeys::MouseX, this, &APlayerArcheryCharacter::FallbackTurn);
		PlayerInputComponent->BindAxisKey(EKeys::MouseY, this, &APlayerArcheryCharacter::FallbackLookUp);
	}
	if (!IA_Draw)
	{
		PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &APlayerArcheryCharacter::OnDrawStart);
		PlayerInputComponent->BindKey(EKeys::LeftMouseButton, IE_Released, this, &APlayerArcheryCharacter::OnDrawRelease);
	}
	if (!IA_CancelDraw)
	{
		PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &APlayerArcheryCharacter::OnCancelDraw);
	}
	if (!IA_Crouch)
	{
		PlayerInputComponent->BindKey(EKeys::C, IE_Pressed, this, &APlayerArcheryCharacter::OnCrouchToggle);
		PlayerInputComponent->BindKey(EKeys::LeftControl, IE_Pressed, this, &APlayerArcheryCharacter::OnCrouchToggle);
	}
	if (!IA_Sprint)
	{
		PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Pressed, this, &APlayerArcheryCharacter::OnSprintStart);
		PlayerInputComponent->BindKey(EKeys::LeftShift, IE_Released, this, &APlayerArcheryCharacter::OnSprintStop);
	}
	if (!IA_Interact)
	{
		PlayerInputComponent->BindKey(EKeys::E, IE_Pressed, this, &APlayerArcheryCharacter::OnInteract);
	}
	if (!IA_Knife)
	{
		PlayerInputComponent->BindKey(EKeys::F, IE_Pressed, this, &APlayerArcheryCharacter::OnKnifeAction);
		PlayerInputComponent->BindKey(EKeys::V, IE_Pressed, this, &APlayerArcheryCharacter::OnKnifeAction);
	}
	if (!IA_BreathHold)
	{
		PlayerInputComponent->BindKey(EKeys::Q, IE_Pressed, this, &APlayerArcheryCharacter::OnBreathHoldStart);
		PlayerInputComponent->BindKey(EKeys::Q, IE_Released, this, &APlayerArcheryCharacter::OnBreathHoldStop);
	}
	PlayerInputComponent->BindKey(EKeys::R, IE_Pressed, this, &ThisClass::FallbackRestart).bExecuteWhenPaused = true;
	for (FKey Key : {EKeys::Escape, EKeys::P})
		PlayerInputComponent->BindKey(Key, IE_Pressed, this, &ThisClass::PauseMenu).bExecuteWhenPaused = true;
}

void APlayerArcheryCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateLens(DeltaTime);
	if (bIsDead) return;
	ConsumeBufferedDraw();

	if (!IA_Move)
	{
		UpdateFallbackLocomotion(DeltaTime);
	}

	UpdateChestCamAndRig(DeltaTime);

	// Sprint stamina management
	const float Speed2D = GetVelocity().Size2D();
	if (bIsSprinting && Speed2D > 200.f)
	{
		SprintStamina = FMath::Max(0.f, SprintStamina - 0.22f * DeltaTime);
		if (SprintStamina <= 0.02f)
		{
			OnSprintStop();
		}
	}
	else
	{
		SprintStamina = FMath::Min(1.f, SprintStamina + 0.16f * DeltaTime);
	}

	// Emit movement footsteps for AI hearing + play wet mud foley
	if (Speed2D > 80.f && GetWorld())
	{
		const float StepInterval = bIsSprinting ? 0.34f : (bIsCrouched ? 0.72f : 0.50f);
		if (GetWorld()->GetTimeSeconds() - LastFootstepNoiseSec >= StepInterval)
		{
			LastFootstepNoiseSec = GetWorld()->GetTimeSeconds();
			Feel->TriggerFeedback(ENockTier::Small, GetActorLocation(), TEXT("Step"));
			static const TCHAR* StepPaths[3] = {
				TEXT("/Game/Audio/SFX_StepMud1.SFX_StepMud1"),
				TEXT("/Game/Audio/SFX_StepMud2.SFX_StepMud2"),
				TEXT("/Game/Audio/SFX_StepMud3.SFX_StepMud3")
			};
			if (USoundBase* StepSfx = GetNockSound(StepPaths[FMath::RandRange(0, 2)]))
			{
				const float Vol = bIsSprinting ? 0.78f : (bIsCrouched ? 0.24f : 0.48f);
				UGameplayStatics::PlaySound2D(this, StepSfx, Vol, FMath::FRandRange(0.92f, 1.09f));
			}
			const float NoiseRadius = bIsSprinting ? 1150.f : (bIsCrouched ? 210.f : 560.f);
			UAISense_Hearing::ReportNoiseEvent(
				this,
				GetActorLocation(),
				bIsSprinting ? 1.0f : (bIsCrouched ? 0.2f : 0.55f),
				this,
				NoiseRadius,
				TEXT("Footstep"));
		}
	}

	// M1 greybox diagnostic readout (toggleable; pure bodycam mode turns bShowGymDebug off)
	if (bShowGymDebug && GEngine && BowComponent)
	{
		const FString Status = FString::Printf(
			TEXT("[NOCK M1] Arrows: %d | Draw: %.0f%% | Stam: %.0f%% | Tremor: %.2f | FreeAim: (%.1f, %.1f) | %s%s"),
			BowComponent->GetArrowCount(),
			BowComponent->GetDrawAlpha() * 100.f,
			BowComponent->GetArmStamina() * 100.f,
			BowComponent->GetTremorAmount(),
			AimOffsetYaw,
			AimOffsetPitch,
			bIsWounded ? TEXT("WOUNDED ") : TEXT(""),
			bIsCrouched ? TEXT("CROUCH") : (bIsSprinting ? TEXT("SPRINT") : TEXT("STAND")));
		GEngine->AddOnScreenDebugMessage(4201, 0.f, bIsWounded ? FColor::Orange : FColor::Silver, Status);
	}
}

void APlayerArcheryCharacter::UpdateFallbackLocomotion(float DeltaTime)
{
	APlayerController* PC = Cast<APlayerController>(Controller);
	if (!PC) return;

	float Forward = 0.f;
	float Right = 0.f;
	if (PC->IsInputKeyDown(EKeys::W)) Forward += 1.f;
	if (PC->IsInputKeyDown(EKeys::S)) Forward -= 1.f;
	if (PC->IsInputKeyDown(EKeys::D)) Right += 1.f;
	if (PC->IsInputKeyDown(EKeys::A)) Right -= 1.f;

	if (!FMath::IsNearlyZero(Forward) || !FMath::IsNearlyZero(Right))
	{
		const FRotator YawRot(0.f, BodyYaw, 0.f);
		const FVector ForwardDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
		const FVector RightDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
		AddMovementInput(ForwardDir, Forward);
		AddMovementInput(RightDir, Right);
		CachedMoveInput = FVector2D(Right, Forward);
	}
	else
	{
		CachedMoveInput = FVector2D::ZeroVector;
	}
}

void APlayerArcheryCharacter::ApplyFreeAimDelta(float DeltaYaw, float DeltaPitch)
{
	LookSensitivity = FMath::Clamp(GetDefault<UNockPreferences>()->MouseSensitivity, .1f, 3.f);
	const float ScaledYaw = DeltaYaw * LookSensitivity;
	const float ScaledPitch = DeltaPitch * LookSensitivity;

	// Instant 1:1 camera rotation (eliminates sluggish deadzone + spring lag).
	BodyYaw += ScaledYaw;
	CamPitch = FMath::Clamp(CamPitch + ScaledPitch, -MaxPitchDeg, MaxPitchDeg);

	// Push subtle tactile bodycam inertia into the weapon rig only (never blocks camera).
	const bool Reduced = GetDefault<UNockPreferences>()->bReduceCameraMotion;
	if (!Reduced)
	{
		AimOffsetYaw = FMath::Clamp(AimOffsetYaw - ScaledYaw * 0.20f, -3.5f, 3.5f);
		AimOffsetPitch = FMath::Clamp(AimOffsetPitch - ScaledPitch * 0.16f, -2.2f, 2.2f);
	}
	else
	{
		AimOffsetYaw = AimOffsetPitch = 0.f;
	}
}

void APlayerArcheryCharacter::UpdateChestCamAndRig(float DeltaTime)
{
	const float Speed2D = GetVelocity().Size2D();
	const bool bIsMoving = Speed2D > 25.f;

	// Weapon sway smoothly re-centers immediately without delaying camera look.
	const float SwayRate = BowComponent->IsDrawing() ? 18.f : 13.f;
	AimOffsetYaw = CenterYaw.Step(AimOffsetYaw, 0.f, SwayRate, DeltaTime);
	AimOffsetPitch = CenterPitch.Step(AimOffsetPitch, 0.f, SwayRate, DeltaTime);

	// Snap actor yaw directly to BodyYaw for zero rotational input lag.
	SetActorRotation(FRotator(0.f, BodyYaw, 0.f));

	// Biometrics: breathing & footstep bob
	const float DrawAlpha = BowComponent ? BowComponent->GetDrawAlpha() : 0.f;
	const float Recoil = Feel->Kick;
	const bool Reduced = GetDefault<UNockPreferences>()->bReduceCameraMotion;
	const float BreathFreq = bIsWounded ? 2.4f : (bIsSprinting ? 2.9f : 1.05f);
	const float BreathAmp = (bIsWounded ? 0.65f : 0.28f) * (1.f - (BowComponent ? BowComponent->GetBreathHoldAlpha() * 0.75f : 0.f));
	BreathClock += DeltaTime * BreathFreq;

	float BobZ = 0.f;
	float BobRoll = 0.f;
	if (bIsMoving)
	{
		StepBobClock += DeltaTime * (bIsSprinting ? 11.5f : (bIsCrouched ? 5.2f : 7.8f));
		const float BobScale = bIsSprinting ? 1.8f : (bIsCrouched ? 0.45f : 0.9f);
		BobZ = FMath::Sin(StepBobClock * 2.f) * 1.8f * BobScale;
		BobRoll = FMath::Sin(StepBobClock) * 0.75f * BobScale;
	}

	// Update chest camera position & orientation (subtle crouch height + breath + release jolt)
	const float TargetMountZ = bIsCrouched ? 20.f : 40.f;
	MountHeight = Height.Step(MountHeight, TargetMountZ, 18.f, DeltaTime);
	ChestCamMount->SetRelativeLocation(FVector(16, 0, MountHeight + (Reduced ? 0 : BobZ + FMath::Sin(BreathClock) * .6f)));
	const FRotator View = Reduced ? FRotator(CamPitch, 0, 0) :
		FRotator(CamPitch + FMath::Sin(BreathClock) * BreathAmp + Recoil * 1.2f, 0, BobRoll + Recoil * .9f);
	ChestCamera->SetRelativeRotation(View + Feel->Shake);
	ChestCamera->SetFieldOfView(100.f + (Reduced ? 0.f : Recoil * 1.2f));

	// Upper-torso AimPivot carries decoupled deadzone offset + bow tremor
	const FVector2D TremorDeg = BowComponent ? BowComponent->GetTremorOffsetDeg() : FVector2D::ZeroVector;
	const FRotator AimRelRot(
		CamPitch + AimOffsetPitch + TremorDeg.Y,
		AimOffsetYaw + TremorDeg.X,
		0.f);
	AimPivot->SetRelativeRotation(AimRelRot);
	WorldAimRotation = AimPivot->GetComponentRotation();

	const bool bBow = WeaponMode == EWeaponMode::Bow;
	ChestCamera->PostProcessSettings.bOverride_MotionBlurAmount = true;
	ChestCamera->PostProcessSettings.MotionBlurAmount = 0.f;
	BowHand->SetVisibility(bBow);
	BowBracer->SetVisibility(bBow);
	HeroBowMesh->SetVisibility(bBow);
	BowString->SetVisibility(bBow);
	NockedArrowMesh->SetVisibility(bBow && BowComponent->HasArrows() && Recoil < .15f);
	TuckAmount = Tuck.Step(TuckAmount, DrawAlpha, 19.f, DeltaTime);
	const float Cant = BowCantDeg * (.55f + .45f * TuckAmount);
	BowRigRoot->SetRelativeLocation(FVector(53 + 15*TuckAmount - 4*Recoil, -23 + 10*TuckAmount, -18 + 8*TuckAmount));
	BowRigRoot->SetRelativeRotation(FRotator(0, 0, -Cant - Recoil * 5));
	if (bBow)
	{
		const FVector Nock(-6 - 45*DrawAlpha + 2*Feel->Ring, 2.35, 7.3);
		NockedArrowMesh->SetRelativeLocation(Nock + FVector(72, 0, 0));
		UpdateString(Nock);
	}

	const float Swing = KnifeComponent->GetSwingAlpha();
	const bool bKnife = !bBow || Swing > .05f;
	HeroKnifeMesh->SetVisibility(bKnife);
	KnifeHand->SetVisibility(bKnife);
	KnifeBracer->SetVisibility(bKnife);
	HeroKnifeMesh->SetRelativeLocation(FVector(30 + 14*Swing, 17 - 18*Swing, -12 + 5*Swing));
	HeroKnifeMesh->SetRelativeRotation(FRotator(34 - 44*Swing, -24 - 30*Swing, 64 + 20*Swing));
	if (bKnife)
	{
		const FVector Axis = HeroKnifeMesh->GetRelativeRotation().Vector();
		const FVector Grip = HeroKnifeMesh->GetRelativeLocation() - Axis * 6;
		const FQuat Palm = FRotationMatrix::MakeFromZX(Axis,FVector(-.3,-1,.45)).ToQuat();
		const FVector Wrist = Grip + Palm.RotateVector(FVector(-6,1,-1));
		KnifeHand->SetRelativeLocationAndRotation(Grip,Palm);
		KnifeBracer->SetRelativeLocationAndRotation(Wrist,(FVector(0,32,-30)-Wrist).Rotation());
	}
}

void APlayerArcheryCharacter::OnMoveInput(const FInputActionValue& Value)
{
	const FVector2D MoveVec = Value.Get<FVector2D>();
	CachedMoveInput = MoveVec;
	if (!MoveVec.IsNearlyZero())
	{
		const FRotator YawRot(0.f, BodyYaw, 0.f);
		AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::X), MoveVec.Y);
		AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y), MoveVec.X);
	}
}

void APlayerArcheryCharacter::OnLookInput(const FInputActionValue& Value)
{
	const FVector2D LookVec = Value.Get<FVector2D>();
	ApplyFreeAimDelta(LookVec.X, LookVec.Y);
}

void APlayerArcheryCharacter::FallbackTurn(float Value)
{
	if (!FMath::IsNearlyZero(Value))
	{
		ApplyFreeAimDelta(Value, 0.f);
	}
}

void APlayerArcheryCharacter::FallbackLookUp(float Value)
{
	if (!FMath::IsNearlyZero(Value))
	{
		ApplyFreeAimDelta(0.f, Value);
	}
}

void APlayerArcheryCharacter::OnCrouchToggle()
{
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		OnSprintStop();
		Crouch();
	}
}

void APlayerArcheryCharacter::OnSprintStart()
{
	if (bIsDead || SprintStamina < 0.15f)
	{
		return;
	}
	if (BowComponent && BowComponent->IsDrawing())
	{
		BowComponent->CancelDraw();
	}
	UnCrouch();
	bIsSprinting = true;
	RefreshPose();
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->MaxWalkSpeed = SprintSpeedCmS * (bLegWounded ? WoundedSpeedScale : 1.f);
	}
}

void APlayerArcheryCharacter::OnSprintStop()
{
	bIsSprinting = false;
	RefreshPose();
	UpdateMovementSpeed();
}

void APlayerArcheryCharacter::OnDrawStart()
{
	if (bIsDead || GetWorld()->IsPaused()) return;
	DrawDeadline = FPlatformTime::Seconds() + .15;
	ConsumeBufferedDraw();
}

void APlayerArcheryCharacter::ConsumeBufferedDraw()
{
	if (!DrawDeadline) return;
	if (FPlatformTime::Seconds() > DrawDeadline || bIsDead) { DrawDeadline = 0; return; }
	if (bIsSprinting || !KnifeComponent->CanAttack()) return;
	DrawDeadline = 0;
	WeaponMode = EWeaponMode::Bow;
	RefreshPose();
	BowComponent->BeginDraw();
}

void APlayerArcheryCharacter::OnDrawRelease()
{
	DrawDeadline = 0;
	if (bIsDead || !BowComponent || !BowComponent->IsDrawing())
	{
		return;
	}

	BowComponent->ReleaseAimed(MuzzleLoc(), WorldAimRotation.Vector());
}

void APlayerArcheryCharacter::OnCancelDraw()
{
	DrawDeadline = 0;
	if (BowComponent)
	{
		BowComponent->CancelDraw();
	}
}

void APlayerArcheryCharacter::OnInteract()
{
	if (bIsDead || !GetWorld())
	{
		return;
	}

	AActor* Target = FindRetrievable();
	if (!Target) return;
	if (auto* Arrow = Cast<AArrowProjectile>(Target))
	{
		if (!Arrow->TryRetrieve(this)) return;
	}
	else if (auto* Body = Cast<AArcheryCharacterBase>(Target))
		BowComponent->AddArrows(Body->TakeScavengeableArrows());
	if (USoundBase* RetrieveSfx = GetNockSound(TEXT("/Game/Audio/SFX_Retrieve.SFX_Retrieve")))
		UGameplayStatics::PlaySound2D(this, RetrieveSfx, 0.72f, FMath::FRandRange(0.95f, 1.06f));
	Feel->TriggerFeedback(ENockTier::Medium, GetActorLocation(), TEXT("RECOVERED"));
	UpdateContext();
}

void APlayerArcheryCharacter::OnKnifeAction()
{
	if (bIsDead || !KnifeComponent->CanAttack())
	{
		return;
	}

	if (BowComponent && BowComponent->IsDrawing())
	{
		BowComponent->CancelDraw();
	}
	DrawDeadline = 0;
	WeaponMode = EWeaponMode::Knife;
	RefreshPose();

	if (USoundBase* SlashSfx = GetNockSound(TEXT("/Game/Audio/SFX_KnifeSlash.SFX_KnifeSlash")))
		UGameplayStatics::PlaySound2D(this, SlashSfx, 0.68f, FMath::FRandRange(0.94f, 1.08f));
	const FVector Origin = ChestCamera->GetComponentLocation();
	KnifeComponent->TryKnifeAction(Origin, WorldAimRotation.Vector());
	UpdateContext();
}

void APlayerArcheryCharacter::OnBreathHoldStart()
{
	if (BowComponent)
	{
		BowComponent->SetBreathHold(true);
	}
}

void APlayerArcheryCharacter::OnBreathHoldStop()
{
	if (BowComponent)
	{
		BowComponent->SetBreathHold(false);
	}
}

void APlayerArcheryCharacter::FallbackRestart()
{
	if (ATest1GameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ATest1GameMode>() : nullptr)
	{
		GM->RestartSector();
	}
}

void APlayerArcheryCharacter::HandleDeath(const FVector& ImpulseDir, FName HitBone, AActor* Killer)
{
	InterruptInput();
	Super::HandleDeath(ImpulseDir, HitBone, Killer);

	// Raw chest-cam collapse drop
	ChestCamMount->AddLocalOffset(FVector(0.f, 0.f, -95.f));
	if (!GetDefault<UNockPreferences>()->bReduceCameraMotion) ChestCamera->AddLocalRotation(FRotator(-22.f, 0.f, 68.f));

	if (ATest1GameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ATest1GameMode>() : nullptr)
	{
		GM->NotifyPlayerDied();
	}
}

FVector APlayerArcheryCharacter::MuzzleLoc() const
{
	const FVector Pivot = AimPivot->GetComponentLocation();
	const FVector Dir = WorldAimRotation.Vector();
	if (WeaponMode == EWeaponMode::Knife) return Pivot;
	// Intersect the shaft axis with the launch plane. Recoil is visual only.
	const FVector Shaft = NockedArrowMesh->GetComponentLocation();
	return Shaft + Dir * (48. - FVector::DotProduct(Shaft - Pivot, Dir));
}

void APlayerArcheryCharacter::UpdateString(const FVector& Nock)
{
	// Two crossed, double-sided strips. Original hemp slot is masked on the rigid bow.
	TArray<FVector> V;
	for (const FVector& P : {FVector(-6,0,62), Nock, FVector(-6,0,-62)})
	{
		V.Append({P + FVector(0,.12,0), P - FVector(0,.12,0), P + FVector(.12,0,0), P - FVector(.12,0,0)});
	}
	if (BowString->GetNumSections())
	{
		BowString->UpdateMeshSection(0, V, {}, {}, {}, {});
		return;
	}
	TArray<int32> Indices;
	for (int32 I : {0, 2, 4, 6})
		Indices.Append({I,I+1,I+4, I+4,I+1,I+5, I+4,I+1,I, I+5,I+1,I+4});
	BowString->CreateMeshSection(0, V, Indices, {}, {}, {}, {}, false);
}

void APlayerArcheryCharacter::UpdateLens(float Dt)
{
	const auto* Pref = GetDefault<UNockPreferences>();
	const float Wound = bIsDead ? 1.f : bIsWounded ? .62f : 0.f;
	WoundVignetteAlpha = FMath::FInterpTo(WoundVignetteAlpha, Wound, Dt, 4.f);
	if (!LensMID) return;
	LensMID->SetScalarParameterValue(TEXT("Wound"), FMath::Max(WoundVignetteAlpha, Feel->Pulse));
	LensMID->SetScalarParameterValue(TEXT("Optics"), Pref->bReduceCameraMotion ? 0.f : 1.f + Feel->Kick * .35f);
	LensMID->SetScalarParameterValue(TEXT("Grain"), Pref->bReduceFlashing ? 0.f : 1.f);
}

void APlayerArcheryCharacter::Shot(AArrowProjectile* Arrow, float Energy)
{
	Arrow->OnArrowImpact.AddDynamic(this, &ThisClass::Impact);
	if (USoundBase* RelSfx = GetNockSound(TEXT("/Game/Audio/SFX_BowRelease.SFX_BowRelease")))
		UGameplayStatics::PlaySound2D(this, RelSfx, FMath::Lerp(0.55f, 0.95f, Energy), FMath::FRandRange(0.95f, 1.05f));
	Feel->TriggerFeedback(ENockTier::Medium, MuzzleLoc(), TEXT("RELEASE"));
}

void APlayerArcheryCharacter::Impact(AArrowProjectile* Arrow, const FHitResult& Hit, EPhysicalSurface Surface)
{
	if (Surface == NockSurfaceTypes::Stone && Arrow->GetArrowState() == EArrowState::InFlight)
		Feel->TriggerFeedback(ENockTier::Medium, Hit.ImpactPoint, TEXT("RICOCHET"));
}

void APlayerArcheryCharacter::Dropped()
{
	if (USoundBase* DropSfx = GetNockSound(TEXT("/Game/Audio/SFX_DryDrop.SFX_DryDrop")))
		UGameplayStatics::PlaySound2D(this, DropSfx, 0.52f);
	Feel->TriggerFeedback(ENockTier::Small, MuzzleLoc(), TEXT("DRY DROP"));
}

void APlayerArcheryCharacter::Strike(AActor* Target, bool bSilent, bool bKilled)
{
	if (bSilent && bKilled)
	{
		if (USoundBase* TdSfx = GetNockSound(TEXT("/Game/Audio/SFX_Takedown.SFX_Takedown")))
			UGameplayStatics::PlaySound2D(this, TdSfx, 0.85f);
		Feel->TriggerFeedback(ENockTier::Large, Target->GetActorLocation(), TEXT("TAKEDOWN"));
	}
}

void APlayerArcheryCharacter::Wounded()
{
	if (USoundBase* WoundSfx = GetNockSound(TEXT("/Game/Audio/SFX_Wound.SFX_Wound")))
		UGameplayStatics::PlaySound2D(this, WoundSfx, 0.90f);
	Feel->TriggerFeedback(ENockTier::Large, GetActorLocation(), TEXT("WOUNDED"));
}

void APlayerArcheryCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	Feel->TriggerFeedback(ENockTier::Medium, Hit.ImpactPoint, TEXT("LANDED"));
}

void APlayerArcheryCharacter::OnMoveStop() { CachedMoveInput = FVector2D::ZeroVector; }

void APlayerArcheryCharacter::InterruptInput()
{
	OnMoveStop();
	OnCancelDraw();
	OnSprintStop();
	OnBreathHoldStop();
}

void APlayerArcheryCharacter::PauseMenu()
{
	if (auto* PC = Cast<APlayerController>(Controller))
		if (auto* HUD = Cast<ANockHUD>(PC->GetHUD())) HUD->TogglePause();
}

void APlayerArcheryCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
	GetWorldTimerManager().ClearTimer(ContextTimer);
	Feel->ResetEffects();
	ChestCamera->SetRelativeRotation(FRotator::ZeroRotator);
	ChestCamera->SetFieldOfView(100);
	ChestCamMount->SetRelativeLocation(FVector(16,0,40));
	Super::EndPlay(Reason);
}

void APlayerArcheryCharacter::RefreshPose()
{
	const FNockPose NewPose{bIsCrouched, bIsSprinting, bIsInConcealment, WeaponMode == EWeaponMode::Knife, Prompt};
	if (NewPose != Pose)
	{
		Pose = NewPose;
		OnPoseChanged.Broadcast();
	}
}

void APlayerArcheryCharacter::OnStartCrouch(float Adjust, float Scaled)
{
	Super::OnStartCrouch(Adjust, Scaled);
	MountHeight += Scaled;
	RefreshPose();
}

void APlayerArcheryCharacter::OnEndCrouch(float Adjust, float Scaled)
{
	Super::OnEndCrouch(Adjust, Scaled);
	MountHeight -= Scaled;
	RefreshPose();
}

AActor* APlayerArcheryCharacter::FindRetrievable() const
{
	// Embedded shafts have no collision. Use the same finite ray and LOS for prompt and action.
	const FVector Start = ChestCamera->GetComponentLocation(), Dir = WorldAimRotation.Vector();
	AActor* Best = nullptr;
	double Nearest = RetrieveRangeCm;
	auto Consider = [&](AActor* Actor, FVector P, double Radius)
	{
		const double Along = (P - Start) | Dir;
		if (Along <= 0 || Along > Nearest || FVector::DistSquared(Start,P) > FMath::Square(RetrieveRangeCm) ||
			FVector::DistSquared(P, Start + Dir * Along) > Radius*Radius) return;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(NockReach), false, this);
		Params.AddIgnoredActor(Actor);
		if (GetWorld()->LineTraceTestByChannel(Start, P, ECC_Visibility, Params)) return;
		Best = Actor;
		Nearest = Along;
	};
	for (TActorIterator<AArrowProjectile> It(GetWorld()); It; ++It)
		if (It->CanBeRetrieved()) Consider(*It, It->GetActorLocation() - It->GetActorForwardVector()*25., 36);
	for (TActorIterator<AArcheryCharacterBase> It(GetWorld()); It; ++It)
		if (It->IsDead() && It->GetScavengeableArrows() > 0) Consider(*It, It->GetActorLocation(), 72);
	return Best;
}

void APlayerArcheryCharacter::UpdateContext()
{
	if (bIsDead) return;
	Prompt = KnifeComponent->CanTakedown(ChestCamera->GetComponentLocation(), WorldAimRotation.Vector())
		? ENockPrompt::Takedown : FindRetrievable() ? ENockPrompt::Retrieve : ENockPrompt::None;
	RefreshPose();
}
