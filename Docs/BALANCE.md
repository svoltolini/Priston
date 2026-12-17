# Balance catalogue · version 1

The catalogue separates current game rules, experimental local multiplayer policy and projections. Use [the operator guide](GUILD.md) for installation, controls and tests. [GuildRules.h](../Source/Priston/GuildRules.h) supplies the integer values and curves to Unreal and [the exporter](../Scripts/Economy/export.cpp). [rules.py](../Scripts/Economy/rules.py) is the common operator and simulator implementation for fractions, XP awards and recipe yield. The C++ game client never posts its own reward calculation.

## Units, rounding and ownership

Distances use centimetres, simulation time uses milliseconds and stamina uses thousandths of a point. Whole coins and XP are integers. Cost and reward calculations round down unless specified. Travel and pack hits round up. Site 0 is the first Pear Rows den, sites 0–65 are regular, 66 is the Wyrm, 67–70 are plants, 71–73 are clearings and 74 is the Thief. A clearing represents five reserved mesh slots, of which three to five are active. The game presents one-based destination numbers. The server uses −1 for the Sunwell service counter and −2 for East Bell recovery.

Valid persistent amounts are 0 through 2⁵³−1, including all sums posted to the ledger. Item and listing serials share a monotone positive 31-bit sequence in one world. The server refuses exhaustion. Python integers have arbitrary precision internally. JSON amounts fit exact double integer representations. Each item has one owner or one escrow entry. A stack is a count of IDs. No generic gifting or coin transfer endpoint exists.

| Rule | Standalone and shared basis | Multiplayer policy |
|---|---|---|
| Initial balance | Standalone starts with 12 spendable coins | Zero coins, one bound life potion, one bound vigour tonic and a bound stone per account |
| Progress | Start level 1. Next goal at L is 90 + 40(L−1) + 10(L−1)² | Cumulative thresholds, cap at the level 100 threshold of 3,388,440 XP. Retain overflow across lower levels and heal fully on a level gain |
| Attributes | Maximum HP 68 + 12L. Basic strength 4 + 3L + floor(L²/10) | Same for all six classes and both Mage outfits. No distributable points, armour mitigation, resistances or critical rolls exist in the slice |
| Enemy rank R | HP 10 + 5R + R². Hit 1 + 2R. XP 6 + 3R + floor(R²/3) | Rank is distinct from the species and bag ID. Bell Thief is species 10, rank 3 |
| Attack timing | First basic impact after 420 ms, subsequent interval 720 ms. Melee first / repeat 1,100 / 1,150 ms. Caster 1,360 / 1,750 ms | Actions land at the next server step. An enemy focuses the first engaged defender. A defeat returns the traveller to full HP at East Bell with their property intact |
| Packs | Each hit deals ceil(solo hit / 3). First at 1,400 ms plus 190 ms per slot. Next at 1,650–2,250 ms | Active slots occupy a 3.65 m ring. Starfall covers the current clearing within 4 m for 4 × strength + 4 per active member. Wind-up 760 ms, cooldown 3,250 ms, no mana. Releases up to 150 ms apart can share an impact tick |
| Recovery | Out of combat after 3 s, 10 HP on a safe road or 3 in the field per half second | Safe destinations are Sunwell and East Bell. Movement and recovery stop after loss of presence |
| Travel | Walk 190, run 385 cm/s. Boots multiply pace by 1.10. Sprint multiplies it by 1.25. RES cap 100, drain 14/s, recovery 7/s. Solo winded reset at 30 or release | The server calculates time from survey distance, boots and available stamina. Sprint is precharged and the remaining distance uses running speed. Two seconds for the town connection. Interaction is unavailable en route. Travel displays the destination scene during the timer |
| Waylight | Anselm gives a first charge. Each cast costs one. Mana limit 1, 2 or 3 according to clasp | Emergency recharge requires the lesson, zero mana, no coins and no mana draughts. In the guild view the spell gives route directions |
| Quest and events | Rowan's existing delivery is ambient. No monetary reward | One Clover knot for 15 XP once per profile. No repeat quest income. Future event XP is a configurable percentage of one level |
| Regrowth | 50 / 68 / 90 s for regular ranks 1–3 / 4–6 / 7–8, 240 s rare, 180 s plant, 105 s pack | Shared generation. Postpone two seconds when occupied within 12 m, or 22 m for packs. The server checks all online destinations. Market time still passes while the host is offline |

