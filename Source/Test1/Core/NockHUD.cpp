#include "NockHUD.h"
#include "NockFeelComponent.h"
#include "BowComponent.h"
#include "ArrowProjectile.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

static TAutoConsoleVariable<int32> CVarRecurve(TEXT("nock.Recurve"), 0, TEXT("Use four-tick sight"));

namespace
{
	void PlayUiSound(UObject* Context, const TCHAR* Path, float Vol)
	{
		if (USoundBase* Sfx = LoadObject<USoundBase>(nullptr, Path))
		{
			UGameplayStatics::PlaySound2D(Context, Sfx, Vol);
		}
	}
}

void ANockHUD::BeginPlay()
{
	Super::BeginPlay();
	PlayerOwner->OnPossessedPawnChanged.AddDynamic(this, &ThisClass::AttachDisplay);
	AttachDisplay(nullptr, PlayerOwner->GetPawn());
}

void ANockHUD::AttachDisplay(APawn*, APawn* NewPawn)
{
	if (Display) Display->RemoveFromParent();
	Display = nullptr;
	if (Cast<APlayerArcheryCharacter>(NewPawn))
	{
		Display = CreateWidget<UNockDisplay>(PlayerOwner);
		Display->AddToViewport();
	}
}

void ANockHUD::EndPlay(const EEndPlayReason::Type Reason)
{
	if (PlayerOwner) PlayerOwner->OnPossessedPawnChanged.RemoveDynamic(this, &ThisClass::AttachDisplay);
	if (Display) Display->RemoveFromParent();
	Super::EndPlay(Reason);
}

void ANockHUD::TogglePause()
{
	if (Display) Display->Back();
}

UNockDisplay::UNockDisplay(const FObjectInitializer& Init) : Super(Init)
{
	// Kept loaded for optional blueprint compatibility; primary HUD uses bare typographic/vector reticle marks.
	for (const TCHAR* Name : {TEXT("Quiver"), TEXT("Stand"), TEXT("Crouch"), TEXT("Sprint"), TEXT("Concealed"), TEXT("Wound"), TEXT("Nock")})
	{
		const FString Path = FString::Printf(TEXT("/Game/Core/UI/%s.%s"), Name, Name);
		ConstructorHelpers::FObjectFinder<UTexture2D> Icon(*Path);
		Icons.Add(Name, Icon.Object);
	}
}

void UNockDisplay::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);
	SetVisibility(ESlateVisibility::HitTestInvisible);
	Player = CastChecked<APlayerArcheryCharacter>(GetOwningPlayerPawn());
	Mode = GetWorld()->GetAuthGameMode<ATest1GameMode>();
	auto* Bow = Player->GetBowComponent();
	Bow->OnArrowCountChanged.AddDynamic(this, &ThisClass::Count);
	Bow->OnArrowFired.AddDynamic(this, &ThisClass::Fired);
	Bow->OnDrawCancelled.AddDynamic(this, &ThisClass::Canceled);
	Bow->OnDryDrop.AddDynamic(this, &ThisClass::Dry);
	Bow->OnTensionChanged.AddUObject(this, &ThisClass::SyncTension);
	Player->OnPoseChanged.AddUObject(this, &ThisClass::SyncPose);
	Player->OnWound.AddUObject(this, &ThisClass::SyncWound);
	Player->Feel->OnCue.AddUObject(this, &ThisClass::ShowCue);
	Count(Bow->GetArrowCount());
	SyncTension();
	SyncPose();
	SyncWound();
	if (Mode.IsValid())
	{
		Mode->OnSectorCleared.AddDynamic(this, &ThisClass::Result);
		Mode->OnPlayerFailed.AddDynamic(this, &ThisClass::Result);
		Mode->OnObjectiveChanged.AddUObject(this, &ThisClass::SyncObjective);
		SyncObjective();
		if (Stats.bPlayerDead || Stats.bSectorCleared) Result(Stats);
	}
}

void UNockDisplay::NativeDestruct()
{
	if (Player.IsValid())
	{
		auto* Bow = Player->GetBowComponent();
		Bow->OnArrowCountChanged.RemoveAll(this);
		Bow->OnArrowFired.RemoveAll(this);
		Bow->OnDrawCancelled.RemoveAll(this);
		Bow->OnDryDrop.RemoveAll(this);
		Bow->OnTensionChanged.RemoveAll(this);
		Player->OnPoseChanged.RemoveAll(this);
		Player->OnWound.RemoveAll(this);
		Player->Feel->OnCue.RemoveAll(this);
	}
	if (Mode.IsValid())
	{
		Mode->OnSectorCleared.RemoveAll(this);
		Mode->OnPlayerFailed.RemoveAll(this);
		Mode->OnObjectiveChanged.RemoveAll(this);
	}
	Super::NativeDestruct();
}

