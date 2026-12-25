// Copyright Epic Games, Inc. All Rights Reserved.

#include "ArcherAIController.h"
#include "ArcherCharacter.h"
#include "PlayerArcheryCharacter.h"
#include "BowComponent.h"
#include "RavineTerrainActor.h"
#include "Test1.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"

AArcherAIController::AArcherAIController()
{
	PrimaryActorTick.bCanEverTick = true;

	ArcherPerception = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("ArcherPerception"));
	SetPerceptionComponent(*ArcherPerception);

	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = 4000.f;
	SightConfig->LoseSightRadius = 4800.f;
	SightConfig->PeripheralVisionAngleDegrees = 68.f;
	SightConfig->SetMaxAge(6.f);
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = true;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = false;

	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));
	HearingConfig->HearingRange = 2300.f;
	HearingConfig->SetMaxAge(8.f);
	HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals = true;
	HearingConfig->DetectionByAffiliation.bDetectFriendlies = false;

	ArcherPerception->ConfigureSense(*SightConfig);
	ArcherPerception->ConfigureSense(*HearingConfig);
	ArcherPerception->SetDominantSense(SightConfig->GetSenseImplementation());
}

void AArcherAIController::BeginPlay()
{
	Super::BeginPlay();

	if (ArcherPerception)
	{
		ArcherPerception->OnTargetPerceptionUpdated.AddDynamic(this, &AArcherAIController::HandleTargetPerceptionUpdated);
	}
}

void AArcherAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (AArcherCharacter* Archer = Cast<AArcherCharacter>(InPawn))
	{
		SpawnOrigin = Archer->GetActorLocation();
		LastStuckCheckPos = SpawnOrigin;

		// Auto-generate grounded local patrol loop if designer didn't hand-place waypoints
		if (Archer->PatrolWaypoints.Num() == 0)
		{
			const FVector Fwd = Archer->GetActorForwardVector().GetSafeNormal2D();
			const FVector Right = Archer->GetActorRightVector().GetSafeNormal2D();
			Archer->PatrolWaypoints.Add(SpawnOrigin);
			Archer->PatrolWaypoints.Add(SpawnOrigin + Fwd * 550.f + Right * 240.f);
			Archer->PatrolWaypoints.Add(SpawnOrigin + Fwd * 250.f - Right * 460.f);
		}
		TransitionToState(EArcherAIState::Patrol);
	}
}

void AArcherAIController::TransitionToState(EArcherAIState NewState)
{
	AArcherCharacter* Archer = Cast<AArcherCharacter>(GetPawn());
	if (!Archer)
	{
		return;
	}

	const EArcherAIState OldState = Archer->GetAIState();
	if (OldState == NewState && StateElapsedSec > 0.f)
	{
		return;
	}

	// Minimum hysteresis prevents rapid boundary flicker (except Dead/Wounded)
	if (NewState != EArcherAIState::Dead && NewState != EArcherAIState::Wounded && StateElapsedSec < 0.45f && OldState != EArcherAIState::Patrol)
	{
		return;
	}

	Archer->SetAIState(NewState);
	StateElapsedSec = 0.f;
	bHasMoveGoal = false;
	bIsPeekingToShoot = false;
	DrawHoldTimer = 0.f;

	if (UBowComponent* Bow = Archer->GetBowComponent())
	{
		if (NewState != EArcherAIState::CoverEngage && NewState != EArcherAIState::Flank)
		{
			Bow->CancelDraw();
		}
	}
}

