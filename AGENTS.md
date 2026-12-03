# Repository Guidelines for oiuvbot

`oiuvbot` is the branch deployed on our Mists of Pandaria 5.4.8 realm (client build 18414). `origin/playerbot` is upstream. `oiuv/oiuvbot` is our published server branch. The bot module lives in `modules/mod_playerbots/src/`. The [README](README.md) covers dependencies and the [coding standards](doc/code_standards.md) cover C++ changes.

## Merging upstream

1. Start with a clean checkout. Switch to `playerbot` and run `git pull --ff-only origin playerbot`. Keep local server changes on `oiuvbot`.
2. Switch to `oiuvbot`, review the new upstream commits and merge `playerbot`. Prefer the upstream implementation where both branches fix the same behavior. Keep a fork-specific change when it covers a verified case upstream still misses.
3. Review `git diff playerbot..oiuvbot` against the safeguards below. Check `git merge-base --is-ancestor playerbot oiuvbot` and inspect the SQL delta from the **last deployed commit**. Preserve historical migrations already recorded by deployed databases.
4. For a new upstream fix, branch from the latest `playerbot`, submit one focused PR per fix, and apply the same change to `oiuvbot`. Keep this guide on the server branch. When upstream accepts a fix, merge it back and remove duplicate code where the behavior matches.

## Runtime differences to preserve

- **AI lifetime.** Each `Player` owns an atomic `shared_ptr<PlayerbotAI>`. Callers, including `OnAfterUpdate`, keep a strong reference throughout use. Disabling a bot or logging it out detaches its AI. Its last reader can finish before destruction. During review, follow `GET_PLAYERBOT_AI` through `PlayerbotMgr.cpp` and `mod_playerbots.cpp`, especially lookups that cross an update or logout.
- **Asynchronous bot login and guild eligibility.** In `PlayerbotHolder::AddPlayerBot` and `HandlePlayerBotLoginCallback`, discard expired or cancelled requests and duplicate logins. Recheck guild-based control against the master's current guild roster. For `addclass`, check for a player guild before creating the session and again after login hooks, before giving the master control. A candidate that joined a player guild while waiting must be skipped.

The fork also retains `2026_11_30_00_world_darkened_horror_health.sql` in its migration history. The shared `2026_12_02_00_world_darkened_horror_health.sql` sets the final multiplier to 2 on both branches.

## Production configuration

The operator's inventory is `G:\LoA-Pandaria-Playerbots-Server\CONFIG-CHANGES.md`. The baselines are [worldserver.conf.dist](src/server/worldserver/worldserver.conf.dist) and [playerbots.conf.dist](modules/mod_playerbots/config/playerbots.conf.dist). Keep deployment overrides in the active `.conf` files and credentials on the host.

### World server

| Setting | Shipped default | Production |
| --- | --- | --- |
| `LoginDatabaseInfo`, `WorldDatabaseInfo`, `CharacterDatabaseInfo`, `PlayerbotsDatabaseInfo` | Template MySQL login | Deployment login on loopback TCP 3306. The respective schemas are `auth`, `world`, `characters`, `playerbots` |
| `Console.Enable` | 1 | 0 |
| `MaxCoreStuckTime` | 0 | 120 s |
| `PlayerSaveInterval` | 900000 ms | 300000 ms |
| `WorldUpdateTimeLogInterval` | 0 | 10 s |
| `RealmZone` | 1 | 16 (zhCN) |
| `Appender.Server` | `2,2,0,Server.log,w` | `2,2,0,Server.log,a` |
| `Appender.DBErrors` | `2,2,0,DBErrors.log,w` | `2,2,0,DBErrors.log,a` |
| `Logger.perf` | Absent | `3,Server` |
| `Rate.XP.Quest` / `Rate.XP.Explore` | 1 / 1 | 2 / 10 |
| `Rate.Drop.Money` | 1 | 5 |
| `Rate.Drop.Item.Uncommon` / `Rate.Drop.Item.Rare` / `Rate.Drop.Item.Epic` | 1 / 1 / 1 | 2 / 3 / 2 |
| `Rate.Drop.Item.Referenced` (referenced loot rolls) | 1 | 2 |
| `Rate.Honor` / `Rate.Reputation.Gain` | 1 / 1 | 3 / 3 |

### Playerbots

Every setting in this table has the `AiPlayerbot.` prefix.

| Setting | Shipped default | Production |
| --- | --- | --- |
| `RandomBotAutologin` | 1 | 0 |
| `MinRandomBots` / `MaxRandomBots` | 500 / 500 | 0 / 0 |
| `AutoGearCommandAltBots` | 1 | 0 |
| `ManualInitMaxQuality` | `"unlimited"` | `"epic"` |
| `AddClassAccountPoolSize` | 50 | 100 |

Production also sets these `AiPlayerbot.AltMaintenance` suffixes to `1`: `Bags`, `Food`, `Reagents`, `Consumables`, `Potions`, `TalentTree`, `Pet`, `Skills`, `ClassSpells`, `AvailableSpells`, `Mounts`, `Glyphs` and `GemsEnchants`. For example, `AiPlayerbot.AltMaintenanceClassSpells = 1`. All 13 are absent from the shipped template. `TrainerAction.cpp` defaults each one to true.

## Local build and verification

After **every server build**, deploy that build to `G:\LoA-Pandaria-Playerbots-Server` and test it locally. Mirror the production gameplay, logging and watchdog settings above. Keep the local database connections, credentials and data paths. The three intentional gameplay differences are in the active local `playerbots.conf`. Keep their shipped defaults so the test realm exercises automatic bot login:

```ini
AiPlayerbot.RandomBotAutologin = 1
AiPlayerbot.MinRandomBots = 500
AiPlayerbot.MaxRandomBots = 500
```

The local startup scripts reference both `worldserver.conf` and `worldserver.verify.conf`. Keep their production overrides in sync. Local infrastructure also has its own `DataDir`, `SourceDirectory` and `MySQLExecutable`. The test host disables `SOAP.Enabled`, `BeepAtStart` and `FlashAtStart` and uses `Logger.playerbots = 3,Console Server` for diagnostics.

1. Configure the existing out-of-source build with `cmake -S . -B build`. Build both programs with `cmake --build build --config RelWithDebInfo --target worldserver authserver`.
2. Shut down the local realm cleanly. Run its `update-from-oiuvbot.ps1 -UseExistingBuild` with PowerShell 7. Check the revision, paired EXE/PDB files, and the upload ZIP under `build/bin/`. The updater backs up changed binaries and affected local databases before applying pending SQL.
3. Start `authserver` and `worldserver` with the active local configs. Wait for `World initialized` and bot startup, then run `python headless.py --host 127.0.0.1 --account TESTACC --cmd login` from `contrib/headless-client/` with `MOP_PASSWORD` set for a local test account. This verifies both server handshakes. Exercise any changed gameplay separately and report what was tested. The operator deploys the ZIP to production.
