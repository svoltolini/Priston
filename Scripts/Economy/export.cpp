#include "../../Source/Priston/GuildRules.h"
#include <iostream>
using namespace GuildRules;
using namespace Windbell;

// Generate the local operator catalogue directly from the game header.
int main()
{
    using std::cout;
    cout << "{";
#define FIELD(K) cout << "\"" #K "\":" << K << ","
    FIELD(Version); FIELD(Standalone); FIELD(Forge); FIELD(Resale); FIELD(Heal);
    FIELD(BreadHP); FIELD(BreadRES); FIELD(Tonic); FIELD(Mana); FIELD(Pouch);
    FIELD(Belt); FIELD(Drain); FIELD(Restore); FIELD(Winded); FIELD(Reserve);
    FIELD(Run); FIELD(Walk); FIELD(Boots); FIELD(Sprint); FIELD(Cast); FIELD(Basic);
    FIELD(Star); FIELD(Cooldown); FIELD(Radius); FIELD(First); FIELD(Repeat);
    FIELD(FirstSpell); FIELD(RepeatSpell); FIELD(FirstPack); FIELD(Stagger);
    FIELD(BiteMin); FIELD(BiteMax); FIELD(PackRest); FIELD(HerbRest); FIELD(KeepClear);
    FIELD(PackClear); FIELD(RestDelay); FIELD(RestTick); FIELD(Road); FIELD(Field);
    FIELD(FeeBps); FIELD(TreasuryPct); FIELD(Recipe); FIELD(Errand);
#undef FIELD
    cout << "\"manaCaps\":[" << Cap(0) << "," << Cap(5) << "," << Cap(6) << "],\"bonus\":[0";
    for(int n=1;n<=32;n++) cout << "," << PartyBonus(n);
    cout << "],\"credit\":[100";
    for(int n=1;n<=MaxLevel;n++) cout << "," << Credit(n);
    cout << "],\"levels\":[null";
    int total=0;
    for(int l=1;l<=MaxLevel;l++)
    {
        cout << ",{\"before\":" << total << ",\"need\":" << (l==MaxLevel?0:Goal(l))
             << ",\"hp\":" << Life(l) << ",\"hit\":" << Strength(l) << ",\"star\":" << StarDamage(l) << "}";
        total+=Goal(l);
    }
    cout << "],\"maps\":[";
    for(int m=1;m<=HuntingMaps;m++) cout << (m==1?"":",") << "[" << Rank(m,1) << "," << Rank(m,8) << "," << Rank(m,9) << "]";
    cout << "],\"ranks\":[null";
    for(int r=1;r<=Rank(HuntingMaps,9);r++)
        cout << ",{\"hp\":" << Health(r) << ",\"hit\":" << Hit(r) << ",\"pack\":" << PackHit(r)
             << ",\"xp\":" << Reward(r) << ",\"rest\":" << Respawn(r) << "}";
    cout << "],\"species\":[null";
    int k=0;
    for(auto b:Beasts)
        cout << ",{\"name\":\"" << b.Name << "\",\"drop\":\"" << b.Loot << "\",\"coin\":" << b.Coins
             << ",\"caster\":" << b.Caster << ",\"rank\":" << HuntRank(++k) << "}";
    cout << "],\"goods\":[";
    k=0;
    for(auto g:Goods) cout << (k++?",":"") << "[\"" << g.Name << "\"," << g.Cost << "]";
    cout << "],\"routes\":[";
    k=0;
    for(auto& c:Circuits)
    {
        cout << (k++?",":"") << "{\"name\":\"" << c.Name << "\",\"m\":" << c.Length << ",\"sites\":[";
        for(int i=0;i<c.Count;i++)
        {
            auto& a=c.Points[i/2];
            auto& b=c.Points[((i+1)/2)%(c.Count/2)];
            cout << (i?",":"") << "[" << c.Kinds[i] << "," << (a[0]+b[0])*50 << "," << (a[1]+b[1])*50 << "]";
        }
        cout << "]}";
    }
    cout << "],\"packs\":[";
    k=0;
    for(auto& p:Packs) cout << (k++?",":"") << "[" << p[2] << "," << p[0]*100 << "," << p[1]*100 << "]";
    cout << "]}\n";
}
