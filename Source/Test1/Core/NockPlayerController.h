#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "NockPlayerController.generated.h"

UCLASS()
class ANockPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	virtual void FlushPressedKeys() override;
};