void AArcherAIController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	AArcherCharacter* Archer = Cast<AArcherCharacter>(GetPawn());
	if (!Archer || Archer->IsDead())
	{
		StopMovement();
		return;
	}

	StateElapsedSec += DeltaTime;
	ShotCooldownTimer = FMath::Max(0.f, ShotCooldownTimer - DeltaTime);

	UpdatePerception(DeltaTime);

	if (Archer->IsWounded() && Archer->GetAIState() != EArcherAIState::Wounded)
	{
		TransitionToState(EArcherAIState::Wounded);
	}

	switch (Archer->GetAIState())
	{
	case EArcherAIState::Patrol:
		TickPatrol(DeltaTime);
		break;
	case EArcherAIState::Investigate:
		TickInvestigate(DeltaTime);
		break;
	case EArcherAIState::CoverEngage:
		TickCoverEngage(DeltaTime);
		break;
	case EArcherAIState::Flank:
		TickFlank(DeltaTime);
		break;
	case EArcherAIState::Wounded:
		TickWounded(DeltaTime);
		break;
	default:
		break;
	}

	UpdateStuckGuard(DeltaTime);
}

void AArcherAIController::UpdatePerception(float DeltaTime)
{
	AArcherCharacter* Archer = Cast<AArcherCharacter>(GetPawn());
	if (!Archer) return;

	TimeSinceLastStimulus += DeltaTime;

	if (bHasVisualOnPlayer && PerceivedPlayer.IsValid())
	{
		const float DistCm = FVector::Dist(Archer->GetActorLocation(), PerceivedPlayer->GetActorLocation());
		const float DistScale = FMath::Clamp(1.f - (DistCm / FMath::Max(500.f, SightConfig->SightRadius)), 0.15f, 1.f);

		float StanceScale = 1.0f;
		if (const APlayerArcheryCharacter* PlayerChar = Cast<APlayerArcheryCharacter>(PerceivedPlayer.Get()))
		{
			if (PlayerChar->bIsCrouched) StanceScale *= 0.65f;
			if (PlayerChar->IsInConcealment() && DistCm > 500.f) StanceScale *= 0.25f;
		}

		Awareness = FMath::Clamp(Awareness + BaseAwarenessFillRate * DistScale * FogSightScale * StanceScale * DeltaTime, 0.f, 1.f);
		LastKnownTargetLocation = PerceivedPlayer->GetActorLocation();
		TimeSinceLastStimulus = 0.f;

		if (Awareness >= 1.0f && Archer->GetAIState() != EArcherAIState::CoverEngage && Archer->GetAIState() != EArcherAIState::Flank && Archer->GetAIState() != EArcherAIState::Wounded)
		{
			// Cap simultaneous flankers globally so combat stays readable
			if (CountActiveFlankers() < MaxSimultaneousFlankers && FMath::FRand() < 0.35f)
			{
				TransitionToState(EArcherAIState::Flank);
			}
			else
			{
				TransitionToState(EArcherAIState::CoverEngage);
			}
			BroadcastSquadAlert(LastKnownTargetLocation);
		}
		else if (Awareness >= 0.30f && Archer->GetAIState() == EArcherAIState::Patrol)
		{
			TransitionToState(EArcherAIState::Investigate);
		}
	}
	else if (TimeSinceLastStimulus > 4.0f)
	{
		Awareness = FMath::Clamp(Awareness - AwarenessDecayRate * DeltaTime, 0.f, 1.f);
		if (Awareness <= 0.08f && (Archer->GetAIState() == EArcherAIState::Investigate || Archer->GetAIState() == EArcherAIState::CoverEngage || Archer->GetAIState() == EArcherAIState::Flank))
		{
			TransitionToState(EArcherAIState::Patrol);
		}
	}

	Archer->SetAwareness(Awareness);
}

void AArcherAIController::TickPatrol(float DeltaTime)
{
	AArcherCharacter* Archer = Cast<AArcherCharacter>(GetPawn());
	if (!Archer || Archer->PatrolWaypoints.Num() == 0) return;

	if (PatrolPauseTimer > 0.f)
	{
		PatrolPauseTimer -= DeltaTime;
		// Slow organic fog scan while paused
		const float ScanYaw = FMath::Sin(StateElapsedSec * 1.1f) * 28.f * DeltaTime;
		Archer->AddActorWorldRotation(FRotator(0.f, ScanYaw, 0.f));
		return;
	}

	const FVector Goal = Archer->PatrolWaypoints[PatrolIndex % Archer->PatrolWaypoints.Num()];
	if (FVector::Dist2D(Archer->GetActorLocation(), Goal) < 130.f)
	{
		PatrolIndex = (PatrolIndex + 1) % Archer->PatrolWaypoints.Num();
		PatrolPauseTimer = FMath::FRandRange(1.8f, 3.6f);
		StopMovement();
		return;
	}

	MoveTowardPoint(Goal, 95.f);
}

