#pragma once
#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "DTHUD.generated.h"

UCLASS()
class ADTHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
