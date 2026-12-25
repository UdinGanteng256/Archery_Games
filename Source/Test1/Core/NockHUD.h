#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Blueprint/UserWidget.h"
#include "Test1GameMode.h"
#include "PlayerArcheryCharacter.h"
#include "NockHUD.generated.h"

class AArrowProjectile;
enum class ENockScreen : uint8 { Play, Pause, Settings, Result };

UCLASS()
class TEST1_API UNockDisplay : public UUserWidget
{
	GENERATED_BODY()
public:
	UNockDisplay(const FObjectInitializer& Init);
	void Back();
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual int32 NativePaint(const FPaintArgs&, const FGeometry&, const FSlateRect&, FSlateWindowElementList&, int32, const FWidgetStyle&, bool) const override;
	virtual FReply NativeOnKeyDown(const FGeometry&, const FKeyEvent&) override;
	virtual FReply NativeOnMouseMove(const FGeometry&, const FPointerEvent&) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry&, const FPointerEvent&) override;
private:
	friend struct FNockGymCheck;
	UPROPERTY() TMap<FName, TObjectPtr<UTexture2D>> Icons;
	TWeakObjectPtr<APlayerArcheryCharacter> Player;
	TWeakObjectPtr<ATest1GameMode> Mode;
	TArray<ENockScreen> Stack{ENockScreen::Play};
	int32 Selected = 0, Arrows = 0;
	double Opened = 0, CueTime = -10;
	FString Cue;
	FSectorStats Stats;
	FNockPose Pose;
	bool Wounded = false, Holding = false, Fatigue = false;
	float Draw = 0, Arm = 1, Breath = 1;

	void SyncPose();
	void SyncTension();
	void SyncWound();
	void SyncObjective();
	void ShowCue(FName Label);
	void Switch(ENockScreen Screen, bool Pop = false);
	void Activate(int32 Direction);
	int32 RowCount() const;
	int32 Hover(const FGeometry&, const FPointerEvent&);
	UFUNCTION() void Count(int32 N);
	UFUNCTION() void Fired(AArrowProjectile* Arrow, float Energy);
	UFUNCTION() void Canceled();
	UFUNCTION() void Dry();
	UFUNCTION() void Result(const FSectorStats& Summary);
};

UCLASS()
class TEST1_API ANockHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	void TogglePause();
private:
	friend struct FNockGymCheck;
	UFUNCTION() void AttachDisplay(APawn* OldPawn, APawn* NewPawn);
	UPROPERTY() TObjectPtr<UNockDisplay> Display;
};