void AArcherAIController::TickInvestigate(float DeltaTime)
{
	AArcherCharacter* Archer = Cast<AArcherCharacter>(GetPawn());
	if (!Archer) return;

	const float Dist2D = FVector::Dist2D(Archer->GetActorLocation(), LastKnownTargetLocation);
	if (Dist2D > 260.f)
	{
		MoveTowardPoint(LastKnownTargetLocation, 180.f);
	}
	else
	{
		StopMovement();
		FaceLocationSmooth(LastKnownTargetLocation, DeltaTime, 4.f);
		if (StateElapsedSec > 7.0f)
		{
			TransitionToState(EArcherAIState::Patrol);
		}
	}
}

void AArcherAIController::TickCoverEngage(float DeltaTime)
{
	AArcherCharacter* Archer = Cast<AArcherCharacter>(GetPawn());
	if (!Archer) return;

	UBowComponent* Bow = Archer->GetBowComponent();

	// Pick a cover boulder/trunk once upon entering cover engage
	if (!bHasMoveGoal)
	{
		FVector CoverPos;
		if (PickCoverPosition(LastKnownTargetLocation, CoverPos))
		{
			CurrentMoveGoal = CoverPos;
			bHasMoveGoal = true;
			MoveTowardPoint(CurrentMoveGoal, 110.f);
		}
		else
		{
			CurrentMoveGoal = Archer->GetActorLocation();
			bHasMoveGoal = true;
		}
	}

	const float DistToCover = FVector::Dist2D(Archer->GetActorLocation(), CurrentMoveGoal);
	if (DistToCover > 150.f && !bIsPeekingToShoot)
	{
		MoveTowardPoint(CurrentMoveGoal, 110.f);
		return;
	}

	StopMovement();
	FaceLocationSmooth(LastKnownTargetLocation, DeltaTime, 7.f);

	// Fair archery cadence: audible draw telegraph (0.95s+) -> release -> duck/reload
	const float DistToTarget = FVector::Dist(Archer->GetActorLocation(), LastKnownTargetLocation);
	if (bHasVisualOnPlayer && DistToTarget <= EngageMaxRangeCm && ShotCooldownTimer <= 0.f && Bow && Bow->HasArrows())
	{
		if (!Bow->IsDrawing())
		{
			bIsPeekingToShoot = true;
			DrawHoldTimer = 0.f;
			Bow->BeginDraw();
		}
		else
		{
			DrawHoldTimer += DeltaTime;
			if (DrawHoldTimer >= MinDrawTimeBeforeShotSec)
			{
				const FVector TargetPos = PerceivedPlayer.IsValid() ? PerceivedPlayer->GetActorLocation() + FVector(0.f, 0.f, 35.f) : LastKnownTargetLocation + FVector(0.f, 0.f, 35.f);
				const FVector TargetVel = PerceivedPlayer.IsValid() ? PerceivedPlayer->GetVelocity() : FVector::ZeroVector;
				FireBallisticArrowAtTarget(TargetPos, TargetVel);
				ShotCooldownTimer = ReloadCooldownSec + FMath::FRandRange(0.25f, 0.9f);
				bIsPeekingToShoot = false;
				DrawHoldTimer = 0.f;
			}
		}
	}
	else if (Bow && Bow->IsDrawing() && !bHasVisualOnPlayer)
	{
		Bow->CancelDraw();
		bIsPeekingToShoot = false;
	}
}

