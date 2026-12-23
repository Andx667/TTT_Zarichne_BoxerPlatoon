# Boxer Platoon - Torske (TTT_Zarichne_BoxerPlatoon)

Arma Reforger co-op mission of the Tactical Training Team on the Workshop map Zarichne: a Boxer platoon attacks from the east through Torske to the bridge and holds the hill west of the river. It is a mission, not a mod for others to build on: prefer the game's Scenario Framework and settings over scripts.

- **Prefix**: `TTT_ZAR_`
- **Project**: `addon.gproj` in the root of the repo. There is no dev project, so everything in here belongs to the mission
- **Players**: TTT Factions - Bundeswehr (`TTT_BW`), slots through TTT Lobby. **Enemies**: FIA on the objectives, USSR as the counter-attack
- **Other mods**: TTT Resupply, TTT Shields, CRX Enfusion A.I., ACE Anvil. The full list is in `addon.gproj`
- **Briefing**: `Briefing.md`, in German

## Guiding principles

When a rule below conflicts with these, these win.

1. **Smallest change that solves the problem.** Targeted fixes over rewrites. Don't refactor, rename or reformat outside the task; propose it separately.
2. **Simple over clever.** No new abstraction layers, generic managers or configurability nobody asked for. A helper earns its place when it is used in several places today.
3. **Reuse before you write.** If the game or a dependency already provides it, inherit from it or call it. The repo should only contain what is specific to it.
4. **Be a good neighbour.** Other mods change the same vanilla classes and prefabs. Always call `super`, override as little as possible, keep public contracts stable.
5. **Match the surroundings.** Follow the patterns of the file and folder you are editing.
6. **Done means verified and documented.** It compiles and loads in Workbench, the briefing is updated, and you say what was and wasn't tested in game.

If a task is ambiguous or seems to need a large change, propose the approach and a smaller alternative before writing code.

## Specific to this repo

| Layer | Content |
|---|---|
| `default.layer` | AI world with the CRX settings, game mode |
| `players.layer` | Player groups and Boxers |
| `enemies.layer` | Objectives, enemies, triggers, tasks (Scenario Framework) |
| `lines.layer` | Lines and labels on the map |
| `neighbours.layer` | Distant battles of the neighbouring units |

- Squad slots come from the TTT Factions prefabs. Don't override `m_aUnitPrefabSlots` in the world.
- TTT Lobby handles respawn, mission end and debrief. Don't add an automatic mission end.

Decided by the user, don't change without asking:

- The FIA hold objectives 1 to 4. The USSR only comes as the counter-attack after objective 4.
- Some differences between the briefing and the world are intended surprises. Ask before you "fix" one, and don't describe it in this public repo.
- All tasks have `m_eTaskNotificationSettings 0`: no pop-ups. New tasks get the same.
- An objective counts as cleared when our side clearly dominates the area, not only when every enemy is dead.

## Scenario Framework and AI

- **AI ignores its waypoints?** Check first whether the slot found any. Name the waypoint slot itself in the waypoint set, not its layer: a layer that starts after the slot is still empty, and the AI silently gets the default 30 m defend waypoint.
- A slot without a waypoint also gets that default, so "no waypoint" doesn't mean "stay put".
- A layer set to `ON_TRIGGER_ACTIVATION` needs something that spawns it, such as the finish action of a task. The attacker list of a defend task only counts attackers.
- CRX fields on a slot (hold position, combat type, investigate) only work with `m_bConfigFilesSettingsOverrideExclude 1`. The hold position is where the soldier spawns, and moves to where a move order ends.
- Don't force the combat type TRENCH: CRX needs the trench it detects by itself at spawn.
- The CRX fields on the mission header are mostly not read. Set them on the AI world in `default.layer`.
- **Don't teleport AI into the houses of Zarichne**: they die from collisions. Use spawn positions and waypoints.

## The game as the baseline

There is no CBA or ACE to lean on by default; the vanilla systems fill that role.

| Need | Use |
|---|---|
| Behaviour on an entity | A `ScriptComponent` on the prefab, set up through `[Attribute()]` |
| Changing a vanilla class | `modded class`, `super` first |
| Reacting to change | The class's `ScriptInvoker`s (`Insert`, and `Remove` in `OnDelete`), not polling |
| Delays and repeated checks | `GetGame().GetCallqueue().CallLater`, removed in `OnDelete` |
| State for all machines | `[RplProp()]` with `onRplName`, `Replication.BumpMe()` on the server |
| Interactions | `ScriptedUserAction` in the prefab's `ActionsManagerComponent` |
| Objectives, triggers, spawning AI | Scenario Framework areas, layers, slots and actions |

Read the vanilla script before you build on it, and name the class or function in the comment if the code depends on how it works. Published source: <https://github.com/BohemiaInteractive/Arma-Reforger-Script-Diff>.

## Enforce Script

- Every class, enum and config starts with `TTT_ZAR_`. So does every member or method added to a vanilla class through `modded class`, so it can't clash with another mod.
- Tabs, braces on their own line, `m_` members with type letters (`m_bBooting`, `m_fRange`, `m_aSlots`, `s_` for static), a `//---` line between methods, as in the vanilla scripts.
- `//!` comments on classes and non-obvious methods: what it is for, which machine it runs on, which vanilla behaviour it relies on. Not what the code does line by line.
- Guard clauses with an early `return`. Null-check every `FindComponent` and `Cast`.
- Log with the tag `[TTT]` and a `LogLevel`. No log spam in normal operation.
- Workbench plugins go in `Scripts/WorkbenchGame`, test-only code behind `#ifdef WORKBENCH`. Remove it when it has done its job.

