# The Windbell exchange

This is an opt-in, local multiplayer economy for the Development build. It shares fights, gathering, progression and a market. The normal app still opens the standalone game with its original 12-coin rehearsal purse. No user save is imported. No content, account or credential leaves the computer.

## Play on Mac

Use the UE 5.9 toolchain in [DEVELOPMENT.md](DEVELOPMENT.md). The local tools need Python 3.9 or later and a C++17 compiler named `c++` or selected with `CXX`. Use a private build with the licensed local monster meshes and clips. Missing types are unavailable. Launch the packaged game once to let macOS create its app container.

From the project root, run each line in a separate Terminal window. Set `PRISTON_APP` to the absolute path of a particular Development app in **each** window if it lives outside Builds/Mac. Wait for READY before opening clients. Cedar is an optional third player.

```sh
./Scripts/Economy/play_mac.sh server
./Scripts/Economy/play_mac.sh Aster
./Scripts/Economy/play_mac.sh Birch
./Scripts/Economy/play_mac.sh Cedar
```

The launcher uses port 18391 on loopback. Override `GUILD_PORT` consistently if occupied. Quit each client with Command-Q. Stop the server with Control-C. Relaunch with the same names to resume. The four terminal commands never reset a profile.

1. Start Aster and Birch at the Sunwell stalls. Each has zero coins, one life potion, one vigour tonic and one stone. Press **P** on each to join party 1. Leave Cedar solo. **C** cycles the six classes and alternate Mage look, sharing a single character's progress.
2. Press **R**, then **T** to travel to Pear Rows. Wait for both names in the nearby list and the travel timer to finish. Press **A** in both windows close together to hunt. The first pull locks the eligible roster. Attacks repeat automatically. An inactive spectator earns nothing. A single Clover Knave can give 5 XP to each active partner, one coin to one player and one knot to the other.
3. **Left / Right** selects a destination. **T** travels. **E** spends stamina to sprint. Walk away from depleted sites. **G** selects a Sweetleaf site. Travel there and press **A** to gather. **F** selects the first pack. Travel and press **Q** to cast Starfall, then let the basic attacks continue. **Y** consumes a life potion to treat an injured ally. **H** retreats to town. Defeat restores HP at East Bell and preserves the bag.
4. At home use **Up / Down** to inspect each stack. **B** buys the selected stall good. **U** uses or toggles equipment. **S** sells a permitted unworn good. Buy boots, a belt and a plain clasp. Equip the clasp and press **J** with a stone and two coins to upgrade. **W** teaches Waylight or restores emergency mana. **D** spends one mana for directions to the cart. **O** delivers one Clover knot for 15 XP once.
5. **K** brews a selected creature drop plus a plant for one coin. If no creature material is selected, it takes the first available in bag order. Sweetleaf is used first. Make space for life and vigour, or two of each of all three potions with the belt worn. A failed batch consumes nothing.
6. On a material row, **− / +** changes the asking price. **L** lists one unit. Check the fee estimate in the confirmation. A second player with at least two earned coins presses **M** for the displayed offer. **X** cancels the seller's oldest open listing. Sales can complete with the seller offline. Reload both profiles and check the bag and balance. A changing quote cannot silently substitute another listing.

The guild view takes over the controller and Atlas canvas. It uses timed destinations, the existing maps, models, outfit selection and basic motion. The service counter combines the town merchants. Presence is a nearby level list. Remote movement and avatars, free walking, resident dialogue, individual shop geometry, local spell trails and networked hit animation are outside this slice. Use normal launch for those standalone interactions. Do not run ordinary tours with a guild profile.

## Authority and recovery