void AArcherAIController::TickFlank(float DeltaTime)
{
	AArcherCharacter* Archer = Cast<AArcherCharacter>(GetPawn());
	if (!Archer) return;

	if (!bHasMoveGoal)
	{
		FVector FlankPos;
		if (PickFlankPosition(LastKnownTargetLocation, FlankPos))
		{
			CurrentMoveGoal = FlankPos;
			bHasMoveGoal = true;
		}
		else
		{
			TransitionToState(EArcherAIState::CoverEngage);
			return;
		}
	}

	if (FVector::Dist2D(Archer->GetActorLocation(), CurrentMoveGoal) > 190.f)
	{
		MoveTowardPoint(CurrentMoveGoal, 150.f);
	}
	else
	{
		TransitionToState(EArcherAIState::CoverEngage);
	}
}

void AArcherAIController::TickWounded(float DeltaTime)
{
	AArcherCharacter* Archer = Cast<AArcherCharacter>(GetPawn());
	if (!Archer) return;

	// Retreat away from threat toward cover while limping
	if (!bHasMoveGoal)
	{
		const FVector AwayDir = (Archer->GetActorLocation() - LastKnownTargetLocation).GetSafeNormal2D();
		CurrentMoveGoal = Archer->GetActorLocation() + AwayDir * 950.f;
		bHasMoveGoal = true;
	}

	if (FVector::Dist2D(Archer->GetActorLocation(), CurrentMoveGoal) > 180.f)
	{
		MoveTowardPoint(CurrentMoveGoal, 140.f);
	}
	else
	{
		StopMovement();
		FaceLocationSmooth(LastKnownTargetLocation, DeltaTime, 4.f);
		// Desperate slower defensive shot when wounded and cornered
		UBowComponent* Bow = Archer->GetBowComponent();
		if (bHasVisualOnPlayer && ShotCooldownTimer <= 0.f && Bow && Bow->HasArrows())
		{
			if (!Bow->IsDrawing())
			{
				DrawHoldTimer = 0.f;
				Bow->BeginDraw();
			}
			else
			{
				DrawHoldTimer += DeltaTime;
				if (DrawHoldTimer >= MinDrawTimeBeforeShotSec * 1.45f)
				{
					const FVector TargetPos = PerceivedPlayer.IsValid() ? PerceivedPlayer->GetActorLocation() + FVector(0.f, 0.f, 35.f) : LastKnownTargetLocation;
					FireBallisticArrowAtTarget(TargetPos, FVector::ZeroVector);
					ShotCooldownTimer = ReloadCooldownSec * 1.6f;
					DrawHoldTimer = 0.f;
				}
			}
		}
	}
}

void AArcherAIController::MoveTowardPoint(const FVector& TargetPoint, float AcceptanceRadiusCm)
{
	AArcherCharacter* Archer = Cast<AArcherCharacter>(GetPawn());
	if (!Archer) return;

	// Prefer UE NavMesh pathfinding; gracefully fall back to direct steering if NavMesh tile isn't built yet
	const EPathFollowingRequestResult::Type Result = MoveToLocation(TargetPoint, AcceptanceRadiusCm, true, true, false, true);
	if (Result == EPathFollowingRequestResult::Failed)
	{
		const FVector Dir = (TargetPoint - Archer->GetActorLocation()).GetSafeNormal2D();
		if (!Dir.IsNearlyZero())
		{
			Archer->AddMovementInput(Dir, 1.0f);
			FaceLocationSmooth(TargetPoint, GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f, 6.f);
		}
	}
}

void AArcherAIController::UpdateStuckGuard(float DeltaTime)
{
	AArcherCharacter* Archer = Cast<AArcherCharacter>(GetPawn());
	if (!Archer || !bHasMoveGoal) return;

	StuckCheckTimer += DeltaTime;
	if (StuckCheckTimer >= 2.0f)
	{
		StuckCheckTimer = 0.f;
		const float Moved = FVector::Dist2D(Archer->GetActorLocation(), LastStuckCheckPos);
		LastStuckCheckPos = Archer->GetActorLocation();
		if (Moved < 40.f && !bIsPeekingToShoot && PatrolPauseTimer <= 0.f)
		{
			// Unstick cleanly by picking a new goal
			bHasMoveGoal = false;
			PatrolIndex++;
		}
	}
}

