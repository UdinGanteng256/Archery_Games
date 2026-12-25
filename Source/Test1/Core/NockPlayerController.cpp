#include "NockPlayerController.h"
#include "PlayerArcheryCharacter.h"

void ANockPlayerController::FlushPressedKeys()
{
	if (auto* Archer = Cast<APlayerArcheryCharacter>(GetPawn())) Archer->InterruptInput();
	Super::FlushPressedKeys();
}
