# The people of Sunwell

Sunwell is a lakeside guild town inspired by late-medieval Alpine Europe, with a little magic in the paving on the eastern quay.

## Take a walk

Start by the fountain and speak to Mira. Look left from the starting view for the green pottery stall and red fruit stall. Choose **Walk to portal** to meet Aldren on the eastern quay. Find Tobin on the central pier across the river mouth. Click a resident or their name. **Hear again** repeats the same reading. **Farewell** or **Escape** returns to the street. Use **N** to advance the light between visits.

| Resident | Where to find them | Listen for | Local outfit |
| --- | --- | --- | --- |
| Mira, town guide | Fountain, beside the tiles | She knows who made the fountain and which hearth stays lit till dawn. | Existing guide model |
| Rowan, orchard grower | Red and cream fruit awning | “Try a pear. That funny little one on the end is the sweetest of the lot.” His leftovers go to the inn. | 02, straw hat and rolled sleeves |
| Oswin, guild potter | Green awning, behind the fountain approach | “Tap the rim with your nail. Hear it ring?” At night he's waiting for the kiln to cool. | 25, leather apron and coif |
| Aldren, keeper of Starwater | Starwater Court, beside the compass on the eastern quay | “I heard the stones hum last night. Just for a moment, I thought someone had answered.” | 22, burgundy coat and blue belt |
| Tobin, lake ferryman | Left rail of the central pier, near the net | “Keep still a moment. There's a trout under that boat as long as my arm.” The evening line points back to the cathedral. | 19, green hat and shoulder wrap |

Watch from a few steps away. Mira waves near the fountain. In the detailed local build, Rowan turns a pear in his hand, Oswin examines a glazed jug, Aldren traces a brass star and Tobin gathers a coil of line. Each pauses to greet visitors and returns to work afterwards. The original figures use simpler gestures. The British English readings and subtitles are unchanged. There is no lip sync yet. Trading, travel, training and quests are still future work.

## Proposed first expansion before multiplayer

Give players four people to seek out when preparing for a journey. Start with the mage and apothecary so players can learn a spell, try it and replenish their mana in town. Add the outfitter and smith next. That takes Sunwell from five speaking residents to nine. The miller, bell ringer and innkeeper bring the total to twelve.

### Preparing for a journey

| Resident | Where to find them | What to come back for |
| --- | --- | --- |
| Silvan, apothecary | Brown awning beside Oswin. Replace the bread trays with a rack of stoppered bottles and hang a flask sign. | **Buy potions**. Start with a small mana draught. Add health potions with combat and larger sizes as players progress. |
| Master Anselm, university mage | Beside a reading desk in the outdoor court at Priston University. Leave the arrival path and library steps clear. | **Learn skills**. Teach Waylight for free. Later lessons show the next rank, its effect, required level and skill point cost. |
| Reto, outfitter | Ochre awning across the fountain. Keep a tray of loaves and hang a pair of travelling boots from the rail. | **Buy supplies**. Offer bread, basic boots, belts and a plain cloak clasp. Buy spare goods from returning travellers once trading is available. Rowan keeps the fresh produce trade. |
| Lukas, guild smith | A new covered forge just inside Sun Gate, off the orchard road. Hang an anvil sign facing travellers coming home. | **Forge items**. Make rings and clasps from gathered materials. Offer an upgrade from Reto’s plain clasp to a Sunwell clasp. Show the finished item, materials and fee before the player commits. |

Mira can give directions from the fountain. Let players recognise each trade by its sign and a short label beside the name on hover. Keep all four at their posts after dark. Use a distinct work gesture and a short British English greeting for each. These lines are drafts.

| Resident | At work | Day | Night |
| --- | --- | --- | --- |
| Silvan | Holds a blue bottle up to the light | “First lesson with Anselm? Take a little blue with you.” | “Hold it to the lamp. See those silver threads? That’s how you know it’s fresh.” |
| Anselm | Coaxes a spark along the margin of a book | “Pick a place you know. Now watch where the light goes.” | “I learnt this one getting home from the library.” |
| Reto | Checks the stitching on a boot | “Try them both on. The cobbles will soon tell you.” | “Heading out this late? I’ve a loaf left under the cloth.” |
| Lukas | Turns a finished clasp over in his palm | “See the little sun on the back? That was my mother’s mark.” | “I can hear the last cart coming up the hill. Loose wheel again.” |

### First playable test

1. **Learn.** Use **Walk to university** and speak to Anselm. Choose **Learn Waylight** once. The action changes to **Practise**. Give the player enough mana for one cast.
2. **Cast.** Select **Market fountain**. A trail of faint sparks briefly marks the next turns along the walkable route. The player keeps control of movement. A second cast at empty mana explains where to find Silvan.
3. **Restock.** At Silvan’s stall, spend one of two trial coins on a small mana draught. Show the price, remaining coins and quantity held. Drinking it restores one cast. At full mana, leave the bottle untouched.
4. **Use it again.** Cast Waylight towards **Sun Gate** away from the teacher. Revisit Anselm and check that the lesson stays learnt. Keep coins, bottles and learned skills for this session only. This test needs a single potion slot and a single skill.