bool AArcherAIController::PickCoverPosition(const FVector& ThreatPos, FVector& OutCoverPos) const
{
	UWorld* World = GetWorld();
	APawn* MyPawn = GetPawn();
	if (!World || !MyPawn) return false;

	const ARavineTerrainActor* Terrain = Cast<ARavineTerrainActor>(UGameplayStatics::GetActorOfClass(World, ARavineTerrainActor::StaticClass()));
	if (!Terrain || Terrain->GetCoverPoints().Num() == 0) return false;

	const FVector MyLoc = MyPawn->GetActorLocation();
	float BestScore = -FLT_MAX;
	bool bFound = false;

	for (const FVector& Pt : Terrain->GetCoverPoints())
	{
		const float DistFromMe = FVector::Dist2D(MyLoc, Pt);
		const float DistFromThreat = FVector::Dist2D(ThreatPos, Pt);
		if (DistFromMe > 2400.f || DistFromThreat < 700.f) continue;

		// Stand slightly on the far side of the cover prop away from threat
		const FVector AwayFromThreat = (Pt - ThreatPos).GetSafeNormal2D();
		const FVector Candidate = Pt + AwayFromThreat * 115.f;
		const float Score = -DistFromMe * 0.6f + FMath::Min(DistFromThreat, 2600.f) * 0.4f;
		if (Score > BestScore)
		{
			BestScore = Score;
			OutCoverPos = Candidate;
			bFound = true;
		}
	}
	return bFound;
}

bool AArcherAIController::PickFlankPosition(const FVector& ThreatPos, FVector& OutFlankPos) const
{
	APawn* MyPawn = GetPawn();
	if (!MyPawn) return false;

	const FVector FromThreat = (MyPawn->GetActorLocation() - ThreatPos).GetSafeNormal2D();
	const float SideSign = (FMath::RandBool()) ? 1.f : -1.f;
	const FRotator ArcRot(0.f, SideSign * FMath::FRandRange(48.f, 76.f), 0.f);
	const FVector FlankDir = ArcRot.RotateVector(FromThreat);
	OutFlankPos = ThreatPos + FlankDir * FMath::FRandRange(1300.f, 2100.f);

	if (const ARavineTerrainActor* Terrain = Cast<ARavineTerrainActor>(UGameplayStatics::GetActorOfClass(GetWorld(), ARavineTerrainActor::StaticClass())))
	{
		OutFlankPos.Z = Terrain->SampleWorldHeight(OutFlankPos.X, OutFlankPos.Y) + 95.f;
	}
	return true;
}

void AArcherAIController::FaceLocationSmooth(const FVector& WorldLoc, float DeltaTime, float TurnRate)
{
	APawn* MyPawn = GetPawn();
	if (!MyPawn) return;

	const FVector Dir = (WorldLoc - MyPawn->GetActorLocation()).GetSafeNormal2D();
	if (Dir.IsNearlyZero()) return;

	const FRotator Current(0.f, MyPawn->GetActorRotation().Yaw, 0.f);
	const FRotator Desired(0.f, Dir.Rotation().Yaw, 0.f);
	MyPawn->SetActorRotation(FMath::RInterpTo(Current, Desired, DeltaTime, TurnRate));
}