The raw curve is deliberately a reference. Changing a level formula requires a version bump and an explicit conversion of cumulative XP, levels, current HP and all old receipts. Test code keeps exact lower boundaries, all 66 ordinary dens, overlapping map ranks, cap overflow and mixed-level penalties under regression.

## Hunting and party credit

| Circuit | Regular dens | Base XP | Coins | First level at kill | Distance |
|---|---:|---:|---:|---:|---:|
| Pear Rows | 10 | 124 | 12 | 8 | 288 m |
| Clover Fold | 10 | 124 | 12 | 8 | 287 m |
| Hazel Rise | 12 | 267 | 27 | 5 | 360 m |
| Reed Bend | 12 | 322 | 33 | 4 | 359 m |
| Bellscar | 22 | 894 | 102 | 3 | 705 m |

One unmodified clear of all regular sites pays 1,731 XP, 186 coins and 66 drops. That reaches level 7 plus 41 XP before party or level adjustments. The total assumes no defeats and makes no time claim. Each starter circuit has a physical ceiling of 720 regular kills/hour before occupancy, travel or fighting. The ten encounter payouts and caster classifications are in the generated JSON. Every win drops exactly one matching material. Rarity is controlled by availability and zone, with one optional Wyrm and one Bell Thief. Each plant gives one herb without combat XP or coin.

Only profiles online and already at the den at pull can participate. Movement removes eligibility. Party changes during the fight fail. Each team competes on effective damage, hits absorbed and actual missing HP restored by a spent potion. Zero-contribution spectators and disconnected profiles receive nothing. A team must have dealt damage. Ties favor earlier engagement. Damage within a simultaneous tick is prorated to remaining HP, with minimum one point of contribution per connecting hit. A pack uses encounter-wide credit. Once the winning team is known, rotate the remainder of each coin pool and the single drop among its sorted eligible roster. Equal rosters share a durable cursor. Joining a different roster starts another rotation.

XP has a separate budget. For n active winners, give each floor(base XP × party factor × level factor / n), minimum one before the level cap. The party factor rises by 0.20 per extra player through five, then stays at 1.80 up to 32. Absolute rank gap 0–4 pays 100%, 5–8 pays 50% and larger gaps pay 20%. A 9 XP Knave therefore gives two equal beginners 5 XP each. The gold and item stay single. Personal copies would multiply production by n. The simulator exposes this counterfactual in the route records. There is no extra per-login grant.

## Vendor and exchange accounts

| Flow | Unit cost | Destination and rule |
|---|---:|---|
| Reto | Boots 3, belt 2, clasp 2, rye loaf 1 | Retire full cost. Belt increases per-potion capacity 2 → 6. Bread restores 15 HP and 25 RES |
| Silvan | 1 each | Retire full cost. Life restores 40 HP, mana 1 charge, vigour 60 RES. Reject waste at full capacity |
| Reto resale | +1 each | New issuance only for an owned, unworn, unbound Reto good. Bread round trip nets zero. Gear round trips lose coins |
| Lukas | 2 + clasp + stone | Retire the fee, consume both IDs and preserve equip state. Finished clasp stays bound and has no resale |
| Brewing | 1 + one of ten monster materials + either herb | Retire fee, consume inputs and issue bound life and vigour. With a worn belt the larger batch gives two of each potion. All doses must fit |
| Anonymous listing | 2–1,000,000 per item | Only earned materials. Escrow one ID for 24 hours. Zero reserved currency. Show the lowest ask, then earliest serial. Fill one complete unit, no partial orders. Deny self-trades. Cancel or expire back to the original owner |
| Trade | Gross paid once | Debit buyer, credit seller net, credit retained treasury, retire the remainder. No issuance. The gross is turnover |

