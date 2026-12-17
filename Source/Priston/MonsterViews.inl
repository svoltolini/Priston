// -ValeWalk -ValeReel -DenViews -UseFixedTimeStep -FPS=30
// Record the actual bone transforms alongside three camera views per species.
if(FParse::Param(FCommandLine::Get(),TEXT("DenViews")))
{
    static int Kind=1,Step=0;
    if(Kind>BellThief)
    {
        int W,H;
        GetViewportSize(W,H);
        UE_LOG(LogTemp,Display,TEXT("PristonTour PASS %dx%d den views"),W,H);
        bTour=false;
        FPlatformMisc::RequestExit(false);
        return;
    }
    const int I=Sites().IndexOfByPredicate([](const FSite& S){ return S.Kind==Kind && S.Pack==INDEX_NONE; });
    if(!Hunt->Available(I)) { Fail(TEXT("view missing")); return; }
    auto* Model=Cast<UDenMesh>(Hunt->Models[I].Get());
    if(!Model) { Fail(TEXT("view layout")); return; }
    const auto& A=Hunt->Animals[I];
    const double Size=Sites()[I].Species().Size;
    if(!Step)
    {
        if(Kind==1)
        {
            Portrait=GetWorld()->SpawnActor<ACameraActor>();
            Portrait->GetCameraComponent()->bConstrainAspectRatio=false;
            Portrait->GetCameraComponent()->FieldOfView=52;
            SetViewTarget(Portrait);
            GetHUD()->bShowHUD=false;
        }
        Cancel();
        const FVector P=Sites()[I].P+FVector(830,0,0);
        Player->GetCharacterMovement()->StopMovementImmediately();
        Player->SetActorLocation(FVector(P.X,P.Y,Height(P.X,P.Y)+99),false,nullptr,ETeleportType::TeleportPhysics);
        Model->StartPatrol((Kind==1?2.4f:2.42f+.36f*(I%6))-.45f);
    }
    const FVector Centre=Model->GetComponentLocation()+FVector(0,0,.48*Size);
    const FVector Eye=Centre+FRotator(0,A.Yaw+(Step<25?12:Step<55?88:169),0).Vector()*
        ((Kind==Rare?2.99:2.46)*Size)+FVector(0,0,.37*Size);
    Portrait->SetActorLocationAndRotation(Eye,(Centre-Eye).Rotation());
    if(Step==12 || Step==48 || Step==74)
    {
        const FString Label=FString::Printf(TEXT("ValeDen%02d_%d.png"),Kind,Step);
        FScreenshotRequest::RequestScreenshot(Label,false,false);
    }
    if(Step>=5)
    {
        for(const TCHAR* Bone:{TEXT("FootR"),TEXT("FootL"),TEXT("HindFootR"),TEXT("HindFootL"),
            TEXT("FrontFootR"),TEXT("FrontFootL"),TEXT("RightFoot"),TEXT("LeftFoot")})
        {
            if(Model->GetBoneIndex(Bone)==INDEX_NONE) continue;
            const FVector B=Model->GetSocketLocation(Bone);
            UE_LOG(LogTemp,Display,TEXT("DenSole %d %s %d %d %.3f %.4f %.4f %.4f %.4f %.4f %d"),
                Kind,Bone,Step,Model->ActionStart(),Model->ActionFrame(),B.X,B.Y,B.Z,Height(B.X,B.Y),
                Model->GetUpVector().Z,Model->GetPredictedLODLevel());
        }
    }
    if(++Step>=int(57+60*Den::Bodies[Kind-1].StepTime)) { ++Kind; Step=0; }
    return;
}