Known traps:

- A `modded class` **with a constructor** on a `[BaseContainerProps]` class makes every config drop its fields of that type ("Unknown keyword/data"). Plain fields and static members are fine.
- Changing the state inside its own invoker (such as `SetPower` in `m_OnPowerChanged`) is a recursive invoke and throws. Do it a frame later.
- What a component needs from other entities may not exist yet in `OnPostInit` or `EOnInit`: init order between entities is not guaranteed.
- World Editor play mode runs without a mission header: `GetGame().GetMissionHeader()` is null there.

## Replication and performance

- The server decides. Check every client request again on the server; a hidden button is not protection.
- Guard server logic with `Replication.IsServer()`. UI and local player logic doesn't run on a dedicated server.
- Set `RplProp`s on the server only, then `Replication.BumpMe()`. A late joiner must end up with the same state, so don't rely on an RPC alone for anything that lasts.
- Play mode in Workbench is host and client in one and hides most replication bugs. Peer Tool or a dedicated server shows them.
- Costs multiply by every entity and client. No per-frame work where an invoker or a slow `CallLater` does it. Hooks that run for every hit, item or character leave early and cheaply.

## Prefabs, configs and other resources

- A resource is referenced as `{GUID}path`. **Always commit the `.meta` file**, never invent or copy a GUID, and look up the real one before writing a reference. Move and rename inside Workbench, so references stay intact.
- Inherit from the vanilla or dependency prefab and write only what differs. Component and slot IDs must match the parent's, otherwise you add a second one instead of changing the first.
- Overriding a vanilla prefab or config (same path and GUID) affects every mission. Check in Workbench that the original entries are still there next to ours.
- An inventory that is too small drops what doesn't fit at spawn, without an error. Check volume and size as well as weight.
- `.et`, `.conf` and `.layer` files can be edited as text. Save or discard open edits in Workbench first, or it overwrites the file; reopen the resource afterwards.
- Workshop mods have their own licenses. Refer to their files by name; don't copy them into this repo without checking the license.

## Workbench

- **Start it with the addon folders.** With only `-gproj`, local dependencies are not found ("dependency can't be added") and the scripts don't load. Open `addon.gproj` and pass `-addonsDir` with the TTT repos (Factions, Lobby, Resupply, Shields), the game's `addons` folder and the Workshop download folder, separated by commas.
- Dependencies are only read at start: restart Workbench after changing an `addon.gproj`.
- Errors are in `Documents/My Games/ArmaReforgerWorkbench/logs/<newest>/console.log`. Look for `SCRIPT    (E)` and `Can't compile`, and compare with a run before your change: vanilla and other mods log errors too.
- Before you trust a test after a script change, check that the log shows a recompile. If a reload did nothing, restart Workbench.
- Never close or kill a Workbench you didn't start: the user may have unsaved work in it.

With the enfusion-mcp tools (seen with 0.6.1):

- They copy handler scripts to `Scripts/WorkbenchGame/EnfusionMCP/` in the open project. Git ignores that folder here, but it must be **deleted before publishing**.
- Only one Workbench holds the connection. Check with `wb_state` that it is the project you mean.
- `wb_open_resource` on a world may time out although it loads; the log tells. `wb_reload` often does nothing.
- `asset_search`, `game_read` and `game_browse` can come back empty. Then read the game directly: `addons/data/resourceDatabase.rdb` has the GUIDs, the `data*.pak` files have prefabs and scripts (`FORM`/`PAC1`, `FILE` chunk tree, zlib). Extract to a scratch folder, never into the repo. `api_search` works for class members.
- `wb_entity_modify` can't set properties inside array items. Edit the layer or prefab as text instead.
- To look up game data, use the plugin *TTT: Dump resources* in this project. New or changed plugins need *Script Editor > Build > Reload WB Scripts*, by hand.
- Workbench callbacks such as `QueryEntitiesByAABB` can't use a `FileHandle` of the plugin. Open the file in append mode inside the callback.

## Briefing and git

- `Briefing.md` is for the players, in German. Keep grids, strengths and tasks in step with the world, except for intended surprises.
- Commit or push only when the user asks. One topic per commit, with a plain imperative message such as "Line the platoon up behind its Boxers".
- Publishing and versioning are done by the user in Workbench. GitHub only hosts the most recent code: no version tags or releases.

## Verification

1. The project loads and the scripts compile without new errors in the log.
2. Start the mission in Workbench and check the part you changed: do the AI spawn, hold and move as planned?
3. Check the chain of objectives if you touched a trigger, task or layer: each one must start the next.
4. Re-read the diff: only the intended entities changed. Workbench may rewrite a whole layer on saving.
5. Say what still needs testing, above all a dedicated server with several players.

Report a test only if you ran it. Writing a file or registering a resource doesn't show that it works in the game.

## Don'ts

- No scripts where the Scenario Framework or an attribute does the job.
- No moved objectives, changed factions or enemy strengths beyond the task.
- No new mod dependencies without asking.
- No hand-made GUIDs, no missing `.meta` files.
- No Arma 3 habits: no SQF, CBA, `config.cpp`, HEMTT or PBO here, and Arma 3 numbers (ranges, weights, limits) don't carry over unchecked.