void AArcherAIController::FireBallisticArrowAtTarget(const FVector& TargetPos, const FVector& TargetVel)
{
	AArcherCharacter* Archer = Cast<AArcherCharacter>(GetPawn());
	if (!Archer || !Archer->GetBowComponent()) return;

	const FVector Muzzle = Archer->GetActorLocation() + Archer->GetActorForwardVector() * 55.f + FVector(0.f, 0.f, 42.f);
	const float Dist = FVector::Dist(Muzzle, TargetPos);
	const float EstSpeed = 5800.f;
	const float FlightTime = Dist / EstSpeed;

	// Traditional archer ballistic drop compensation + partial moving-target lead + human imperfection
	const float DropCompZ = 0.5f * 981.f * FlightTime * FlightTime;
	const FVector PredictedTarget = TargetPos + TargetVel * (FlightTime * 0.65f) + FVector(0.f, 0.f, DropCompZ);
	FRotator AimRot = (PredictedTarget - Muzzle).GetSafeNormal().Rotation();
	AimRot.Yaw += FMath::FRandRange(-AimSpreadDegrees, AimSpreadDegrees);
	AimRot.Pitch += FMath::FRandRange(-AimSpreadDegrees * 0.7f, AimSpreadDegrees * 0.7f);

	Archer->GetBowComponent()->ReleaseDraw(Muzzle, AimRot.Vector());
}

int32 AArcherAIController::CountActiveFlankers() const
{
	UWorld* World = GetWorld();
	if (!World) return 0;

	int32 Count = 0;
	TArray<AActor*> Archers;
	UGameplayStatics::GetAllActorsOfClass(World, AArcherCharacter::StaticClass(), Archers);
	for (AActor* Actor : Archers)
	{
		if (const AArcherCharacter* Other = Cast<AArcherCharacter>(Actor))
		{
			if (!Other->IsDead() && Other->GetAIState() == EArcherAIState::Flank)
			{
				++Count;
			}
		}
	}
	return Count;
}

void AArcherAIController::HandleTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (!Actor || !Actor->ActorHasTag(TEXT("Player")))
	{
		return;
	}

	if (Stimulus.Type == UAISense::GetSenseID<UAISense_Sight>())
	{
		bHasVisualOnPlayer = Stimulus.WasSuccessfullySensed();
		if (bHasVisualOnPlayer)
		{
			PerceivedPlayer = Actor;
			LastKnownTargetLocation = Stimulus.StimulusLocation;
		}
	}
	else if (Stimulus.Type == UAISense::GetSenseID<UAISense_Hearing>() && Stimulus.WasSuccessfullySensed())
	{
		AlertToLocation(Stimulus.StimulusLocation, 0.42f);
	}
}

void AArcherAIController::AlertToLocation(const FVector& WorldLocation, float ImmediateAwareness)
{
	AArcherCharacter* Archer = Cast<AArcherCharacter>(GetPawn());
	if (!Archer || Archer->IsDead())
	{
		return;
	}

	LastKnownTargetLocation = WorldLocation;
	TimeSinceLastStimulus = 0.f;
	Awareness = FMath::Max(Awareness, ImmediateAwareness);
	Archer->SetAwareness(Awareness);

	if (Awareness >= 1.f)
	{
		TransitionToState(EArcherAIState::CoverEngage);
	}
	else if (Archer->GetAIState() == EArcherAIState::Patrol)
	{
		TransitionToState(EArcherAIState::Investigate);
	}
}

void AArcherAIController::BroadcastSquadAlert(const FVector& ThreatLocation)
{
	UWorld* World = GetWorld();
	APawn* MyPawn = GetPawn();
	if (!World || !MyPawn)
	{
		return;
	}

	TArray<AActor*> FoundArchers;
	UGameplayStatics::GetAllActorsOfClass(World, AArcherCharacter::StaticClass(), FoundArchers);

	for (AActor* Actor : FoundArchers)
	{
		AArcherCharacter* Other = Cast<AArcherCharacter>(Actor);
		if (!Other || Other == MyPawn || Other->IsDead())
		{
			continue;
		}

		if (FVector::DistSquared(MyPawn->GetActorLocation(), Other->GetActorLocation()) <= FMath::Square(SquadShoutRadiusCm))
		{
			if (AArcherAIController* OtherCtrl = Cast<AArcherAIController>(Other->GetController()))
			{
				OtherCtrl->AlertToLocation(ThreatLocation, 0.65f);
			}
		}
	}
}