void UNockDisplay::Count(int32 N) { Arrows = N; }
void UNockDisplay::Fired(AArrowProjectile*, float) { ShowCue(TEXT("RELEASE")); }
void UNockDisplay::Canceled() { ShowCue(TEXT("LET DOWN")); }
void UNockDisplay::Dry() { ShowCue(TEXT("DRY DROP")); }
void UNockDisplay::SyncPose() { Pose = Player->GetPose(); }
void UNockDisplay::SyncWound() { Wounded = Player->IsWounded(); }
void UNockDisplay::SyncObjective() { Stats = Mode->GetSectorStats(); }

void UNockDisplay::SyncTension()
{
	auto* Bow = Player->GetBowComponent();
	Draw = Bow->GetDrawAlpha();
	Arm = Bow->GetArmStamina();
	Breath = Bow->BreathRemaining();
	Holding = Bow->IsHoldingBreath();
	Fatigue = Bow->IsOverheld();
}

void UNockDisplay::ShowCue(FName Label)
{
	Cue = Label.ToString().ToUpper();
	CueTime = FPlatformTime::Seconds();
}

void UNockDisplay::Switch(ENockScreen Screen, bool Pop)
{
	if (Pop) Stack.Pop();
	else Stack.Add(Screen);
	Opened = FPlatformTime::Seconds();
	Selected = 0;
	auto* PC = GetOwningPlayer();
	const bool Menu = Stack.Last() == ENockScreen::Pause || Stack.Last() == ENockScreen::Settings;
	if (Menu || Screen == ENockScreen::Result) Player->InterruptInput();
	PC->SetPause(Menu);
	PC->bShowMouseCursor = Menu;
	SetVisibility(Menu ? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible);
	if (Menu)
	{
		PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(TakeWidget()));
		SetKeyboardFocus();
	}
	else PC->SetInputMode(FInputModeGameOnly());
	PlayUiSound(this, TEXT("/Game/Audio/SFX_UIClick.SFX_UIClick"), 0.55f);
}

void UNockDisplay::Result(const FSectorStats& Summary)
{
	Stats = Summary;
	Stack.SetNum(1);
	Switch(ENockScreen::Result);
}

void UNockDisplay::Back()
{
	if (Stack.Last() == ENockScreen::Result) return;
	Switch(ENockScreen::Pause, Stack.Num() > 1);
}

int32 UNockDisplay::RowCount() const { return Stack.Last() == ENockScreen::Settings ? 5 : 2; }

void UNockDisplay::Activate(int32 Direction)
{
	PlayUiSound(this, TEXT("/Game/Audio/SFX_UIClick.SFX_UIClick"), 0.65f);
	if (Stack.Last() == ENockScreen::Pause)
	{
		if (Selected == 0) Back();
		else Switch(ENockScreen::Settings);
		return;
	}
	auto* P = GetMutableDefault<UNockPreferences>();
	switch (Selected)
	{
	case 0: P->ShakeStrength = FMath::Clamp(P->ShakeStrength + Direction * .1f, 0.f, 1.f); break;
	case 1: P->bReduceFlashing ^= true; break;
	case 2: P->bReduceCameraMotion ^= true; break;
	case 3: P->MouseSensitivity = FMath::Clamp(P->MouseSensitivity + Direction * .05f, .1f, 3.f); break;
	default: Back(); return;
	}
	P->SaveConfig();
}

FReply UNockDisplay::NativeOnKeyDown(const FGeometry&, const FKeyEvent& Event)
{
	const FKey K = Event.GetKey();
	if (K == EKeys::Escape || K == EKeys::P) Back();
	else if (K == EKeys::Up || K == EKeys::Down)
	{
		Selected = (Selected + RowCount() + (K == EKeys::Up ? -1 : 1)) % RowCount();
		Player->Feel->TriggerFeedback(ENockTier::Small, {}, TEXT("Hover"));
		PlayUiSound(this, TEXT("/Game/Audio/SFX_UIHover.SFX_UIHover"), 0.45f);
	}
	else if (K == EKeys::Enter || K == EKeys::Right || K == EKeys::Left) Activate(K == EKeys::Left ? -1 : 1);
	return FReply::Handled();
}

