#pragma once
#include "CoreMinimal.h"

#if UE_BUILD_DEVELOPMENT
#include "ProfilingDebugging/CsvProfiler.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
CSV_DECLARE_CATEGORY_EXTERN(Priston);
#define PRISTON_PERF_SCOPE(Name) \
    TRACE_CPUPROFILER_EVENT_SCOPE(Priston_##Name); \
    CSV_SCOPED_TIMING_STAT(Priston,Name)
#else
#define PRISTON_PERF_SCOPE(Name)
#endif

#if UE_BUILD_DEVELOPMENT
class AMarketController;
class AMarketSquare;

// Enabled only in a standalone Development process with -PristonPerf.
namespace PristonPerf
{
    void Start();
    void Observe(AMarketController& Controller, int Stage, int Phase, int Page, bool Travelling);
    void Street(AMarketSquare& Town, int Room, bool Before);
    bool HoldingExit(float Elapsed);
    void Scene(int Index);
}
#endif
