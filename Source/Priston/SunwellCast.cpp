#include "SunwellCast.h"
#include "TownFigure.h"
#include "MarketPortal.h"
#include "MarketPlaces.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "Sound/SoundWave.h"

#define LOCTEXT_NAMESPACE "Sunwell"
TConstArrayView<SunwellCast::FResident> SunwellCast::All()
{
    // Stable line keys also identify the recordings, independent of the text.
    static const FResident People[]={
        {TEXT("Mira"),ERole::Mira,0x7d3953,1.43f,0,{},0,LOCTEXT("Mira","Mira"),LOCTEXT("Guide","Town guide"),
         LOCTEXT("Mira_Day","New to Sunwell? See the green awning? That's Oswin, our potter. He made the tiles in this fountain."),
         LOCTEXT("Mira_Night","See that little lantern above the door? The Sun and Bell keeps a fire till dawn.")},
        {TEXT("Rowan"),ERole::Rowan,0x917338,1.92f,2,{836,-1365,0},110,LOCTEXT("Rowan","Rowan"),LOCTEXT("Grower","Orchard grower"),
         LOCTEXT("Rowan_Day","Try a pear. That funny little one on the end is the sweetest of the lot."),
         LOCTEXT("Rowan_Night","Just packing up. Any pears left over go to the inn for tomorrow's pies.")},
        {TEXT("Oswin"),ERole::Oswin,0x774125,1.38f,25,{211,-1525,0},80,LOCTEXT("Oswin","Oswin"),LOCTEXT("Potter","Guild potter"),
         LOCTEXT("Oswin_Day","Tap the rim with your nail. Hear it ring? That's how you know the jug is sound."),
         LOCTEXT("Oswin_Night","Best leave the kiln till morning. Open it too soon and the whole batch cracks.")},
        {TEXT("Aldren"),ERole::Aldren,0x7e2839,1.07f,22,MarketPortal::Local(36,-486,0),-159,LOCTEXT("Aldren","Aldren"),LOCTEXT("Keeper","Keeper of Starwater"),
         LOCTEXT("Aldren_Day","See the brass points underfoot? One will light for each city that answers us."),
         LOCTEXT("Aldren_Night","I heard the stones hum last night. Just for a moment, I thought someone had answered.")},
        {TEXT("Tobin"),ERole::Tobin,0x215648,2.36f,19,{674,7820,0},-54,LOCTEXT("Tobin","Tobin"),LOCTEXT("Ferryman","Lake ferryman"),
         LOCTEXT("Tobin_Day","Keep still a moment. There's a trout under that boat as long as my arm."),
         LOCTEXT("Tobin_Night","On a still night you can hear the cathedral bell from the far shore. Listen.")},
        {TEXT("Anselm"),ERole::Anselm,0x39428b,1.26f,28,{14452,-11940,0},-156,LOCTEXT("Anselm","Master Anselm"),LOCTEXT("Mage","University magician"),
         LOCTEXT("Anselm_Day","Pick a place you know. Now watch where the light goes."),
         LOCTEXT("Anselm_Night","I learnt this one getting home from the library."),EService::Lesson},
        {TEXT("Silvan"),ERole::Silvan,0x137679,1.62f,9,{-400,-1485,0},76,LOCTEXT("Silvan","Silvan"),LOCTEXT("Apothecary","Apothecary"),
         LOCTEXT("Silvan_Day","First lesson with Anselm? Take a little blue with you."),
         LOCTEXT("Silvan_Night","Hold it to the lamp. See those silver threads? That's how you know it's fresh."),EService::Potions},
        {TEXT("Reto"),ERole::Reto,0xa76527,1.85f,17,{1005,1390,0},-107,LOCTEXT("Reto","Reto"),LOCTEXT("Outfitter","Outfitter"),
         LOCTEXT("Reto_Day","Try them both on. The cobbles will soon tell you."),
         LOCTEXT("Reto_Night","Heading out this late? I've a loaf left under the cloth."),EService::Outfitter},
        {TEXT("Lukas"),ERole::Lukas,0x60483e,1.13f,20,{-4770,524,0},-85,LOCTEXT("Lukas","Lukas"),LOCTEXT("Smith","Guild blacksmith"),
         LOCTEXT("Lukas_Day","See the little sun on the back? That was my mother's mark."),
         LOCTEXT("Lukas_Night","I can hear the last cart coming up the hill. Loose wheel again."),EService::Smith},
        {TEXT("Elsbet"),ERole::Elsbet,0x275a55,1.56f,0,MarketPlaces::Threshold(MarketPlaces::Inn)+FVector(275,-25,0),110,
         LOCTEXT("Elsbet","Elsbet"),LOCTEXT("Innkeeper","Innkeeper"),
         LOCTEXT("Elsbet_Day","If Rowan asks, the pears went in the pie. Well, most of them."),
         LOCTEXT("Elsbet_Night","Ulrich's flour, Rowan's pears. All I need now is a little patience.")},
        {TEXT("Ulrich"),ERole::Ulrich,0x7a7950,1.72f,11,{3440,-10354,0},-95,LOCTEXT("Ulrich","Ulrich"),LOCTEXT("Miller","Miller"),
         LOCTEXT("Ulrich_Day","Hear that little knock every turn? My father could pick it out from the far end of town."),
         LOCTEXT("Ulrich_Night","Last sack's for the Sun and Bell. Elsbet likes to start her pastry before dawn.")},
        {TEXT("Matthias"),ERole::Matthias,0x36466e,1.19f,14,{3590,608,0},166,LOCTEXT("Matthias","Matthias"),LOCTEXT("Ringer","Bell ringer"),
         LOCTEXT("Matthias_Day","Tobin reckons he can tell which of us is ringing, even in a fog."),
         LOCTEXT("Matthias_Night","I give the rope one last tug for the boats still out on the lake.")}
    };
    return MakeArrayView(People);
}

