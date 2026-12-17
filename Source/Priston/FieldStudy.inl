// One moving circuit per launch. Set up at the first waypoint, then use normal
// navigation and movement, including the last leg back to the starting point.
static const int Circuit=[] { int Id=-1; FParse::Value(FCommandLine::Get(),TEXT("ValeCircuit="),Id); return Id; }();
if(bInVale && Circuit>=0)
{
    if(Circuit>8) { Fail(TEXT("Vale circuit index")); return; }
    constexpr int Base=300;
    static TArray<FVector> Stops;
    if(!Stage)
    {
        if(Hunt->Models.Num()!=Sites().Num()) { Fail(TEXT("circuit population")); return; }
        if(Circuit<5)
        {
            int First=0;
            for(int I=0;I<Circuit;++I) First+=Laps()[I].Kinds.Num();
            for(int I=0;I<Laps()[Circuit].Kinds.Num();++I) Stops.Add(Sites()[First+I].P);
        }
        else if(Circuit==5)
        {
            for(double X : {24000.,12000.,0.,-5500.,-13600.,-5500.,0.,12000.})
                Stops.Emplace(X,0,Height(X,0));
        }
        else
        {
            const double Decks[]={-9600,0,9800};
            const double Y=Decks[Circuit-6];
            for(double Side:{-940.,940.}) Stops.Emplace(Brook(Y)+Side,Y,0);
        }
        Stops.Add(FVector(Stops[0]));
        Cancel();
        Player->GetCharacterMovement()->StopMovementImmediately();
        Player->SetActorLocation(Stops[0]+FVector(0,0,99),false,nullptr,ETeleportType::TeleportPhysics);
        Next(Base);
        return;
    }
    if(!Path.IsEmpty() || Player->GetVelocity().Size2D()>2) return;
    const int Leg=Stage-Base;
    if(!Stops.IsValidIndex(Leg) || FVector::Dist2D(Player->GetActorLocation(),Stops[Leg])>110)
        { Fail(TEXT("circuit arrival")); return; }
    if(Leg+1==Stops.Num())
    {
        int W,H;
        GetViewportSize(W,H);
        UE_LOG(LogTemp,Display,TEXT("PristonTour PASS %dx%d Vale circuit=%d legs=%d"),W,H,Circuit,Leg);
        bTour=false;
        FPlatformMisc::RequestExit(false);
        return;
    }
    const FVector Aim=Stops[Leg+1];
    Player->Orbit((Aim-Stops[Leg]).Rotation().Yaw-Player->Heading(),0);
    GoTo(Aim,false);
    if(Path.IsEmpty()) { Fail(TEXT("circuit path")); return; }
    Next(Stage+1);
    return;
}

// Replay the seven local Vale landscape review cameras. Separate from the moving road test.
if(bInVale && FParse::Param(FCommandLine::Get(),TEXT("FieldStudy")))
{
    struct FSiteView { const TCHAR* Name; FVector Eye, Focus; float Lens; };
    const FSiteView Locations[]={
        {TEXT("EastBell"),{24620,0,475},{22600,0,20},74},
        {TEXT("Road"),{14600,-100,235},{9200,100,100},68},
        {TEXT("Pear"),{20800,-3100,340},{19700,-6900,250},62},
        {TEXT("Brook"),{-4200,1500,330},{-5000,0,10},63},
        {TEXT("Ridge"),{-20400,-15500,500},{-4500,-4900,200},64},
        {TEXT("Canopy"),{19870,-918,231},{15900,-200,120},63},
        {TEXT("PearCross"),{15600,-7800,200},{20800,-6700,230},60}
    };
    constexpr int Warm=96, Samples=240;
    static int Frame=0;
    const int Index=Frame/(Warm+Samples);
    if(Index==UE_ARRAY_COUNT(Locations))
    {
        int W,H;
        GetViewportSize(W,H);
        UE_LOG(LogTemp,Display,TEXT("PristonTour PASS %dx%d Vale landscape"),W,H);
        bTour=false;
        FPlatformMisc::RequestExit(false);
        return;
    }
    const auto& V=Locations[Index];
    const int Local=Frame%(Warm+Samples);
    if(!Portrait)
    {
        Portrait=GetWorld()->SpawnActor<ACameraActor>();
        Portrait->GetCameraComponent()->bConstrainAspectRatio=false;
        SetViewTarget(Portrait);
    }
    const FVector Eye=V.Eye+FVector(0,0,Height(V.Eye.X,V.Eye.Y));
    const FVector Focus=V.Focus+FVector(0,0,Height(V.Focus.X,V.Focus.Y));
    if(!Local)
    {
        Elapsed=.5f; // Apply the tour watchdog separately to each pan.
        Player->SetActorLocation(FVector(Eye.X,Eye.Y,Height(Eye.X,Eye.Y)+99),false,nullptr,ETeleportType::TeleportPhysics);
        Portrait->GetCameraComponent()->SetFieldOfView(V.Lens);
        PlayerCameraManager->SetGameCameraCutThisFrame();
        UE_LOG(LogTemp,Display,TEXT("PerfSite %s frame=%llu"),V.Name,GFrameCounter);
    }
    Stage=1000+2*Index+int(Local>=Warm);
    const FVector Offset=FVector(0,155,0).RotateAngleAxis((Focus-Eye).Rotation().Yaw,FVector::UpVector)*
        FMath::Sin(Local*2.*UE_DOUBLE_PI/Samples);
    Portrait->SetActorLocationAndRotation(Eye+Offset,(Focus-Eye-Offset).Rotation());
    if(Local==Warm+30) Shot(V.Name);
    ++Frame;
    return;
}
