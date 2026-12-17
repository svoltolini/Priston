#pragma once

#if !UE_BUILD_SHIPPING
#include "DynamicRHI.h"
#include "RenderTimer.h"
#include "RHIStats.h"
#include "UObject/UObjectIterator.h"

// One log row per group of frames. No screenshots, readbacks or render fences.
// UI time is game-thread Canvas submission. GPU cycles are delayed RHI data.
struct FAtlasStats
{
    struct FSample { double Ms,Game,Render,GPU,UI; int Draws,Page; };
    TArray<FSample> Frames;
    double Last=0;
    int Batch=0;
    void Frame(double Start,int Page,FIntPoint Size,int Graphics)
    {
        const double End=FPlatformTime::Seconds();
        if(Last) Frames.Add(FSample{(Start-Last)*1000,
            FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),
            FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),(End-Start)*1000,GNumDrawCallsRHI[0],Page});
        Last=Start;
        if(Frames.Num()<30) return;
        FString Row;
        for(auto& V:Frames) Row+=FString::Printf(TEXT(" %d,%.3f,%.3f,%.3f,%.3f,%.3f,%d"),V.Page,V.Ms,V.Game,V.Render,V.GPU,V.UI,V.Draws);
        UE_LOG(LogTemp,Display,TEXT("AtlasTime %d %dx%d %d%s"),Batch,Size.X,Size.Y,Graphics,*Row);
        if(!(Batch++%10))
        {
            int Count=0;
            for(TObjectIterator<UTexture2D> It;It;++It) ++Count;
            UE_LOG(LogTemp,Display,TEXT("AtlasMemory %d objects=%d textures=%d rssMB=%.1f"),
                Batch,GUObjectArray.GetObjectArrayNumMinusAvailable(),Count,FPlatformMemory::GetStats().UsedPhysical/1048576.);
        }
        Frames.Reset();
    }
};
#endif
