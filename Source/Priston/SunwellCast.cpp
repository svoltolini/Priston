#include "SunwellCast.h"
#include "TownFigure.h"
#include "MarketPortal.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "Sound/SoundWave.h"

#define LOCTEXT_NAMESPACE "Sunwell"
TConstArrayView<SunwellCast::FResident> SunwellCast::All()
{
    // Stable line keys also identify the recordings, independent of the text.
    static const FResident People[]={
        {TEXT("Mira"),0,{},0,LOCTEXT("Mira","Mira"),LOCTEXT("Guide","Town guide"),
         LOCTEXT("Mira_Day","New to Sunwell? See the green awning? That's Oswin, our potter. He made the tiles in this fountain."),
         LOCTEXT("Mira_Night","See that little lantern above the door? The Sun and Bell keeps a fire till dawn.")},
        {TEXT("Rowan"),2,{836,-1365,0},110,LOCTEXT("Rowan","Rowan"),LOCTEXT("Grower","Orchard grower"),
         LOCTEXT("Rowan_Day","Try a pear. That funny little one on the end is the sweetest of the lot."),
         LOCTEXT("Rowan_Night","Just packing up. Any pears left over go to the inn for tomorrow's pies.")},
        {TEXT("Oswin"),25,{211,-1525,0},80,LOCTEXT("Oswin","Oswin"),LOCTEXT("Potter","Guild potter"),
         LOCTEXT("Oswin_Day","Tap the rim with your nail. Hear it ring? That's how you know the jug is sound."),
         LOCTEXT("Oswin_Night","Best leave the kiln till morning. Open it too soon and the whole batch cracks.")},
        {TEXT("Aldren"),22,MarketPortal::Local(36,-486,0),-159,LOCTEXT("Aldren","Aldren"),LOCTEXT("Keeper","Keeper of Starwater"),
         LOCTEXT("Aldren_Day","See the brass points underfoot? One will light for each city that answers us."),
         LOCTEXT("Aldren_Night","I heard the stones hum last night. Just for a moment, I thought someone had answered.")},
        {TEXT("Tobin"),19,{674,7820,0},-54,LOCTEXT("Tobin","Tobin"),LOCTEXT("Ferryman","Lake ferryman"),
         LOCTEXT("Tobin_Day","Keep still a moment. There's a trout under that boat as long as my arm."),
         LOCTEXT("Tobin_Night","On a still night you can hear the cathedral bell from the far shore. Listen.")},
        {TEXT("Anselm"),28,{14452,-11940,0},-156,LOCTEXT("Anselm","Master Anselm"),LOCTEXT("Mage","University magician"),
         LOCTEXT("Anselm_Day","Pick a place you know. Now watch where the light goes."),
         LOCTEXT("Anselm_Night","I learnt this one getting home from the library."),EService::Lesson},
        {TEXT("Silvan"),9,{-400,-1485,0},76,LOCTEXT("Silvan","Silvan"),LOCTEXT("Apothecary","Apothecary"),
         LOCTEXT("Silvan_Day","First lesson with Anselm? Take a little blue with you."),
         LOCTEXT("Silvan_Night","Hold it to the lamp. See those silver threads? That's how you know it's fresh."),EService::Potions},
        {TEXT("Reto"),17,{1005,1390,0},-107,LOCTEXT("Reto","Reto"),LOCTEXT("Outfitter","Outfitter"),
         LOCTEXT("Reto_Day","Try them both on. The cobbles will soon tell you."),
         LOCTEXT("Reto_Night","Heading out this late? I've a loaf left under the cloth."),EService::Outfitter},
        {TEXT("Lukas"),20,{-4770,524,0},-85,LOCTEXT("Lukas","Lukas"),LOCTEXT("Smith","Guild blacksmith"),
         LOCTEXT("Lukas_Day","See the little sun on the back? That was my mother's mark."),
         LOCTEXT("Lukas_Night","I can hear the last cart coming up the hill. Loose wheel again."),EService::Smith}
    };
    return MakeArrayView(People);
}
#undef LOCTEXT_NAMESPACE

void SunwellCast::Populate(UWorld* World, UMaterialInterface* Paint)
{
    const auto People=All();
    for(int32 I=1; I<People.Num(); ++I)
    {
        const FResident& Person=People[I];
        const FTransform Pose(FRotator(0,Person.Yaw,0),Person.Feet+FVector(0,0,94));
        auto* Actor=World->SpawnActorDeferred<ATownGuide>(ATownGuide::StaticClass(),Pose,
            nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
        if(!Actor) continue;
        Actor->ResidentIndex=I;
        Actor->DisplayName=Person.Name;
        Actor->Paint=Paint;
        Actor->FinishSpawning(Pose);
    }
}

USoundWave* SunwellCast::Voice(const FResident& Who,bool Night)
{
    // Keep regional recordings independent of names and translated subtitles.
    const FString Name=FString::Printf(TEXT("VO_%s_%s"),Who.Id,Night?TEXT("Night"):TEXT("Day"));
    const FString Package=TEXT("/Game/Speech/en_GB/")+Name;
    if(!FPackageName::DoesPackageExist(Package)) return nullptr;
    return LoadObject<USoundWave>(nullptr,*(Package+TEXT(".")+Name));
}
