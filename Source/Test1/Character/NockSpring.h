#pragma once
#include "CoreMinimal.h"

struct FNockSpring
{
	float Velocity = 0;
	float Step(float X, float Target, float Omega, float Dt)
	{
		const float Offset = X - Target;
		// Limit inherited velocity when the target reverses.
		if (Velocity * Offset < 0 && FMath::Abs(Velocity) > Omega * FMath::Abs(Offset))
			Velocity = -Omega * Offset;
		if (Offset == 0) Velocity = 0;
		const float B = Velocity + Omega * Offset;
		const float Decay = FMath::Exp(-Omega * Dt);
		Velocity = (Velocity - Omega * B * Dt) * Decay;
		return Target + (Offset + B * Dt) * Decay;
	}
};
