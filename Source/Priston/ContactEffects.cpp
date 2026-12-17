#include "ContactEffects.h"
#include "Camera/PlayerCameraManager.h"
#include "AudioEvents.h"
#include "MarketSquare.h"
#include "MarketPlay.h"
#include "Mage.h"
#include "PristonClimate.h"
#include "PristonEffects.h"
#include "PristonRoofs.h"
#include "Facets.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace MarketArt;

// Share the mixer's surface classification, including the three crossings,
// five piers and the narrow strip of wet ground along the brook.
EFooting PristonFloor(FVector P,bool Vale,int Room,bool Roof,float Snow);

void FContactEffects::Play(UWorld* World,EPristonVisualCue Kind,const FVector* At)
{
    if(!World || !World->IsGameWorld()) return;
    TActorIterator<AMarketSquare> Scene(World);
    const auto* PC=World->GetFirstPlayerController();
    const APawn* Pawn=PC?PC->GetPawn():nullptr;
    if(!Scene || !Pawn || !Scene->Contacts) return;
    auto& Marks=Scene->Contacts->Marks;
    if(Kind==EPristonVisualCue::Recover) Marks.Reset();
    if(Kind==EPristonVisualCue::Miss || Kind==EPristonVisualCue::Interrupted)
        Marks.RemoveAll([](const FMark& A){return A.Kind==EPristonVisualCue::Miss || A.Kind==EPristonVisualCue::Interrupted;});
    if(Marks.Num()>=12) Marks.RemoveAt(0);
    const FVector Centre=At?*At:Pawn->GetActorLocation();
    Marks.Add({Kind,Centre,Pawn->GetActorForwardVector(),1.f});
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("FXLog")))
        UE_LOG(LogTemp,Display,TEXT("FX_EVENT type=%d t=%.3f point=%s"),int(Kind),World->GetTimeSeconds(),*Centre.ToString());
#endif
}