The complete equipment and supplies reference costs 12. Multiplayer starts with none of that spending power. The two-dose recipe saves one coin relative to NPC purchases if both materials were gathered. The six-dose batch replaces six coins of supplies, so two bought inputs at two each plus the fee can still save one. There is no automatic salvage, durability tax, mandatory upgrade or cash income.

The **local experiment** uses 400 basis points and routes 30% of the fee to the treasury with the rest permanently retired. A sale for 100 pays 96, retains 1 and removes 3 on the first fill. Fractional basis points and routing remainders follow the seller to the next fill. Splitting the same total cannot evade the fee. Prices start at two coins so even an accumulated whole-unit fee leaves positive proceeds. The displayed net is an estimate until settlement since another fill can advance the carry.

Opening supply + issuance − permanent retirement = player balances + currency escrow + treasury. In this ask-only market currency escrow is zero. Material escrow is tracked independently. Cumulative hunt earnings are a statistic. The treasury remains part of supply. Spending it later would be a transfer. Corrections undo the exact fee destinations and ownership through a new revision.

## Experiments

Edit [scenarios.json](../Scripts/Economy/scenarios.json) and regenerate the dashboard using [the commands](GUILD.md#reproduce). The default matrix has 12, 120 and 1,200 accounts, three seeds, zero and 4% fee variants and cumulative snapshots at 1, 7, 30 and 90 days. The dashboard switches between seeds and reports their range. These are sensitivity runs, without statistical confidence claims.

- The route model times a fixed-level front player, attacks, travel at running pace, healing overlapping travel, a second per interaction, 45 seconds lost per defeat, average pack bite intervals, four active pack slots and an availability-adjusted respawn floor. Count one rare or clearing per repeat. The model is analytical. It omits exact navigation, dodge skill and animation variance.
- Only Windbell is built. Shift the 66-site mix by three ranks per map through map 20, ordinary 58–65, rare 66. Evaluate five full laps at the entry rank plus three against the preceding region at that same level. Identical ranks have identical base stats. Projected skill training, guild and housing costs multiply configurable activity minutes by net earnings per minute. Projected defence reduces incoming damage only in the future-region model. No new classes or skills are assumed.
- Population runs start with zero coin and use the first two circuits. The cohorts are newcomers, regulars, returners, gatherers, hoarders, extreme users and automated farming stress actors. The latter two play 180 and 720 minutes on active days. Other sessions use a random 55–150% of the configured duration. A four-hour peak window and a separate off-peak resource cap estimate lost opportunities. Travel and attack time average 8 + 2/n seconds. Ten percent of the session is overhead and 5% or 32% goes to gathering. Use expected group shares with stochastic rounding. These synthetic accounts do not issue server requests.
- Once affordable the model buys the reference bundle. Additional potion demand scales with kills. Herb availability, actual crafting consumption and vendor retirement affect the stock ledger. Buyers and sellers submit one synthetic bid or ask per active day for comparable starter materials. Bids use available wealth and a capped willingness model. Match crossing quotes at the ask, charging only successful trades. Spread is best offered ask minus best bid **before** clearing and can be negative. The live exchange only posts asks. Cohort behaviour, bids, demand and retention are hypotheses. Validate against later human sessions.
- A stable basket holds two Clover knots and one Pear seal. Multiply each fixed quantity by the median completed same-grade unit price in the trailing seven days. Require five valid sales, three sellers and three buyers per item. The first seven days anchor 100. Suppress missing windows and compare prior seven-day windows ending 7 and 30 days earlier. Report valid coverage, volume, counterparties, exclusions and basket minutes at the measured scenario earnings rate. A missing history yields insufficient data. Never derive a price change from supply, unfilled quotes or fixed NPC prices.
- Review evidence includes anomalous grant totals, over 60 credited kills per minute, self or reversed trades, known linked profiles when provided to the screen, repeated and circular trades, and prices above the experimental review band. The system has no device-linking service. These heuristics can flag legitimate traders or accelerated tests. Review the journal and allow appeals. No automatic repricing or penalties.
