// Copyright Epic Games, Inc. All Rights Reserved.

#include "Test1GameMode.h"
#include "NockHUD.h"
#include "NockPlayerController.h"
#include "PlayerArcheryCharacter.h"
#include "ArcherCharacter.h"
#include "Test1.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "TimerManager.h"

ATest1GameMode::ATest1GameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = APlayerArcheryCharacter::StaticClass();
	PlayerControllerClass = ANockPlayerController::StaticClass();
	HUDClass = ANockHUD::StaticClass();
}

void ATest1GameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!SectorStats.bSectorCleared && !SectorStats.bPlayerDead)
	{
		SectorStats.ElapsedTimeSec += DeltaSeconds;
	}
}

void ATest1GameMode::RegisterArcher(AArcherCharacter* Archer)
{
	if (!Archer)
	{
		return;
	}

	if (!RegisteredArchers.Contains(Archer))
	{
		RegisteredArchers.Add(Archer);
		SectorStats.TotalArchers++;
		SectorStats.RemainingArchers++;
		OnObjectiveChanged.Broadcast();
	}
}

void ATest1GameMode::NotifyArcherDied(AArcherCharacter* Archer)
{
	if (SectorStats.RemainingArchers > 0)
	{
		SectorStats.RemainingArchers--;
		OnObjectiveChanged.Broadcast();
	}

	UE_LOG(LogNock, Log, TEXT("Archer downed. Remaining: %d / %d"), SectorStats.RemainingArchers, SectorStats.TotalArchers);

	if (SectorStats.TotalArchers > 0 && SectorStats.RemainingArchers == 0 && !SectorStats.bSectorCleared)
	{
		SectorStats.bSectorCleared = true;
		// The knife records the takedown after the victim's death callback.
		GetWorldTimerManager().SetTimerForNextTick(this, &ThisClass::PublishCleared);
	}
}

void ATest1GameMode::PublishCleared()
{
	if (!SectorStats.bPlayerDead) OnSectorCleared.Broadcast(SectorStats);
}

void ATest1GameMode::NotifyPlayerDied()
{
	if (SectorStats.bPlayerDead)
	{
		return;
	}
	SectorStats.bPlayerDead = true;
	UE_LOG(LogNock, Warning, TEXT("Player downed after %.1fs (hits %d/%d)"),
		SectorStats.ElapsedTimeSec, SectorStats.ShotsHit, SectorStats.ShotsFired);
	OnPlayerFailed.Broadcast(SectorStats);
}

void ATest1GameMode::RecordShotFired()
{
	SectorStats.ShotsFired++;
}

void ATest1GameMode::RecordShotHit()
{
	SectorStats.ShotsHit++;
}

void ATest1GameMode::RecordStealthTakedown()
{
	SectorStats.StealthTakedowns++;
}

void ATest1GameMode::RestartSector()
{
	const FName LevelName(*UGameplayStatics::GetCurrentLevelName(this, true));
	UGameplayStatics::OpenLevel(this, LevelName);
}
