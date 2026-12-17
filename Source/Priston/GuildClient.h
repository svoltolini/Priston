#pragma once
#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
#include "Interfaces/IHttpRequest.h"
// One local controller, one authenticated request in flight. The server owns
// movement, timers, inventory and settlement. A fresh controller reads state.
struct FGuildClient : TSharedFromThis<FGuildClient>
{
    static TSharedPtr<FGuildClient> Open();
    void Tick(class AMarketController& Owner,float Delta);
    void Key(FKey Key);
    void Draw(struct FAtlasCanvas& View);
private:
    void Send();
    void Receive(FHttpRequestPtr Request,FHttpResponsePtr Response,bool Success);
    FString Profile,Token,Pending,Queued,Message,Endpoint;
    TSharedPtr<class FJsonObject> State;
    double Poll=0,InputAt=0;
    bool Waiting=false,Loading=false,Disconnected=false;
    int Site=0,Good=0,Price=2,Placed=-999,Look=-1;
};
#endif