The [Epic networking overview](https://dev.epicgames.com/documentation/en-us/unreal-engine/networking-overview-for-unreal-engine) describes client requests and server authority. This slice uses a separate local Python server, SQLite and private HTTP responses. It does not use UE actor replication. The client sends intentions through [GuildClient.cpp](../Source/Priston/GuildClient.cpp). HTTP and JSON dependencies and the local driver are excluded from Shipping. The shared [catalogue](../Source/Priston/GuildRules.h) has no Unreal dependency. The operator compiles a temporary exporter at startup. See [BALANCE.md](BALANCE.md).

- One writer holds an OS lock on the server directory. A private test file authorizes exactly one name. The server reads only its own provisioned keys, rejects browser origins and never accepts client-supplied inventory, rewards, coordinates, timestamps or currency balances. Every local OS user with access to these files or the host process must be trusted. Keep the folder private. Never expose this service on a LAN or the internet.
- One request may be in flight per controller. After a timeout it retries the same body. The server serializes validation, settlement and projection. A successful request is unique by actor and nonce and by actor and command sequence. The next sequence must be exactly one higher. A matching retry returns its original outcome alongside the latest owner view. A reused nonce with a different body, or a second command spending the same sequence, fails. Rejected requests make no ledger entry. Same-sequence corrections are allowed after rejection.
- Shared spawns have a site, generation and member slot. Kill, gather, tutorial, errand, fill, expiry and compensation identities are unique. A fresh request cannot repay the same event. The server owns target masks, pack size, casts, timers, healing and effective contributors. Nearby public data is limited to identities and levels. A market quote contains the item, ask and offer ID. The seller's identity stays in the server journal.
- Every write applies to a separate copy, verifies supply and ownership, then commits the revision, timestamps, rule version, actor, reason, signed deltas, item movements, unique business records, receipt and state in one FULL synchronous WAL transaction. The current implementation rewrites the whole snapshot. It is suitable for a local slice only. Transaction failures leave the previous snapshot intact. Unsettled fights reset on process restart. Committed deaths stay depleted. Up to one second of pure clock, travel and recovery interpolation can be lost.
- Gameplay advances in 50 ms logical steps from monotonic time. A profile stops moving after four real seconds without contact. Spawn timers pause without any connected players. Market expiry uses server UTC seconds and is swept on the server. Reloading a map replaces only that controller. A busy map load can delay travel until its polling resumes.
- Read-only analysis can run against a live database. Stop the writer before audit, maintenance or file copies. The ledger audit reconstructs item owners, signed currency, XP and hunt totals, validates equipment and bag bounds and checks accepted sequence counts. It fails closed on disagreement. Preserve a complete stopped directory, including the SQLite WAL and key files, outside source control. The launcher stores it under `~/Library/Containers/io.github.svoltolini.Priston/Data/PristonGuildV1`. Never share keys or upload this directory.

```sh
./Scripts/Economy/play_mac.sh audit
# Offline operator correction in a disposable world, after checking the journal
python3 -B Scripts/Economy/server.py "$PRIVATE_WORLD" --reverse "$ORDER_ID"
```

Corrections are compensating records. They require the buyer still owns that exact item and the seller can repay. Reverse the latest remaining sale by that seller first to restore rounding carries. No automatic sanctions. For a failed migration, stop the server and restore the complete matching directory and rule version. Version 1 starts empty. Reject other snapshot versions until an explicit migration replays, reconciles and verifies a copy. Never load a standalone purse as opening supply. To disable multiplayer, quit the local server and start the app without the launcher. The guild store remains independent of solo progress.

For a hosted milestone, move identities and credentials to an operator-controlled service. Run trusted dedicated UE movement and encounter simulation, deriving range, line of sight, cast and party eligibility from its actors. Give a transactional settlement service the authoritative event IDs. Replace the single snapshot with partitioned rows and a replicated transactional store before load testing. Use authenticated encrypted sessions, rate limits, monitoring, retention and backup testing. A listen host can alter the process and its data. This local proof makes no claim about untrusted hosts, Windows execution, internet operation or production population capacity.

## Reproduce

Use a private checkout or source/content copy for builds. Keep generated state outside Git. The helper replaces its own log, so run only one test script per build directory. The test runner archives logs per case and uses isolated Mac sandbox directories.

```sh
./Scripts/mac.sh build
./Scripts/mac.sh package
./Scripts/Economy/verify_mac.sh "$PWD/Saved/GuildProof"
mkdir -p Saved/Economy
python3 -B Scripts/Economy/rules.py > Saved/Economy/catalogue.json
(cd Scripts/Economy && python3 -B -m unittest -v)
python3 -B Scripts/Economy/stress.py
python3 -B Scripts/Economy/network_test.py "$PWD/Saved/Economy"
# Set PRIVATE_WORLD to the fresh guild-run directory printed by the previous command
python3 -B Scripts/Economy/simulate.py "$PWD/Saved/Economy/report" --live "$PRIVATE_WORLD"
open Saved/Economy/report/index.html
```

The optional `--links` argument to simulate.py reads a private JSON array of known profile pairs for trade screening. Pass `--packaged` with a separate game world alongside `--live` for the paired display used in this report. Reserve the paired mode for the three-client accelerated fixture and two-client packaged session. The ledgers stay separate.

The process test binds an ephemeral loopback port, creates a private directory and uses three client processes and a 5× clock. It kills and restarts its own server after an unacknowledged purchase. A separate test exits a writer between journal and snapshot writes. The randomized stress run uses an in-memory ledger. Only the packaged demonstration runs Unreal game clients.

To repeat the packaged party check, provision two new test names in a fresh container folder and run the server there at normal speed. In two simultaneous app processes give each a unique `-UserDir` in that container, its own `-GuildProfile=/absolute/path/Name.key`, the same `-GuildPort=18391` and `-GuildWalk=PTVVVVVVVAIHZ`. Each letter goes through the guild key handler. V adds a wait, I captures Guild.png and Z exits. Wait for the END lines and compare the same kill revision with both screenshots. Unequal loading times can cause a late arrival. Test ordinary input separately. For frame timings add `-QuickPlay -RenderOffScreen -NoSound -windowed -ResX=1280 -ResY=720 -ForceRes -NoVSync -csvCaptureFrames=350 -ExitAfterCsvProfiling` to clean launches with and without the profile. Collect the `Saved/Profiling/CSV` subtrees under separate run directories and pass their common parent to `frame_report.py`.

## Design boundary

All currency is earned inside the game. No purchase path, external deposits, claim on treasury, exchange rate, payout mechanism or external account connection exists. A possible future withdrawal concept is outside the economy and remains unimplemented. It supplies no balancing assumption or promised income.
