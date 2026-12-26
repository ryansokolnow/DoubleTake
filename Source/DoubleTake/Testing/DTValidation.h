#pragma once
#include "CoreMinimal.h"
struct FDTParty;

struct FDTValidation
{
    static TSharedPtr<FDTValidation> Create(FDTParty& Party);
    void Tick(FDTParty& Party, float Dt);
    int32 Stage = 0;
    FString Suite;
    float At = 0;
    double Started = 0;
    int32 Failures = 0;
    int32 Checks = 0;
    int32 Wins = 0;
    int32 Iterations = 0;
    void Expect(bool Value, const FString& What);
};
