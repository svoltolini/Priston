// Included only in the development tour, before recording enables fixed time.
const bool VerboseBench=FParse::Param(FCommandLine::Get(),TEXT("MonsterBench"));
if(VerboseBench
#if UE_BUILD_DEVELOPMENT
   || FParse::Param(FCommandLine::Get(),TEXT("FightStudy"))
#endif
)
{
    static const TCHAR* Names[]={TEXT("Field"),TEXT("Solo"),TEXT("Three"),TEXT("Five"),TEXT("Starfall"),TEXT("Wyrm"),TEXT("Boundary")};
    static double Last=0,Start=0;
    static int Scene=0;
    static bool SentStars=false;
    const double Now=FPlatformTime::Seconds();
    if(!Start || Now-Start>4.1)
    {
        if(Start) ++Scene;
        int W,H;
        GetViewportSize(W,H);
        if(Scene==UE_ARRAY_COUNT(Names))
        {
            UE_LOG(LogTemp,Display,TEXT("PristonTour PASS %dx%d monster benchmark"),W,H);
            bTour=false;
            FPlatformMisc::RequestExit(false);
            return;
        }
        Cancel();
        const int Den=Scene==5?66:0;
        FVector P=Scene==0?Bell:Scene==6?Clearings[2].Centre()+FVector(5600,0,0):
            Scene==2?Clearings[0].Centre()+FVector(480,0,0):
            Scene==3 || Scene==4?Clearings[2].Centre()+FVector(330,0,0):
            Sites()[Den].P+FVector(Scene==1?380:500,0,0);
        Player->GetCharacterMovement()->StopMovementImmediately();
        Player->SetActorLocationAndRotation(FVector(P.X,P.Y,Height(P.X,P.Y)+99),FRotator(0,180,0),false,nullptr,ETeleportType::TeleportPhysics);
        Player->Orbit(180-Player->Heading(),-34-Player->Tilt());
        Player->Zoom((Player->Distance()-860.f)/95.f);
        Hunt->HP=Life(Hunt->Level);
        if(Scene==1 || Scene==5) ChooseSite(Den);
        int Visible=0,Hidden=0,Sections=0;
        for(auto Weak:Hunt->Models)
        {
            const auto* DenBody=Cast<UDenMesh>(Weak.Get());
            if(!DenBody) continue;
            if(!DenBody->IsVisible()) { ++Hidden; continue; }
            ++Visible;
            Sections+=DenBody->GetNumMaterials();
        }
        UE_LOG(LogTemp,Display,TEXT("DenBoundary previous=%d visible=%d hidden=%d slots=%d"),Scene-1,Visible,Hidden,Sections);
#if UE_BUILD_DEVELOPMENT
        PristonPerf::Scene(Scene);
#endif
        Start=Last=Now;
        UE_LOG(LogTemp,Display,TEXT("DenBench %dx%d %s pack=%d/%d/%d"),W,H,Names[Scene],Hunt->Packs[0].Size,Hunt->Packs[1].Size,Hunt->Packs[2].Size);
    }
    else if(Now-Start>.6)
    {
        if(Scene==4 && !SentStars && Now-Start>.94)
        {
            Hunt->CastStarfall(*Player);
            SentStars=true;
            UE_LOG(LogTemp,Display,TEXT("DenBench stars=%d"),Hunt->Stars.Num());
        }
        if(VerboseBench) UE_LOG(LogTemp,Display,TEXT("DenFrame %s %.3f %.3f %.3f %.3f %d %d"),Names[Scene],(Now-Last)*1000.,
            FPlatformTime::ToMilliseconds(GGameThreadTime),FPlatformTime::ToMilliseconds(GRenderThreadTime),
            FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),GNumDrawCallsRHI[0],GNumPrimitivesDrawnRHI[0]);
    }
    Last=Now;
    return;
}