void FContactEffects::Tick(AMarketSquare& Scene,float Dt)
{
    using Cue=EPristonVisualCue;
    auto* World=Scene.GetWorld();
    auto* PC=Cast<AMarketController>(World->GetFirstPlayerController());
    auto* Pawn=PC?Cast<ACharacter>(PC->GetPawn()):nullptr;
    auto* Body=Pawn?Cast<UMageMesh>(Pawn->GetMesh()):nullptr;
    if(!Body || Dt<=0)
    {
        if(Mesh.IsValid()) Mesh->SetVisibility(false);
        Marks.Reset();
        return;
    }
    const bool Quiet=PristonEffects::Reduced(World);
    const V Here=Pawn->GetActorLocation();
    const bool Changed=Traveller.Get()!=Pawn || Look!=Body->CurrentLook() || LastRoom!=Scene.ActiveRoom;
    const bool Warp=Changed || V::DistSquared(Previous,Here)>FMath::Square(FMath::Max(85.f,Dt*760.f));
    if(PC->ClassesOpen() && Look!=Body->CurrentLook() && PC->PlayerCameraManager)
        PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    if(Warp)
    {
        Marks.RemoveAll([](const FMark& M){return M.Kind!=Cue::Recover;});
        Traveller=Pawn;
        Look=Body->CurrentLook();
        LastRoom=Scene.ActiveRoom;
    }
    if(PC->ClassesOpen() && Body->Previewing())
    {
        if(!Preview && !Changed && Marks.Num()<12) Marks.Add({Cue::Preview,Body->FocusWorld(),Pawn->GetActorForwardVector(),1.f});
        // A swap and a preview can arrive on the same frame. Wait for the
        // replacement skeleton to finish evaluating before sampling its hand.
        Preview=!Changed;
    }
    else if(Preview)
    {
        Marks.RemoveAll([](const FMark& M){return M.Kind==Cue::Preview;});
        Preview=false;
    }
    if(Body->Footfalls!=Steps && !Warp && !LastRoom && !PC->ClassesOpen() &&
        Pawn->GetCharacterMovement()->IsMovingOnGround() && V::DistSquared2D(Previous,Here)>.04)
    {
        const FName Foot=Body->ContactSide?TEXT("foot_r"):TEXT("foot_l");
        const V Ankle=Body->DoesSocketExist(Foot)?Body->GetSocketLocation(Foot):Pawn->GetNavAgentLocation();
        const V Sole(Ankle.X,Ankle.Y,Pawn->GetNavAgentLocation().Z);
        FHitResult Hit;
        const FCollisionQueryParams Trace(SCENE_QUERY_STAT(PristonContact),false,Pawn);
        if(World->LineTraceSingleByChannel(Hit,Sole+V(0,0,29),Sole-V(0,0,34),ECC_Visibility,Trace)
            && Hit.ImpactNormal.Z>.65 && FMath::Abs(Hit.ImpactPoint.Z-Sole.Z)<24)
        {
            const V Local=Scene.GetActorTransform().InverseTransformPosition(Hit.ImpactPoint);
            const bool Under=PristonRoofs::Covered(Local,Scene.IsVale());
            const auto Ground=PristonFloor(Local,Scene.IsVale(),0,Under,Scene.Calendar->Cover);
            const Cue Kind=Ground==EFooting::Snow ? Cue::Powder :
                !Under && (Scene.Wetness()>.23f || Ground==EFooting::Bank) ? Cue::Rain :
                Ground==EFooting::Grass ? Cue::Grass : Cue::Dust;
            if(Marks.Num()<12 && !(Quiet && Kind==Cue::Dust))
                Marks.Add({Kind,Hit.ImpactPoint+Hit.ImpactNormal*2.,Pawn->GetActorForwardVector(),Body->ContactStrength});
#if !UE_BUILD_SHIPPING
            if(FParse::Param(FCommandLine::Get(),TEXT("FXLog")))
                UE_LOG(LogTemp,Display,TEXT("FX_STEP serial=%u side=%d kind=%d t=%.3f"),Body->Footfalls,Body->ContactSide,int(Kind),World->GetTimeSeconds());
#endif
        }
    }
    Steps=Body->Footfalls;
    Previous=Here;
    FFacets P;
    for(auto& M:Marks)
    {
        const bool Ground=M.Kind<=Cue::Grass;
        const bool Lost=M.Kind==Cue::Miss || M.Kind==Cue::Interrupted;
        const double Duration=Lost?.16:Ground?.30:M.Kind==Cue::Forge?.42:M.Kind==Cue::Preview?.46:.66;
        const double T=M.Age/Duration;
        M.Age+=Dt;
        if(T>=1) { M.Weight=0; continue; }
        const double Fade=(1-T)*M.Weight;
        const V Up=V::UpVector,Side=Up^M.Direction;
        if(Ground)
        {
            const C Tone=Dye(M.Kind==Cue::Powder?0xe2f5ff:M.Kind==Cue::Rain?0x93d9f3:M.Kind==Cue::Grass?0x88995c:0xac9269);
            for(int J=0;J<(Quiet?2:6);++J)
            {
                const double U=J%2?1.:-1.;
                const V Roll=Side*(U*(6+J*2))-M.Direction*(10+J*1.6);
                const V Q=M.P+Roll*T+V(1,.41,0)*(Scene.WindStrength()*8*T*T)+Up*((J+4)*3*T*(1-T)*M.Weight);
                const double W=(M.Kind==Cue::Rain?1.02:1.6)*Fade;
                P.Gem(Q,V(W,W,W*(M.Kind==Cue::Rain?2.4:1.22)),Tone,4);
            }
        }
        else if(Lost)
        {
            // A broken, dim line folds at the hand before release or slips
            // aside after a miss. Never spawn a hit at a deselected target.
            if(Preview || PC->ClassesOpen()) { M.Weight=0; continue; }
            const bool Miss=M.Kind==Cue::Miss;
            const V Hand=Body->FocusWorld();
            for(int Sign:{-1,1})
            {
                const V Edge=Side*(Sign*(Miss?6+T*14:16-12*T));
                const V Start=Hand+Edge-Up*(T*T*12);
                P.Beam(Start,Start+M.Direction*(11*Fade)-Up*(3*Fade),1.68*Fade,Dye(0x789d9b));
            }
        }
        else if(M.Kind==Cue::Forge)
        {
            for(int J=0;J<(Quiet?4:17);++J)
            {
                const V D=V(37+J*3,0,96+9*(J%7)).RotateAngleAxis(137.51*J,Up);
                const V Q=M.P+D*T-Up*(164*T*T);
                P.Beam(Q,Q+(D-Up*328*T)*(.082*Fade),1.75*Fade,Dye(J%2?0xffb23c:0xff6729));
            }
        }
        else
        {
            const bool Large=M.Kind==Cue::Level || M.Kind==Cue::Recover;
            const bool Leaf=M.Kind==Cue::Herb;
            const C Tint=Dye(M.Kind==Cue::Life?0xff7858:M.Kind==Cue::Vigour||Leaf?0x88d87a:
                M.Kind==Cue::Mana||M.Kind==Cue::Learn||M.Kind==Cue::Recover?0x7de5ff:0xffce65);
            const int Count=Large?8:4;
            const V Centre=M.Kind==Cue::Preview?Body->FocusWorld():Leaf?M.P:Here-Up*43;
            for(int J=0;J<Count;++J)
            {
                const V Out=M.Direction.RotateAngleAxis(360.*J/Count+T*(Quiet?0:43),Up);
                const V Q=Centre+Out*(M.Kind==Cue::Preview?10+T*14:Leaf?19:39+T*9)+Up*T*(Large?124:Leaf?74:36);
                const double S=FMath::Sin(T*UE_DOUBLE_PI)*(Quiet?.64:1.);
                P.Gem(Q,V(2.8,2.8,J%2?4.:8.)*S,Tint,4);
                if(Large) P.Beam(Q,Q+Out.RotateAngleAxis(90.,Up)*(13*S),1.5*S,Tint);
            }
        }
    }
    Marks.RemoveAll([](const FMark& M){return M.Weight<=0;});
    if(P.Points.IsEmpty())
    {
        if(Mesh.IsValid() && Mesh->IsVisible()) Mesh->SetVisibility(false);
        return;
    }
    if(!Mesh.IsValid())
    {
        auto* Part=NewObject<UProceduralMeshComponent>(&Scene,NAME_None,RF_Transient);
        Part->SetupAttachment(Scene.GetRootComponent());
        Part->SetAbsolute(true,true,true);
        Part->SetMobility(EComponentMobility::Movable);
        auto* Ink=UMaterialInstanceDynamic::Create(Scene.Paint,Part);
        Ink->SetVectorParameterValue(TEXT("Radiance"),C(22300,23500,24200));
        Part->SetMaterial(0,Ink);
        Part->RegisterComponent();
        Mesh=Part;
    }
    Mesh->SetVisibility(true);
    P.Upload(Mesh.Get(),Mesh->GetMaterial(0),false);
}
