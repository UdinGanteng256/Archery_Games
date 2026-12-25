// Copyright Epic Games, Inc. All Rights Reserved.

#include "ArcheryDataAssets.h"

USurfaceResponseDataAsset::USurfaceResponseDataAsset()
{
	SurfaceResponses.Add(NockSurfaceTypes::Wood, MakeDefaultResponse(NockSurfaceTypes::Wood));
	SurfaceResponses.Add(NockSurfaceTypes::Stone, MakeDefaultResponse(NockSurfaceTypes::Stone));
	SurfaceResponses.Add(NockSurfaceTypes::Mud, MakeDefaultResponse(NockSurfaceTypes::Mud));
	SurfaceResponses.Add(NockSurfaceTypes::Flesh, MakeDefaultResponse(NockSurfaceTypes::Flesh));
	SurfaceResponses.Add(NockSurfaceTypes::ArmorLeather, MakeDefaultResponse(NockSurfaceTypes::ArmorLeather));
}

FSurfaceImpactResponse USurfaceResponseDataAsset::GetResponseForSurface(EPhysicalSurface SurfaceType) const
{
	if (const FSurfaceImpactResponse* Found = SurfaceResponses.Find(SurfaceType))
	{
		return *Found;
	}
	return MakeDefaultResponse(SurfaceType);
}

FSurfaceImpactResponse USurfaceResponseDataAsset::MakeDefaultResponse(EPhysicalSurface SurfaceType)
{
	FSurfaceImpactResponse Resp;

	switch (SurfaceType)
	{
	case NockSurfaceTypes::Wood:
		Resp.PenetrationDepthCm = 7.f;
		Resp.RicochetAngleThresholdDeg = 12.f;
		Resp.BreakChance = 0.04f;
		Resp.NoiseRadiusCm = 1100.f;
		Resp.bRetrievable = true;
		Resp.bCanEmbed = true;
		Resp.RicochetSpeedRetention = 0.30f;
		break;

	case NockSurfaceTypes::Stone:
		Resp.PenetrationDepthCm = 0.f;
		Resp.RicochetAngleThresholdDeg = 32.f;
		Resp.BreakChance = 0.35f;
		Resp.NoiseRadiusCm = 1750.f;
		Resp.bRetrievable = true;
		Resp.bCanEmbed = false;
		Resp.RicochetSpeedRetention = 0.50f;
		break;

	case NockSurfaceTypes::Mud:
		Resp.PenetrationDepthCm = 11.f;
		Resp.RicochetAngleThresholdDeg = 5.f;
		Resp.BreakChance = 0.0f;
		Resp.NoiseRadiusCm = 650.f;
		Resp.bRetrievable = true;
		Resp.bCanEmbed = true;
		Resp.RicochetSpeedRetention = 0.15f;
		break;

	case NockSurfaceTypes::Flesh:
		Resp.PenetrationDepthCm = 10.f;
		Resp.RicochetAngleThresholdDeg = 0.f;
		Resp.BreakChance = 0.0f;
		Resp.NoiseRadiusCm = 700.f;
		Resp.bRetrievable = true;
		Resp.bCanEmbed = true;
		Resp.RicochetSpeedRetention = 0.10f;
		break;

	case NockSurfaceTypes::ArmorLeather:
		Resp.PenetrationDepthCm = 3.5f;
		Resp.RicochetAngleThresholdDeg = 30.f;
		Resp.BreakChance = 0.10f;
		Resp.NoiseRadiusCm = 900.f;
		Resp.bRetrievable = true;
		Resp.bCanEmbed = true;
		Resp.RicochetSpeedRetention = 0.35f;
		break;

	default:
		Resp.PenetrationDepthCm = 5.f;
		Resp.RicochetAngleThresholdDeg = 15.f;
		Resp.BreakChance = 0.05f;
		Resp.NoiseRadiusCm = 1000.f;
		Resp.bRetrievable = true;
		Resp.bCanEmbed = true;
		Resp.RicochetSpeedRetention = 0.30f;
		break;
	}

	return Resp;
}
