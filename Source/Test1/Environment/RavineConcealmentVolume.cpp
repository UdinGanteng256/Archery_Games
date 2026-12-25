// Copyright Epic Games, Inc. All Rights Reserved.

#include "RavineConcealmentVolume.h"
#include "PlayerArcheryCharacter.h"
#include "Components/BoxComponent.h"

ARavineConcealmentVolume::ARavineConcealmentVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	ConcealmentBox = CreateDefaultSubobject<UBoxComponent>(TEXT("ConcealmentBox"));
	SetRootComponent(ConcealmentBox);
	ConcealmentBox->SetBoxExtent(FVector(220.f, 220.f, 110.f));
	ConcealmentBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ConcealmentBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	ConcealmentBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	ConcealmentBox->SetGenerateOverlapEvents(true);

	ConcealmentBox->OnComponentBeginOverlap.AddDynamic(this, &ARavineConcealmentVolume::OnOverlapBegin);
	ConcealmentBox->OnComponentEndOverlap.AddDynamic(this, &ARavineConcealmentVolume::OnOverlapEnd);
}

void ARavineConcealmentVolume::OnOverlapBegin(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (APlayerArcheryCharacter* Player = Cast<APlayerArcheryCharacter>(OtherActor))
	{
		Player->SetInConcealment(true);
	}
}

void ARavineConcealmentVolume::OnOverlapEnd(
	UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex)
{
	if (APlayerArcheryCharacter* Player = Cast<APlayerArcheryCharacter>(OtherActor))
	{
		Player->SetInConcealment(false);
	}
}
