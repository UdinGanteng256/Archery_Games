// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RavineConcealmentVolume.generated.h"

class UBoxComponent;

/**
 * Lightweight foliage concealment volume (GDD Section 11).
 * Stepping inside dense ferns/shrubs lowers AI sight awareness fill rate sharply unless within 5m.
 */
UCLASS(Blueprintable)
class TEST1_API ARavineConcealmentVolume : public AActor
{
	GENERATED_BODY()

public:
	ARavineConcealmentVolume();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Concealment")
	TObjectPtr<UBoxComponent> ConcealmentBox;

private:
	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnOverlapEnd(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);
};