Check the conversations by day and night. Clicking a sign or a name should approach the same resident. Walking past with the mouse held should keep moving. **Hear again** only replays speech. **Escape** cancels a pending choice. Double clicks and insufficient funds must never produce duplicate or partial transactions.

For the next test, buy a plain clasp from Reto and take it to Lukas with a sample of the required material. Preview the upgrade, cancel, then confirm once. Verify the old clasp, material and fee are exchanged for one upgraded clasp. Introduce the full catalogue, equipment bonuses and permanent inventory with the later [item and trading milestones](ROADMAP.md). Only show actions that work in the current build.

### Life around the mill and inn

| Resident and first post | What the player sees | Day | Night |
| --- | --- | --- | --- |
| Ulrich, miller · [Sun Mill](Views/SunMill.jpg), beside the grain sacks | He rubs a pinch of flour between his fingers, then brushes his apron. Leave both ends of the bridge open. | “Hear that little knock every turn? My father could pick it out from the far end of town.” | “Last sack’s for the Sun and Bell. Elsbet likes to start her pastry before dawn.” |
| Matthias, bell ringer · cathedral porch, beside the tower | He checks a frayed bell rope and looks towards the lake when the bell rings. Keep the central doors clear. | “Tobin reckons he can tell which of us is ringing, even in a fog.” | “I give the rope one last tug for the boats still out on the lake.” |
| Elsbet, innkeeper · [Sun & Bell](Views/SunBell.jpg), at a board outside the doorway | She crimps a pie crust, then wipes flour from her hands to greet the player. Leave the tavern entrance usable. | “If Rowan asks, the pears went in the pie. Well, most of them.” | “Ulrich’s flour, Rowan’s pears. All I need now is a little patience.” |

**Street playtest.** Walk from the fountain to the mill, then return by the cathedral. Check that Ulrich and Matthias can be approached from either side of the street, pause work while talking, and resume afterwards. Test the day and night readings, subtitles and replay with both the local and fallback outfits. Keep the existing five residents available.

**First shared routine.** Once Elsbet is in place, follow Rowan at sunset as he takes a basket of pears to her board. Leave a pie cooling there the next morning. Let the player interrupt the walk for a conversation, then have Rowan finish the delivery once. Use the outdoor board because the inn interior has its own disconnected walkable floor.

The installed pack has 28 male full-body presets, four of which are already in use. Choose distinct unused looks for the four trades, Ulrich and Matthias. Give each an original fallback for builds without the pack. Sketch a fallback for Elsbet before choosing her final model. No additional purchase is needed for the first playtest.

## Later neighbours and schedules

The following are proposals. Keep the main lanes and the approaches to doors clear. Give each new voice someone to know, a job to finish and one reason to return at a different hour.

| Resident | Day post → evening post | First line | Connection |
| --- | --- | --- | --- |
| Agnes, master weaver | Cloth gallery → inn bench | “That blue took three dips. Mind you don't brush against it.” | Dyes, clothing and guild work |
| Kaspar, gate warden | Inside Sun Gate → orchard fire court | “Wet boots, dry cloak. Come by boat, did you?” | Road conditions |
| Leona, ledger keeper | Priston National Bank counter → counting room | “Two marks in the book and a cut in the tally. Now we both hold proof.” | Deposits and storage |
| Konrad, clerk of the assembly | Registry doorway → civic arcade | “Mind the wax. The seal is still warm.” | Civic notices |
| Brida, university scribe | Reading court → library desk | “A steady hand first. Then I'll let you near the good vellum.” | Keeps the spell index and directs students to Anselm for lessons |
| Jost, stone mason | Canal crossing → west quay | “Look for the little star I cut beneath the arch. My daughter chose it.” | A link between the bridges and Starwater |

## Art and interaction

- Keep the silhouettes readable from above. Use straw and rolled linen for orchard work, glazed clay and a worn apron for the potter, richer dyed wool for civic roles. Repeat the same hues in canvas and shutters.
- Work outward from the actors. The stalls have timber trays, loaves, handled jugs, pears and a brass balance. Next add a cooper's bench beside the quay, wool drying beneath the galleries, quills and wax at the bank, and a rope wheel near the cathedral.
- Keep Starwater and future portals in the paving. A person can cross the circle without accidental travel. Once destinations exist, the player should choose a destination explicitly.
- Once the delivery works on crowded streets, try short evening routes for Ulrich to the bread stall and Matthias to the tower steps. Moving Elsbet indoors needs a separate entrance transition.
- Keep spoken lines short and optional. Avoid repeated proximity chatter. Next test character facial rigs and gestures, then tune the full HUD, type, subtitle size, voice volume and language controls. New translations should share the existing line keys and use a separate voice folder for each locale.
