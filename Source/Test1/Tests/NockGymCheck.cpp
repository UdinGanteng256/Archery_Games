// Development-only functional probe. Run in standalone Gym with -ExecCmds="nock.GymCheck".
#if WITH_EDITOR
#include "NockHUD.h"
#include "ArcherCharacter.h"
#include "NockFeelComponent.h"
#include "NockPlayerController.h"
#include "BowComponent.h"
#include "StealthKnifeComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UnrealClient.h"

struct FNockGymCheck
{
	static bool Tick(float)
	{
		if (!GEngine) return true;
		for (const auto& C : GEngine->GetWorldContexts())
		{
			auto* World = C.World();
			if (!World || C.WorldType != EWorldType::Game || !World->HasBegunPlay()) continue;
			auto* PC = World->GetFirstPlayerController();
			auto* P = PC ? Cast<APlayerArcheryCharacter>(PC->GetPawn()) : nullptr;
			auto* HUD = PC ? Cast<ANockHUD>(PC->GetHUD()) : nullptr;
			if (!P || !HUD || !HUD->Display) continue;
			static int32 Frame = 0;
			auto* UI = HUD->Display.Get();
			auto* Feel = P->Feel.Get();
			int32 W,H;
			PC->GetViewportSize(W,H);
			const auto Shot = [W,H](const TCHAR* Tag)
			{
				const FString File = FPaths::ProjectSavedDir()/FString::Printf(TEXT("Gym-%dx%d-%s.png"), W,H,Tag);
				FScreenshotRequest::RequestScreenshot(File,true,false);
			};
			if (World->GetMapName().Contains(TEXT("Ravine")))
			{
				++Frame;
				if (FParse::Param(FCommandLine::Get(),TEXT("NockScenery")))
				{
					// Standalone visual QA only. Stage a ranger against the forest, then
					// restore the spawn view for the normal travel and HUD checks.
					static TWeakObjectPtr<AArcherCharacter> Model;
					static FTransform Original;
					if (Frame == 190)
					{
						for (TActorIterator<AArcherCharacter> It(World); It; ++It)
						{
							Model = *It;
							Original = Model->GetActorTransform();
							break;
						}
					}
					if (Model.IsValid() && Frame >= 190 && Frame < 335)
					{
						Model->SetActorLocationAndRotation(P->GetActorLocation()+FVector(Frame<260?1050:380,110,0),FRotator(0,190,0));
					}
					if (Frame == 245) Shot(TEXT("ranger"));
					if (Frame == 320) Shot(TEXT("close"));
					if (Frame == 335 && Model.IsValid()) Model->SetActorTransform(Original);
				}
				if (Frame == 500)
				{
					// Bug audit: verify all NPCs are upright (Pitch=0, Roll=0) & camera reacts instantaneously to mouse input.
					for (TActorIterator<AArcherCharacter> It(World); It; ++It)
					{
						const FRotator R = It->GetActorRotation();
						const FVector L = It->GetActorLocation();
						UE_LOG(LogTemp, Display, TEXT("NockCheck NPC %s loc=(%.0f,%.0f,%.0f) rot=(P=%.1f Y=%.1f R=%.1f)"),
							*It->GetActorLabel(), L.X, L.Y, L.Z, R.Pitch, R.Yaw, R.Roll);
						ensureAlways(It->IsDead() || (FMath::Abs(R.Pitch) < 1.5f && FMath::Abs(R.Roll) < 1.5f));
					}
					const float OldYaw = P->BodyYaw, OldPitch = P->CamPitch;
					P->ApplyFreeAimDelta(4.f, -2.f);
					const float DeltaY = P->BodyYaw - OldYaw, DeltaP = P->CamPitch - OldPitch;
					P->ApplyFreeAimDelta(-4.f, 2.f);
					UE_LOG(LogTemp, Display, TEXT("NockCheck cam_instant dYaw=%.3f dPitch=%.3f"), DeltaY, DeltaP);
					ensureAlways(FMath::Abs(DeltaY) > 1.f && FMath::Abs(DeltaP) > 0.5f);
					static const TCHAR* SfxList[] = {
						TEXT("/Game/Audio/SFX_RavineAmbience.SFX_RavineAmbience"),
						TEXT("/Game/Audio/SFX_BowDraw.SFX_BowDraw"),
						TEXT("/Game/Audio/SFX_BowRelease.SFX_BowRelease"),
						TEXT("/Game/Audio/SFX_StepMud1.SFX_StepMud1"),
						TEXT("/Game/Audio/SFX_WoodImpact.SFX_WoodImpact"),
						TEXT("/Game/Audio/SFX_StoneImpact.SFX_StoneImpact"),
						TEXT("/Game/Audio/SFX_FleshImpact.SFX_FleshImpact"),
						TEXT("/Game/Audio/SFX_MudImpact.SFX_MudImpact"),
						TEXT("/Game/Audio/SFX_KnifeSlash.SFX_KnifeSlash"),
						TEXT("/Game/Audio/SFX_Takedown.SFX_Takedown"),
						TEXT("/Game/Audio/SFX_Retrieve.SFX_Retrieve"),
						TEXT("/Game/Audio/SFX_Wound.SFX_Wound"),
						TEXT("/Game/Audio/SFX_UIHover.SFX_UIHover"),
						TEXT("/Game/Audio/SFX_UIClick.SFX_UIClick"),
					};
					int32 OkSfx = 0;
					for (const TCHAR* Path : SfxList) { if (LoadObject<USoundBase>(nullptr, Path)) ++OkSfx; }
					UE_LOG(LogTemp, Display, TEXT("NockCheck sfx loaded %d / %d"), OkSfx, (int32)UE_ARRAY_COUNT(SfxList));
					ensureAlways(OkSfx == (int32)UE_ARRAY_COUNT(SfxList));
					UE_LOG(LogTemp,Display,TEXT("NockCheck travel dilation=%.4f trauma=%.3f rotation=%s fov=%.2f"),
						World->GetWorldSettings()->TimeDilation,Feel->GetTrauma(),*Feel->Shake.ToString(),P->ChestCamera->FieldOfView);
					Shot(TEXT("ravine"));
				}
				if (Frame == 515) UI->SetVisibility(ESlateVisibility::Collapsed);
				if (Frame == 545)
				{
					Shot(TEXT("plate"));
					return false;
				}
				return true;
			}
			auto* Bow = P->GetBowComponent();
			auto AimAtStump = [P](float Yaw, float Pitch)
			{
				P->BodyYaw = -Yaw;
				P->SetActorRotation(FRotator(0,-Yaw,0));
				P->CamPitch = -Pitch;
				P->AimOffsetYaw = Yaw;
				P->AimOffsetPitch = Pitch;
			};
			auto CheckRay = [&]()
			{
				FHitResult Hit;
				World->LineTraceSingleByChannel(Hit,P->MuzzleLoc(),P->AimPoint(1500.),ECC_Visibility,
					FCollisionQueryParams(SCENE_QUERY_STAT(NockTestRay),false,P));
				if (!Hit.GetActor()) { UE_LOG(LogTemp,Error,TEXT("NockCheck missed stump")); return; }
				FVector2D Sight, Impact;
				PC->ProjectWorldLocationToScreen(P->AimPoint(1200.),Sight,true);
				PC->ProjectWorldLocationToScreen(Hit.ImpactPoint,Impact,true);
				const FVector2D Half(W*.5,H*.5);
				const FVector2D UV = (Impact - Half)/Half;
				FVector2D Warped = UV;
				for (int I=0; I<4; ++I) Warped = UV + Warped*Warped.SizeSquared()*.032;
				const double Error = FVector2D::Distance(Sight, Half + Warped*Half);
				UE_LOG(LogTemp,Display,TEXT("NockCheck ray yaw=%.2f pitch=%.2f %s at %s raw=%.2f lens=%.2f px"),
					P->AimOffsetYaw,P->AimOffsetPitch,*Hit.GetActor()->GetActorLabel(),*Hit.ImpactPoint.ToString(),
					FVector2D::Distance(Sight,Impact),Error);
				ensureAlways(Error <= 15.);
			};
			switch (++Frame)
			{
			case 60:
			{
				UE_LOG(LogTemp,Display,TEXT("NockCheck PC=%s pose=%s bow=%s arrow=%s knife=%s"),*PC->GetClass()->GetName(),
					*P->GetActorLocation().ToString(),*GetNameSafe(P->HeroBowMesh->GetStaticMesh()),
					*GetNameSafe(P->NockedArrowMesh->GetStaticMesh()),*GetNameSafe(P->HeroKnifeMesh->GetStaticMesh()));
				for (TActorIterator<AActor> It(World); It; ++It)
				{
					if (!It->GetActorLabel().Contains(TEXT("Stump"))) continue;
					FVector Origin, Extent;
					It->GetActorBounds(false,Origin,Extent);
					UE_LOG(LogTemp,Display,TEXT("NockCheck stump %s bounds=%s +/- %s"),*It->GetActorLabel(),*Origin.ToString(),*Extent.ToString());
				}
				for (float Scale : {1.f,.55f})
				{
					FNockSpring Follow, Center;
					float Yaw=0, Offset=18;
					for (int I=1; I<=120; ++I)
					{
						Yaw = Follow.Step(Yaw,30,P->BodyFollowInterpSpeed*Scale,1.f/60);
						Offset = Center.Step(Offset,0,P->WalkCenteringSpeed*Scale,1.f/60);
						ensureAlways(Yaw <= 30 && Offset >= 0);
						if (I == 15 || I == 30) UE_LOG(LogTemp,Display,TEXT("NockCheck spring %.2f %d yaw=%.3f offset=%.3f"),Scale,I,Yaw,Offset);
					}
				}
				auto* WS = World->GetWorldSettings();
				const float Before = WS->TimeDilation;
				WS->SetTimeDilation(.73f);
				Feel->Stop(1.,.05f,.1);
				Feel->Stop(1.03,.15f,.1);
				Feel->Advance(1.11);
				ensureAlways(WS->TimeDilation == .05f);
				Feel->Advance(1.131);
				ensureAlways(WS->TimeDilation == .73f);
				Feel->TriggerFeedback(ENockTier::Large,{},TEXT("CHECK"));
				const double Now = FPlatformTime::Seconds();
				Feel->Stop(Now,.05f,1.);
				Feel->Advance(Now+1./1.8);
				ensureAlways(Feel->GetTrauma()==0 && WS->TimeDilation==.05f);
				Feel->ResetEffects();
				WS->SetTimeDilation(Before);
				UE_LOG(LogTemp,Display,TEXT("NockCheck overlap, restore and decay passed"));
				P->OnSprintStart();
				P->OnDrawStart();
				ensureAlways(!Bow->IsDrawing());
				P->OnSprintStop();
				P->ConsumeBufferedDraw();
				ensureAlways(Bow->IsDrawing());
				P->OnBreathHoldStart();
				PC->FlushPressedKeys();
				ensureAlways(!Bow->IsDrawing() && P->CachedMoveInput.IsZero() && !P->bIsSprinting);
				P->OnDrawStart();
				break;
			}
			case 170: CheckRay(); Shot(TEXT("dot")); break;
			case 180: IConsoleManager::Get().FindConsoleVariable(TEXT("nock.Recurve"))->Set(1); break;
			case 190: Shot(TEXT("ticks")); break;
			case 192: AimAtStump(-P->DeadzoneYawDeg,-P->DeadzonePitchDeg); break;
			case 197: CheckRay(); break;
			case 198: AimAtStump(P->DeadzoneYawDeg,P->DeadzonePitchDeg); break;
			case 205: CheckRay(); Shot(TEXT("edge")); break;
			case 209: P->OnDrawRelease(); break;
			case 215: AimAtStump(0,0); P->OnKnifeAction(); break;
			case 232: Shot(TEXT("knife")); break;
			case 233: UI->SetVisibility(ESlateVisibility::Collapsed); break;
			case 236: Shot(TEXT("blade")); break;
			case 238: UI->SetVisibility(ESlateVisibility::HitTestInvisible); break;
			case 240:
			{
				// PNG writes can outlast a whole cooldown, particularly at ultrawide.
				// Start a fresh swing, then advance to a known 100 ms before recovery.
				auto* Knife = P->KnifeComponent.Get();
				const float Duration = Knife->KnifeParams.AttackCooldownSec;
				Knife->TickComponent(Duration + .01f, LEVELTICK_All, nullptr);
				P->OnKnifeAction();
				Knife->TickComponent(FMath::Max(0.f,Duration - .10f), LEVELTICK_All, nullptr);
				P->OnDrawStart();
				ensureAlways(!Bow->IsDrawing());
				Knife->TickComponent(.11f, LEVELTICK_All, nullptr);
				P->ConsumeBufferedDraw();
				ensureAlways(Bow->IsDrawing());
				P->OnCancelDraw();
				P->OnSprintStart();
				P->OnDrawStart();
				P->DrawDeadline -= .151;
				P->OnSprintStop();
				P->ConsumeBufferedDraw();
				ensureAlways(!Bow->IsDrawing());
				UE_LOG(LogTemp,Display,TEXT("NockCheck knife, sprint and expired buffer checks complete"));
				break;
			}
			case 260: HUD->TogglePause(); break;
			case 295: Shot(TEXT("pause")); break;
			case 300: UI->Selected=1; UI->Activate(1); break;
			case 335: Shot(TEXT("settings")); break;
			case 340: UI->Back(); UI->Back(); break;
			case 350:
				if (FParse::Param(FCommandLine::Get(),TEXT("Reduced")))
				{
					auto* Pref = GetMutableDefault<UNockPreferences>();
					Pref->bReduceFlashing = Pref->bReduceCameraMotion = true;
					Pref->ShakeStrength = 0;
				}
				ensureAlways(!World->IsPaused());
				P->bIsWounded=true;
				P->OnWound.Broadcast();
				break;
			case 400: Shot(TEXT("wound")); break;
			case 410: UI->Result(World->GetAuthGameMode<ATest1GameMode>()->GetSectorStats()); break;
			case 445: Shot(TEXT("result")); break;
			case 446: World->GetAuthGameMode<ATest1GameMode>()->NotifyPlayerDied(); break;
			case 472: Shot(TEXT("lost")); break;
			case 475:
				Feel->TriggerFeedback(ENockTier::Large,{},TEXT("TRAVEL"));
				UGameplayStatics::OpenLevel(World,TEXT("/Game/Maps/L_Ravine_Main"));
				break;
			}
			break;
		}
		return true;
	}
};

static FAutoConsoleCommand NockGymCheck(TEXT("nock.GymCheck"),TEXT("Run standalone Gym functional probe, including travel"),
	FConsoleCommandDelegate::CreateLambda([]()
	{
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&FNockGymCheck::Tick));
	}));
#endif