namespace
{
	struct FNockLayout
	{
		FVector2D Size, Origin;
		float Scale;
		explicit FNockLayout(const FGeometry& G, int Rows) : Size(G.GetLocalSize())
		{
			Scale = FMath::Min(Size.X / 1920., Size.Y / 1080.);
			Origin = FVector2D(Size.X * .085, Size.Y * .52 - (Rows * 30 - 20) * Scale);
		}
	};
}

int32 UNockDisplay::Hover(const FGeometry& G, const FPointerEvent& Event)
{
	const FNockLayout Layout(G, RowCount());
	const FVector2D Local = (G.AbsoluteToLocal(Event.GetScreenSpacePosition()) - Layout.Origin) / Layout.Scale;
	const int Row = FMath::FloorToInt(Local.Y / 62);
	if (Row < 0 || Row >= RowCount() || Local.X < -20 || Local.X > 580) return 0;
	if (Row != Selected)
	{
		Player->Feel->TriggerFeedback(ENockTier::Small, {}, TEXT("Hover"));
		PlayUiSound(this, TEXT("/Game/Audio/SFX_UIHover.SFX_UIHover"), 0.40f);
	}
	Selected = Row;
	return Local.X < 410 ? -1 : 1;
}

FReply UNockDisplay::NativeOnMouseMove(const FGeometry& G, const FPointerEvent& Event)
{
	Hover(G, Event);
	return FReply::Handled();
}

FReply UNockDisplay::NativeOnMouseButtonDown(const FGeometry& G, const FPointerEvent& Event)
{
	const int Direction = Hover(G, Event);
	if (Direction && Event.GetEffectingButton() == EKeys::LeftMouseButton) Activate(Direction);
	return FReply::Handled();
}

