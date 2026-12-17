#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "Misc/App.h"

class FPristonGameModule final : public FDefaultGameModuleImpl
{
public:
    virtual void StartupModule() override
    {
        FDefaultGameModuleImpl::StartupModule();
#if UE_BUILD_DEVELOPMENT && !WITH_EDITOR
        // UE 5.9's offline mixer takes its interval from the current delta
        // while initialising, before the first fixed game tick. Seed it with
        // the same rate the packaged capture explicitly requested.
        const TCHAR* Cmd=FCommandLine::Get();
        float Rate=0;
        if(FParse::Param(Cmd,TEXT("PristonTour")) && FParse::Param(Cmd,TEXT("DeterministicAudio")) &&
           FParse::Param(Cmd,TEXT("UseFixedTimeStep")) && FParse::Param(Cmd,TEXT("MixProof")) &&
           FParse::Value(Cmd,TEXT("FPS="),Rate) && Rate>=1.f && Rate<=240.f)
        {
            FApp::SetDeltaTime(1./Rate);
            UE_LOG(LogTemp,Display,TEXT("MIX_CLOCK requested_hz=%.3f startup_delta=%.8f"),Rate,FApp::GetDeltaTime());
        }
#endif
    }
};
IMPLEMENT_PRIMARY_GAME_MODULE(FPristonGameModule, Priston, "Priston");
