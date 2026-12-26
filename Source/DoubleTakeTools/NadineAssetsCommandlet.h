#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "NadineAssetsCommandlet.generated.h"

/** Reproducible, editor-only authoring of the level, textures and parent materials. */
UCLASS()
class UNadineAssetsCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UNadineAssetsCommandlet();
    virtual int32 Main(const FString& Params) override;
};