int32 UNockDisplay::NativePaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Clip,
	FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool Enabled) const
{
	Layer = Super::NativePaint(Args, G, Clip, Out, Layer, Style, Enabled) + 1;
	if (!Player.IsValid()) return Layer;
	const FNockLayout L(G, RowCount());
	const float S = L.Scale;
	if (S <= 0) return Layer;
	const FVector2D Size = L.Size / S, Center = Size * .5;
	const double Now = FPlatformTime::Seconds();

	// Colors pulled directly from the overcast ravine & brass bracer studs (no generic SaaS neon/moss boxes).
	const FLinearColor Bone(.91f, .89f, .82f, .92f);
	const FLinearColor DimBone(.91f, .89f, .82f, .28f);
	const FLinearColor Brass(.76f, .58f, .30f, .95f);
	const FLinearColor Fog(.64f, .69f, .68f, .76f);
	const FLinearColor Ink(.015f, .022f, .022f, .82f);
	const FLinearColor Veil(.012f, .016f, .016f, .76f);

	auto Box = [&](FVector2D P, FVector2D Dimensions, FLinearColor Color, int32 Z = 0)
	{
		FSlateDrawElement::MakeBox(Out, Layer + Z, G.ToPaintGeometry(FVector2f(Dimensions * S), FSlateLayoutTransform(FVector2f(P * S))),
			FCoreStyle::Get().GetBrush("WhiteBrush"), ESlateDrawEffect::None, Color);
	};
	auto Line = [&](FVector2D A, FVector2D B, float Width, FLinearColor Color, int32 Z = 0)
	{
		FSlateDrawElement::MakeLines(Out, Layer + Z, G.ToPaintGeometry(), {FVector2f(A * S), FVector2f(B * S)},
			ESlateDrawEffect::None, Color, true, Width * S);
	};
	auto Label = [&](FVector2D P, const FString& Str, float Points = 15, double Anchor = 0., FLinearColor Color = FLinearColor(.91f, .89f, .82f, .92f), bool bShadow = true)
	{
		auto Font = FCoreStyle::GetDefaultFontStyle("Regular", FMath::Max(1, FMath::RoundToInt(Points * S)));
		const FVector2D Bounds = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Str, Font);
		const FVector2D Pos = P * S - Bounds * FVector2D(Anchor, .5);
		if (bShadow)
		{
			FSlateDrawElement::MakeText(Out, Layer, G.ToPaintGeometry(FVector2f(Bounds), FSlateLayoutTransform(FVector2f(Pos + FVector2D(1.5f * S, 1.5f * S)))),
				Str, Font, ESlateDrawEffect::None, FLinearColor(0.f, 0.f, 0.f, .65f * Color.A));
		}
		FSlateDrawElement::MakeText(Out, Layer + 1, G.ToPaintGeometry(FVector2f(Bounds), FSlateLayoutTransform(FVector2f(Pos))),
			Str, Font, ESlateDrawEffect::None, Color);
	};
	auto Bold = [&](FVector2D P, const FString& Str, float Points = 16, double Anchor = 0., FLinearColor Color = FLinearColor(.91f, .89f, .82f, .92f))
	{
		auto Font = FCoreStyle::GetDefaultFontStyle("Bold", FMath::Max(1, FMath::RoundToInt(Points * S)));
		const FVector2D Bounds = FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Str, Font);
		const FVector2D Pos = P * S - Bounds * FVector2D(Anchor, .5);
		FSlateDrawElement::MakeText(Out, Layer, G.ToPaintGeometry(FVector2f(Bounds), FSlateLayoutTransform(FVector2f(Pos + FVector2D(1.5f * S, 1.5f * S)))),
			Str, Font, ESlateDrawEffect::None, FLinearColor(0.f, 0.f, 0.f, .65f * Color.A));
		FSlateDrawElement::MakeText(Out, Layer + 1, G.ToPaintGeometry(FVector2f(Bounds), FSlateLayoutTransform(FVector2f(Pos))),
			Str, Font, ESlateDrawEffect::None, Color);
	};

	const auto Screen = Stack.Last();
	if (Screen != ENockScreen::Play)
	{
		const float U = FMath::Clamp(float(Now - Opened) * 6.f, 0.f, 1.f);
		const float Ease = 1.f - FMath::Cube(1.f - U);
		// Full-bleed smoky veil directly over live frozen bodycam frame (no sidebar card).
		Box({}, Size, FLinearColor(Veil.R, Veil.G, Veil.B, Veil.A * Ease), 0);
		const FVector2D Start = L.Origin / S;
		const bool ResultScreen = Screen == ENockScreen::Result;
		const bool Settings = Screen == ENockScreen::Settings;
		const FString Heading = ResultScreen ? (Stats.bPlayerDead ? TEXT("SIGNAL LOST") : TEXT("CLEARED")) :
			Settings ? TEXT("SETTINGS") : TEXT("PAUSED");

		Bold(Start + FVector2D(0, -108), Heading, 56, 0, Bone);
		Box(Start + FVector2D(0, -54), {420. * Ease, 1}, FLinearColor(Brass.R, Brass.G, Brass.B, .65f), 1);

		if (ResultScreen)
		{
			const TCHAR* Headers[] = {TEXT("TIME"), TEXT("SHOTS"), TEXT("HITS"), TEXT("SILENT")};
			const FString Values[] = {
				FString::Printf(TEXT("%02d:%02d"), int(Stats.ElapsedTimeSec) / 60, int(Stats.ElapsedTimeSec) % 60),
				FString::Printf(TEXT("%d"), Stats.ShotsFired),
				FString::Printf(TEXT("%d"), Stats.ShotsHit),
				FString::Printf(TEXT("%d"), Stats.StealthTakedowns)};
			for (int I = 0; I < 4; ++I)
			{
				Label(Start + FVector2D(158 * I, -12), Headers[I], 13, 0, Fog);
				Bold(Start + FVector2D(158 * I, 24), Values[I], 30, 0, Bone);
			}
			Box(Start + FVector2D(0, 74), {520, 1}, FLinearColor(Bone.R, Bone.G, Bone.B, .18f), 1);
			Label(Start + FVector2D(0, 112), TEXT("R    Restart"), 16, 0, Brass);
			return Layer + 2;
		}

		const auto* P = GetDefault<UNockPreferences>();
		const TCHAR* Names[] = {TEXT("Camera Shake"), TEXT("Reduce Flashing"), TEXT("Reduce Motion"), TEXT("Sensitivity"), TEXT("Back")};
		const FString Values[] = {
			FString::Printf(TEXT("%d%%"), FMath::RoundToInt(P->ShakeStrength * 100)),
			P->bReduceFlashing ? TEXT("On") : TEXT("Off"),
			P->bReduceCameraMotion ? TEXT("On") : TEXT("Off"),
			FString::Printf(TEXT("%.2f"), P->MouseSensitivity)};
		for (int I = 0; I < RowCount(); ++I)
		{
			const FVector2D Row = Start + FVector2D(0, 62 * I);
			const bool Active = Selected == I;
			if (Active)
			{
				// Clean 16px brass lead tick & subtle hairline underline — zero filled pill bar.
				Box(Row + FVector2D(-26, -1), {16, 2}, Brass, 1);
				Box(Row + FVector2D(0, 26), {460, 1}, FLinearColor(Brass.R, Brass.G, Brass.B, .35f), 1);
			}
			else
			{
				Box(Row + FVector2D(0, 26), {460, 1}, FLinearColor(Bone.R, Bone.G, Bone.B, .09f), 1);
			}
			Bold(Row, Settings ? Names[I] : (I ? TEXT("Settings") : TEXT("Resume")), 22, 0, Active ? Bone : Fog);
			if (Settings && I < 4)
			{
				Label(Row + FVector2D(432, 0), FString::Printf(TEXT("<  %s  >"), *Values[I]), 18, .5, Active ? Brass : Fog);
			}
		}
		Label(Start + FVector2D(0, 62 * RowCount() + 42), TEXT("↑↓ Move    Enter / ←→ Change    Esc Back"), 13, 0, Fog);
		return Layer + 2;
	}

	// ---- LIVE BODYCAM DIEGETIC OVERLAY (ZERO BOXES, ZERO PROGRESS BARS, ZERO PILLS) ----
	FVector4 Safe, Spill;
	FVector2D SafeScale;
	UWidgetBlueprintLibrary::GetSafeZonePadding(this, Safe, SafeScale, Spill);
	int32 W, H;
	GetOwningPlayer()->GetViewportSize(W, H);
	if (!W || !H) return Layer;
	const FVector2D Pixel = Size / FVector2D(W, H);
	const FVector2D Margin = Size * .042;
	const FVector2D TL = Margin + FVector2D(Safe.X, Safe.Y) * Pixel;
	const FVector2D BR = Size - Margin - FVector2D(Safe.Z, Safe.W) * Pixel;

	// Top-left: quiet raw camera stamp (single dot + fraction, zero card).
	Box(TL + FVector2D(0, -3), {6, 6}, Stats.RemainingArchers > 0 ? Brass : Fog, 1);
	if (Stats.TotalArchers)
	{
		Bold(TL + FVector2D(16, 0), FString::Printf(TEXT("%02d / %02d"), Stats.RemainingArchers, Stats.TotalArchers), 16, 0, Bone);
	}
	else
	{
		Label(TL + FVector2D(16, 0), TEXT("RANGE"), 14, 0, Fog);
	}

	// Bottom-left: bare posture word + hairline rule only when stealthy/crouched.
	const FVector2D StancePos(TL.X, BR.Y - 4);
	const FString StanceTxt = Pose.bConcealed ? TEXT("HIDDEN") : Pose.bSprint ? TEXT("SPRINT") : Pose.bCrouch ? TEXT("CROUCH") : TEXT("STAND");
	Label(StancePos, StanceTxt, 14, 0, Pose.bConcealed ? Brass : Fog);
	if (Pose.bConcealed || Pose.bCrouch)
	{
		Box(StancePos + FVector2D(0, 12), {Pose.bConcealed ? 52. : 34., 1.5}, Pose.bConcealed ? Brass : Bone, 1);
	}
	if (Wounded)
	{
		Bold(StancePos + FVector2D(0, -26), TEXT("WOUNDED"), 14, 0, Brass);
	}

	// Bottom-right signature element: physical quiver arrow ticks (pixel-snapped, zero bars, zero card).
	const int32 MaxTicks = FMath::Max(10, Arrows);
	const float TickStep = FMath::Max(5.f, FMath::RoundToFloat(7.f * S)) / S;
	const float TickW = FMath::Max(1.f, FMath::RoundToFloat(2.f * S)) / S;
	const float TallyW = (MaxTicks - 1) * TickStep;
	const FVector2D QuiverRight(FMath::RoundToFloat((BR.X - 18.f) * S) / S, BR.Y - 4);
	for (int32 I = 0; I < MaxTicks; ++I)
	{
		const bool HasArrow = I < Arrows;
		const float X = QuiverRight.X - (MaxTicks - 1 - I) * TickStep;
		const float Hgt = HasArrow ? 20.f : 9.f;
		Box({X, QuiverRight.Y - Hgt * .5f}, {TickW, Hgt}, HasArrow ? Bone : DimBone, 1);
		if (HasArrow)
		{
			Box({X - TickW * .25f, QuiverRight.Y - Hgt * .5f - 2.f}, {TickW * 1.5f, 2.f}, FLinearColor(Bone.R, Bone.G, Bone.B, .65f), 1);
		}
	}
	Bold({QuiverRight.X - TallyW - 18, QuiverRight.Y}, FString::Printf(TEXT("%02d"), Arrows), 22, 1.0, Arrows > 0 ? Bone : Brass);

	// Single hairline tension indicator rises beside the quiver ticks ONLY while drawing/fatigued.
	if (Draw > 0.01f || Arm < 0.99f)
	{
		const float BarH = 38.f;
		const FVector2D Base(BR.X - 4, BR.Y + 6);
		Box({Base.X, Base.Y - BarH}, {2.f, BarH}, DimBone, 0);
		Box({Base.X, Base.Y - BarH * Draw}, {2.f, BarH * Draw}, Fatigue ? Brass : (Holding ? Fog : Bone), 1);
	}

	// Context prompt: bare text directly under center sight.
	if (Pose.Prompt != ENockPrompt::None)
	{
		const FVector2D P(Center.X, BR.Y - 82);
		const FString Text = Pose.Prompt == ENockPrompt::Retrieve ? TEXT("E   Retrieve arrow") : TEXT("F   Takedown");
		Bold(P, Text, 16, .5, Bone);
		Box(P + FVector2D(-58, 15), {116, 1}, FLinearColor(Brass.R, Brass.G, Brass.B, .75f), 1);
	}

	// Transient action cue floating quietly below center.
	if (Now - CueTime < .80)
	{
		const float U = FMath::Clamp(float(Now - CueTime) / .80f, 0.f, 1.f);
		const FVector2D P(Center.X, BR.Y - 36 - 10 * U);
		Label(P, Cue, 13, .5, FLinearColor(Bone.R, Bone.G, Bone.B, (1.f - U) * .85f));
	}

	// Center aim reticle (clean physical pin + converging draw brackets).
	FVector2D ScreenPoint;
	if (!GetOwningPlayer()->ProjectWorldLocationToScreen(Player->AimPoint(1200.), ScreenPoint, true)) return Layer + 2;
	FVector2D C = ScreenPoint * Pixel;
	C.X = FMath::Clamp(C.X, TL.X + 38, BR.X - 38);
	C.Y = FMath::Clamp(C.Y, TL.Y + 38, BR.Y - 38);
	auto Stroke = [&](FVector2D A, FVector2D B, FLinearColor Col = FLinearColor(.91f, .89f, .82f, .92f))
	{
		Line(C + A, C + B, 3.2f, Ink, 0);
		Line(C + A, C + B, 1.5f, Col, 1);
	};

	if (Pose.bKnife)
	{
		Stroke({-7, 7}, {7, -7});
	}
	else if (!Arrows)
	{
		Stroke({-6, -6}, {6, 6}, Brass);
		Stroke({-6, 6}, {6, -6}, Brass);
	}
	else
	{
		const float Gap = 19.f - 10.f * Draw;
		const FLinearColor PinCol = Fatigue ? Brass : Bone;
		if (CVarRecurve.GetValueOnGameThread())
		{
			for (FVector2D D : {FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1)})
			{
				const FVector2D End = D * (Gap + 5);
				Stroke(D * (Gap - 3), End, PinCol);
			}
		}
		else
		{
			Box(C - FVector2D(2.5, 2.5), {5, 5}, Ink, 0);
			Box(C - FVector2D(1.25, 1.25), {2.5, 2.5}, PinCol, 1);
			if (Draw > 0.02f)
			{
				// Two lean vertical bow-gap brackets converging inward as you reach anchor.
				const float Hgt = 7.f + 5.f * (1.f - Draw);
				Stroke({-Gap, -Hgt}, {-Gap, Hgt}, PinCol);
				Stroke({Gap, -Hgt}, {Gap, Hgt}, PinCol);
			}
		}
		if (Fatigue) { Stroke({-5, -20}, {0, -26}, Brass); Stroke({0, -26}, {5, -20}, Brass); }
		if (Holding) { Stroke({-14, 0}, {-8, 0}, Fog); Stroke({8, 0}, {14, 0}, Fog); }
	}
	return Layer + 2;
}