const SunwellCast::FResident& SunwellCast::At(int32 Index)
{
    return All()[ensure(All().IsValidIndex(Index))?Index:0];
}

FText SunwellCast::Context(ERole Role,bool bDelivered)
{
    switch(Role)
    {
    case ERole::Mira: return LOCTEXT("Mira_Context","Looking for the mill? Follow the river upstream. Cross the stone arch by the wheel.");
    case ERole::Rowan:
        if(bDelivered) return LOCTEXT("Rowan_Delivered","Elsbet's got the lot. She saved the little one for herself.");
        return LOCTEXT("Rowan_Context","Mind the handle. I'm taking these round to the Sun and Bell.");
    case ERole::Elsbet: return LOCTEXT("Elsbet_Context","There's Rowan's pie on the board. Hear the crust crackle as it cools?");
    case ERole::Oswin: return LOCTEXT("Oswin_Context","Mira showed you the tiles, did she? Look for my thumbprint under the blue one.");
    case ERole::Aldren: return LOCTEXT("Aldren_Context","Try stepping off the brass. See how the letters fade?");
    case ERole::Tobin: return LOCTEXT("Tobin_Context","That little pause between the strokes? That's Matthias.");
    case ERole::Anselm: return LOCTEXT("Anselm_Context","Lost the trail? Cast again and watch where the first spark falls.");
    case ERole::Silvan: return LOCTEXT("Silvan_Context","Keep the blue one corked till you've spent some magic.");
    case ERole::Reto: return LOCTEXT("Reto_Context","That belt has room for six bottles of each kind. Feel the stitching.");
    case ERole::Lukas: return LOCTEXT("Lukas_Context","The sunstone's set. Give the clasp a tug. There, that'll hold.");
    case ERole::Ulrich: return LOCTEXT("Ulrich_Context","Damp in the air today. I keep the sacks well off the floor.");
    case ERole::Matthias: return LOCTEXT("Matthias_Context","Tobin counts the strokes from the pier. I count his boats coming home.");
    }
    return FText::GetEmpty();
}
#undef LOCTEXT_NAMESPACE

void SunwellCast::Populate(UWorld* World, UMaterialInterface* Paint)
{
    const auto People=All();
    for(int32 I=1; I<People.Num(); ++I)
    {
        const FResident& Person=People[I];
        FVector AtFeet=Person.Feet;
        const auto& Day=*World->GetGameInstance()->GetSubsystem<UResidentDay>();
        if(Person.Role==ERole::Rowan && Day.RowanFeet.IsSet()) AtFeet=Day.RowanFeet.GetValue();
        const FTransform Pose(FRotator(0,Person.Yaw,0),AtFeet+FVector(0,0,94));
        auto* Actor=World->SpawnActorDeferred<ATownGuide>(ATownGuide::StaticClass(),Pose,
            nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if(!Actor) continue;
        Actor->ResidentIndex=I;
        Actor->DisplayName=Person.Name;
        Actor->Paint=Paint;
        Actor->FinishSpawning(Pose);
        Actor->Routine.Home=Person.Feet;
    }
}

USoundWave* SunwellCast::Voice(const FResident& Who,const FString& Key)
{
    // Keep regional recordings independent of names and translated subtitles.
    const FString Name=FString::Printf(TEXT("VO_%s_%s"),Who.Id,*Key);
    const FString Package=TEXT("/Game/Speech/en_GB/")+Name;
    if(!FPackageName::DoesPackageExist(Package)) return nullptr;
    return LoadObject<USoundWave>(nullptr,*(Package+TEXT(".")+Name));
}
