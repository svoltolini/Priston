#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Waylight.generated.h"

// Single-player practice purse. Travelling between maps retains the lesson.
// Starting a new game instance gives the traveller a fresh purse.
UCLASS()
class PRISTON_API UWaylightSession : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    bool Learned() const { return bLearned; }
    bool Charged() const { return bCharged; }
    int Coins() const { return Copper; }
    int Bottles() const { return Draughts; }
    bool CanRest() const { return bLearned && !bCharged && !Copper && !Draughts; }
    void Teach()
    {
        if(!bLearned || CanRest()) bCharged=true;
        bLearned=true;
    }
    bool Buy()
    {
        if(!Copper) return false;
        --Copper;
        ++Draughts;
        return true;
    }
    bool Drink()
    {
        if(!bLearned || bCharged || !Draughts) return false;
        --Draughts;
        bCharged=true;
        return true;
    }
    bool SpendMana()
    {
        if(!bLearned || !bCharged) return false;
        bCharged=false;
        return true;
    }
private:
    bool bLearned=false, bCharged=false;
    int Copper=2, Draughts=0;
};

enum class EWaylightAction : uint8
{
    None, Teach, Practise, Buy, Drink, Choose, Fountain, Gate, FindTeacher, FindMerchant
};
