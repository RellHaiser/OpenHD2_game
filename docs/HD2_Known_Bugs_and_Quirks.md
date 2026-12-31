# HD2 Sabre Squadron port: known bugs and quirks (game client)

As of 10 December 2026.

The list was made in the decompilation, [HD2_SabreSquadron](https://github.com/RellHaiser/HD2_SabreSquadron), which "main" and "this repository" mean here. OpenHD2 fixes many of them: [the fixes](HD2_1.12_Improved_Fixes.md).

## Scope and classification

This is the list of bugs and oddities in the Sabre Squadron game client that a modernization pass could fix, drawn from the port as of commit `423c027c`. The port's main branch keeps the original's behaviour, bugs included, so most items below are in both the original and the port; fixes are meant for a separate branch or repository.

**What was reviewed.** The original is `HD2_SabreSquadron.exe` v1.12 (2,277,376 bytes as shipped, SHA-1 `a29293e0…b020`, 18 October 2004), read through its unpacked copy `HD2_SabreSquadron_unpacked.exe`. The port builds it as `OpenHD2.exe` from `src/` without `HD2_DEDICATED`, against the engine port `LS3DF.dll`. It is runnable and has been played through several missions and in multiplayer; 10,777 of the original's functions are ported and no live game logic is known to be missing.

**Sources.** The port's in-code markers (`Quirk kept` for preserved oddities, `Fix:` for crash and memory bugs already fixed), the run notes (`_re/RUNNING.md`), the triage of unported code (`_re/TRIAGE.md`), the scripting language reference, and the source, with the most serious items checked against the original in Ghidra.

**Relation to the server document.** The game can host a listen server, and it then runs the same server code as `HD2DS_SabreSquadron.exe`. The server-side network bugs in [HD2DS_Known_Bugs_and_Quirks.md](HD2DS_Known_Bugs_and_Quirks.md) therefore also apply to a game hosted from the client; they are summarised here, not repeated.

**Classes used below.**

| Class | Meaning | Default action |
| --- | --- | --- |
| Original bug | Wrong result, crash risk, uninitialised read or desync in the 2004 code | Fix, behind a compatibility check where other players can see it |
| Original bug, already fixed | Crash or memory bug the port fixes (`Fix:`) without changing play | Keep the fix |
| Quirk | Odd but behaviour-defining; missions, players or original servers may rely on it | Preserve by default; gate any change behind an option |
| Port issue | A problem of the port itself: open, untested or dependent on a patched engine | Resolve before relying on the port |

**Severity.** High: crash, memory or save corruption, or a multiplayer desync. Medium: a wrong result players notice. Low: cosmetic or latent.

## Summary

The most urgent problems are in multiplayer: a server the game joins can crash it or write into its heap with one command (C1-C6), and a game it hosts can be taken over by any joining player (the server document's N1-N12). Single-player bugs are mostly wrong results, not crashes; the port already fixes 610 of the original's crash and memory bugs.

| Area | IDs | High | Medium | Low | Default action |
| --- | --- | ---: | ---: | ---: | --- |
| Network, as a client | C1-C14 | 6 | 8 | 0 | Fix first; wire format unchanged |
| Network, as a host | N1-N12 (server document) | 6 | 4 | 2 | Fix with the server |
| Voice chat | V1-V5 | 1 | 1 | 2 | Open: it may be replaced |
| Simulation, AI and vehicles | B1-B18 | 1 | 11 | 6 | Fix behind an option |
| Interface | U1-U9 | 0 | 5 | 4 | Fix |
| Saved games, profiles and data | F1-F7 | 0 | 4 | 3 | Fix; keep saves readable both ways |
| Process and platform | X1-X4 | 0 | 1 | 3 | Fix |
| Port issues | P1-P8 | 2 | 4 | 2 | Resolve |
| Behaviour-defining quirks | Q1-Q25 | | | | Preserve; gate changes |
| Original bugs already fixed by the port | 610 `Fix:` sites | | | | Keep the fixes |

## Network

A server the game joins can crash it or write into its heap with a single game command: player slots and counts from the server index the player table unchecked. When the game hosts, its own clients have the same power over it as over a dedicated server. All items are original bugs the port reproduces.

Under all of them, `C_BitStream`'s reads (`net/bitstream.cpp:44-97`) never check how much data was received, so any count or index can also read past the packet.

### As a client: what a server can do

C1, C2, C5, C7 and C8 were checked in the original's `C_GameApp::HandleClientCommand` (0x00728820) in Ghidra; C3 and C4 were read in the port, which follows the original.

| ID | Where | What happens | Severity |
| --- | --- | --- | --- |
| C1 | `net/net_commands.cpp:404` (game command 4, chat) | The sender's 32-bit slot indexes the player table unchecked; the pointer found there is then used for the chat bubble and team. | High |
| C2 | `net/net_commands.cpp:603-663` (command 21, full state) | An 8-bit count replaces the player table with that many entries, then the local player's entry is written: a heap write past the table when the count is small. `m_state` is cast to `C_game` unchecked, and the 32-bit actor slot goes to `CreateSoldier`. | High |
| C3 | `net/net_session.cpp:543` (connect complete) | The local slot is the server's reply byte masked to 0-127 against 32 players, with no size check; it then indexes the player table throughout the client. | High |
| C4 | `game/game_rounds.cpp:968` (`RespawnPlayer`, command 3) | In co-op, `++players[slot].livesUsed` runs before the `slot < count` test: an out-of-bounds write with the server's 32-bit slot. | High |
| C5 | `net/net_commands.cpp:559` (command 17, kick); `net/net_players.cpp:192` | `KickPlayer` indexes the player table with the server's 32-bit slot unchecked. | High |
| C6 | `net/net_transport.cpp:344-366`, `:196`; `net/net_channel.cpp:59` | As on the server: a connection is matched by id alone and takes the sender's address, so any host can inject into or take over the server link. The 2-bit channel can be 3 against 3 channels; the packet size is unchecked. | High |
| C7 | `net/net_commands.cpp` (command 5) | A 32-bit count drives a loop of 6 reads each with an empty body (stripped debug drawing): a hang or a read past the packet. | Medium |
| C8 | `net/net_commands.cpp` (commands 12, 22, 15) | Team assignment reads slots until a terminator with no limit and writes through a null squad soldier when the squad is empty. The 7-bit vote kind indexes 67 entries. The respawn screen calls `GetGame()` with no null test. | Medium |
| C9 | `net/net_players.cpp:337-362` (`ReadScores`) | The lives loop walks a fixed number of slots, past the table after C2 has shrunk it. | Medium |
| C10 | `net/net_object.cpp:531` | Replication creates a new object for any id the server names: unbounded allocation. | Medium |
| C11 | `game/actors_module.cpp:873-890` | A message for a missing temporary actor is left unread, so the rest of the packet is misparsed. A candidate cause of the type-25 crash seen under Wine. | Medium |
| C12 | `net/net_session.cpp:893-904` (`S_ServerStatus::Read`) | A 32-bit count from a server's status reply drives `push_back`: memory exhaustion. | Medium |
| C13 | `net/gamespy_browser.cpp:998-1069`, `:1245` | The master-list parser does not check popular-value indices or remaining length, and reads keys up to a NUL in an unterminated buffer. From the GameSpy SDK. | Medium |
| C14 | `net/net_search.cpp:308-338`, `:530-551`; `net/gamespy_gcd.cpp:272` | The CD-key challenge packet is not terminated before `strlen`, a datagram under 4 bytes gives a negative length, and any host can answer the key check. | Medium |
| C15 | `game/game_app.cpp:823` and the `Fix:` list | (Already fixed by the port.) Names and chat were used as `printf` formats and server-browser names copied unbounded. | Fixed |

Smaller quirks: a server's rules overwrite the client's frame limit, ping and inactivity limits (`mp_settings.cpp:209`); joining calls the Windows XP firewall API on the system (`net_session.cpp`, `Connect`); server-list replies are matched by address only.

### As a host: what joining players can do

The game's listen server runs the same `HandleServerCommand` (0x00727bd0) as the dedicated server, so the server document's N1-N12 apply to a game hosted from the client, against the host player's own machine:

- **N1:** any joining player can run console commands on the host (`map`, `kick`, `port`, `maxfreq`, `exec`).
- **N2:** player slots are chosen by the client and unchecked; chat writes at a chosen index.
- **N3, N4:** one datagram can crash the host; connections can be hijacked.
- **N5, N7:** votes can be forged and passed by one player; the default admin password is a constant.
- **N8:** the joiner's name is copied with `strcpy` (`net_messages.cpp:455`).

Two differences from the dedicated server: the host's network tick runs at the render frame rate, so a slow frame stalls every client, and hosting a dedicated server from the menu launches `hd2ds_sabresquadron.exe` from the working folder. Hosting a co-op game with two players joined was tested on the port on 2026-12-24.

**Large messages are lost.** The transport (`net_socket.cpp`) sends a message of 500 bytes or more in parts, through one queue for all the players, up to 20 ms apart. Every second all the objects of the mission's start are sent whole in one message, over 1000 bytes on a large map. Its last part then reaches the last players after the next message, and the transport drops it as late. What is sent as differences in between, as the cars' places are, goes on from a wrong place for them. Measured on Sicily2 with two clients: the second got none of 18 such messages. Submersibles, dogs and planes are sent so that it does not matter to them (`actor_net.cpp`).

### Voice chat

The voice chat is DirectPlay Voice on the session's own DirectPlay objects (`net/net_voice.cpp`, the voice block of `net/net_session.cpp`). A server offers it with a codec (`voicechat`, none in the original's `Default.cfg`), and a player takes part with *enable voice-chat* in the options, off by default. It is wired up from the menu to the network, but parts of it were never finished.

Windows has had no DirectPlay Voice since Vista: `CoCreateInstance` gives `REGDB_E_CLASSNOTREG` for its client, server and audio test (checked on Windows 11). V1-V4 were checked in the original's machine code; none was reproduced in a running game.

| ID | Where | What happens | Severity |
| --- | --- | --- | --- |
| V1 | `net/net_session.cpp:570`, `:646` (`StartVoiceClient` 0x00724740, `UpdateVoiceTeam` 0x00724940) | **Crash** of any client with the voice chat on, on a server with a codec, when its voice client could not be made: always since Vista, and before it when the audio check fails. `Init`'s result is ignored and the wrapper kept without a client; at the next spawn `UpdateVoiceTeam` tests only the wrapper and calls `SetTransmitTargets` through null (0x00724a6b). A player hosting from the game crashes too, which ends the session for all. Still in OpenHD2 with DirectPlay's transport (the default on Windows); the native one starts no voice. | High |
| V2 | `net/net_session.cpp:633` (`UpdateVoiceTeam`) | (Already fixed by the port.) The team's players went into an array of 16 on the stack, unchecked: a 17th overwrote the return address. | Fixed |
| V3 | `game/player_profile.cpp:1039`; `net/net_game.cpp:858` (`SetVoiceValue` 0x0072edf0) | The volume slider does nothing: its 0 to 100 is multiplied by 0.01 and truncated, so it gives 0, or 1 at the very end. The volume is on DirectSound's scale, hundredths of a decibel from -10000 to 0, where 0 is full volume. | Medium |
| V4 | `net/net_game.cpp:278` (`Close` 0x0072e8b0) | The voice client and server are stopped only if this machine's own voice option is on. A server with a codec but the option off keeps its voice server after the session has closed. Latent. | Low |
| V5 | `net/net_session.cpp:408-416`, `:607` (`MakeVoiceBuffer` 0x00724840) | Unfinished: both message handlers are empty, so nothing shows who is talking; the 3D buffer for a player's voice (5 m to 20 m) is never made, as nothing calls it. | Low |

How it was meant to work, for a replacement:

- The server forwards each player's speech (`DVSESSIONTYPE_FORWARDING`) and does not mix it. The codecs are `vr12`, `sc03`, `sc06`, `truespeech`, `gsm`, `adpcm` and `pcm`.
- There is no key to talk: the microphone opens by itself on speech, with automatic recording level (`DVCLIENTCONFIG_AUTOVOICEACTIVATED`, `DVCLIENTCONFIG_AUTORECORDVOLUME`).
- Everyone hears a player who has just connected; from the first spawn, only the player's team. The list of who hears is made by the speaker's client, again at spawns only, and the server does not check it.
- The dedicated server has no voice client (DS 0x0077bcc0 is empty), so V1 does not reach it. It goes on without voice when its voice server cannot start.

## Original bugs still present in the port

Outside the network code, the original's remaining bugs are mostly wrong results rather than crashes: AI that sees or picks targets wrongly, vehicles stepped in the wrong time unit, and saved games that drop part of an object's state. All are marked `Quirk kept` in the source; 96 of the client's 240 reachable quirk sites are bugs, the rest are in the quirks section.

### Simulation, AI and vehicles

| ID | Where | What happens | Severity | Fix risk |
| --- | --- | --- | --- | --- |
| B1 | `vertex_anim.cpp:373` | A one-frame vertex animation with a random start and no ping-pong computes `rand() % 0`: an integer divide fault. No shipped animation has one frame, so only modded data crashes. | High (latent) | Low |
| B2 | `car_net.cpp:570` | One `static` 300 ms timer is shared by every car, so with several cars only the first after each tick sends wheel slide, gear, steering and revs. | Medium | Low |
| B3 | `car_net.cpp:509` | A car driven on another machine has its wheel contacts updated with milliseconds where seconds are expected. | Medium | Medium |
| B4 | `vehicle_solve.cpp:646` | Steering towards a point passes `timeDelta * 1000`: AI and scripted vehicles ease their steering 1000 times too fast. | Medium | Medium |
| B5 | `rigid_body_step.cpp:443` | `StepBox` compares the squared move with the unsquared skin, so small moves reuse last step's contact planes. | Medium | Medium |
| B6 | `sight.cpp:682`, `:737` | A frame that is not a human or dog registers a null sight target; observers then get no record for it or any target registered after it. | Medium | Medium |
| B7 | `melee_tracker_ai.cpp:1707` | On a multiplayer client a remote dog's facing is set to its received velocity; the received direction is dropped. | Medium | Low |
| B8 | `melee_tracker_ai.cpp:1354` | A dog's target score is about 1e6 for every candidate, so the first live one wins, not the nearest. | Low | Medium |
| B9 | `melee_tracker_movement.cpp:483` | `QueuePopBack` can leave the index at -1; the dog's animation sequence then reads `m_queue[-1]`. | Medium | Low |
| B10 | `melee_tracker.cpp:296`, `:1306` | A dog's first move divides by a zero frame time (infinite velocity for a frame), and heard-sound timestamps mix milliseconds with microsecond-counter units. | Medium | Low |
| B11 | `decorators.cpp:411` | Ground decorators sample the light map with no bounds check; one placed off the map reads outside the buffer. | Medium | Low |
| B12 | `air_attack.h:52` | `SetTarget` on a shot-down plane puts it back into its attack run with no target. | Medium | Medium |
| B13 | `junkers88.cpp:557` | When one engine's blades fall, the other engine's damage part is moved; part counts follow the wrong engine. | Low | Medium |
| B14 | `vehicle_start.cpp:376` | Tyre type 0 never gets its surface-table lookup, so its grip is wrong on every surface. | Low | Medium |
| B15 | `car_mission.cpp:262` | After a restart a client's car is solid even when the server disallows vehicles. | Low | Low |
| B16 | `seat_weapon.cpp:1026` | A vehicle weapon's reload starts whatever the item's `Reload` returns. | Low | Medium |
| B17 | `air_attack.cpp` (`Fly`) | An attacking plane climbs by 2 / the upward part of the normal of what is below or ahead of it. For a wall that is upright but for rounding that is millions, so the plane turns straight up or down, down also through the ground. Seen twice on Sicily2, with a player hosting. | Medium | Low |
| B18 | `car_mission.cpp` (`ShowWreck`, `RestoreModel`), `vehicle_damage.cpp` (`CrackGlass`) | A crack changes the texture of the pane's first material. The pane's own copy of the material is lost when the car takes the wreck's meshes, or its own again at a restart: those belong to the model in the cache, which all cars of the kind share. So when a wreck's pane shares its material with other parts, they all turn into cracked glass, on every wreck of the kind (in the game's data the Citroën's). After a restart a pane that was broken cannot show cracks, or shows the wreck's texture. | Low | Low |
| B19 | `seat_weapon.cpp` (`Fire`, 0x004c4780), `shots.cpp` (`C_ProjectileShot::Tick`) | A vehicle's gun goes wrong at vehicles close by. In third person it aims at where the crosshair's line meets the other vehicle's collision box, which is as wide and as long as the vehicle everywhere up to its highest point, not at the vehicle seen behind it. The muzzle is lower than the camera, so the shot rises through that point and passes above the vehicle, or above its hit zones: no damage. Worked out for two Panzer IIIs, none of the shots at the front counts with 3 m between the muzzle and the box, half at 4 m, and only from some 20 m on as many as with a right aim. And a cannon whose muzzle is in the other vehicle's box (side by side, the turret turned) shoots through it, since a box is met only where a shot enters it. | Medium | Low |

Smaller ones of the same kind: `vehicle.cpp:445` multiplies speeds by 3.6 twice, `car_tables.cpp:66` keeps material 255 from the previous map, `submarine.h:63` returns null from `LeaveSeat`, `car_mission.cpp:54` leaks the charge visual, and `geffects.cpp:1494` leaves glass vertex buffers locked.

### Interface

| ID | Where | What happens | Severity |
| --- | --- | --- | --- |
| U1 | `interface_rollmenu.cpp:400` | The Ju 88's roll menu has no way out, and an occupied seat is still offered. | Medium |
| U2 | `interface_command.cpp:1673` | A pick-up ordered on a car, submarine or static weapon targets the occupant of the seat whose number matches the menu entry. | Medium |
| U3 | `interface_rollmenu.cpp:533` | The ammunition pick-up entry counts items of type 1 (or 0), not the held weapon's ammunition. | Medium |
| U4 | `squad_menu.cpp:1157` | In one-soldier missions the automatic pick loops until it finds a living soldier among the first 30 of the roster: a hang if there is none. | Medium (latent) |
| U5 | `game_menu.cpp:1037`, `:1267` | The team-change confirmation reads the first soldier of an empty squad, and the substitute-weapon search reads an item definition that can be null. | Medium (latent) |
| U6 | `equipment_screen.cpp` (13 sites) | The inventory screen reads profile, soldier and item definitions without null checks; only bad data crashes it. | Low |
| U7 | `interface_map.cpp:910`; `interface_inventory.cpp:1332` | With more than 15 multiplayer zones the map shows none; the right belt's capacity is never drawn. | Low |
| U8 | `menu_state.cpp:582`; 7 menu files | The menu and its sound are updated twice a frame, and with the menu the network game behind it, which then runs at double speed on that machine (fixed in OpenHD2 1.14, not in the 1.12-compatible version); seven screens leak when they fail to build. | Low |
| U9 | `font.cpp:42`, `:428`, `:567`; `text_box.cpp:161` | GDI handles are deleted again on a second `Close`; U+FFFD is written as 2 UTF-8 bytes instead of 3. | Low |

### Saved games, profiles and data files

| ID | Where | What happens | Severity |
| --- | --- | --- | --- |
| F1 | `animation_actor.cpp:656` | `LoadGame` reads only the first chunk, so an animated object's held flag is lost on load. | Medium |
| F2 | `melee_tracker_movement.cpp:954` | Loading restores 4 of the dog's 0xB4-byte movement queue: the indices come back, the queued moves do not. | Medium |
| F3 | `vehicle_state.cpp:704` | A glass part's saved state is not restored (`CrackGlass` is called instead), and dented glass keeps its dents through `RepairParts`. | Medium |
| F4 | `game_save.cpp:280-356` and each `LoadGame` | Saved games are version-checked, but each subsystem trusts its chunk's actor ids and counts. Saves are interchangeable with the original game, which constrains any format change. | Medium |
| F5 | 9 `LoadGame` and 10 `ReadProperties` parsers | An unknown chunk is entered and never left, so its contents are read as the object's own; four `SaveGame` / `LoadGame` failures go unread. Shipped data is fine; modded maps and damaged saves misparse. | Low |
| F6 | `player_profile.cpp:436` | A key missing from a profile file takes the previous key's value. | Low |
| F7 | `mission_loader.cpp:390`, `:436`, `:1045`; `mp_zone.cpp:115`; `xml_node.cpp:170` | The mission loader keeps stale ids after a failed header read; an empty `""` attribute fails to parse in the multiplayer map XML. | Low |

The mission script engine's original bugs (C1-C15, E1-E10, R1-R17, K1-K10) are catalogued in [HD2_Mission_Scripting_Language.md](HD2_Mission_Scripting_Language.md), section 10. For players the weightiest are R1 (`Delay(0)` stalls a script forever), R12 (a script can free itself while running), R13 (string variables are not saved) and K10 (`HUMAN_KillAllInBox` kills players too).

### Process and platform

| ID | Where | What happens | Severity |
| --- | --- | --- | --- |
| X1 | `net/net_console.cpp:49-62` | The CD key is read from the registry into a 0x40-byte buffer with no type check and no terminator if the value fills it. | Low |
| X2 | `game/app.cpp:707-715` | The game turns off the system-wide Sticky Keys hotkey and restores it on exit; whether a crash restores it is unverified. | Low |
| X3 | `net/net_console_commands.cpp:228`, `:535`, `:563` | The console (`-c`) tokenizer reads past an unclosed quote, `maxfreq` is checked only for 0, and `listobjectives` crashes with no game loaded. | Low |
| X4 | `game/app.cpp:857`, `:905`; `net/net_session.cpp:322`; `net/net_search.cpp:565` | The game will not start without a valid CD key in the registry ("Wrong CDKey", exit -3000). Joining an internet game first runs a CD-key check with the server: no answer from the server's key socket (the port + 2) ends the join, and the client's answer is built from the stored key (a null key crashes it). CD keys are obsolete: Steam and GOG sell digital copies without unique keys. | Medium |

## Original bugs the port already fixes

The port fixes 610 crash and memory bugs of the original client, marked `Fix:` in the source (620 sites; 10 more are the port's own earlier mistakes, and 5 are server-only). The fixes avoid the fault and otherwise keep the original's behaviour; any rewrite must keep them.

| Kind | Count |
| --- | ---: |
| Null dereference | 250 |
| Buffer overrun | 99 |
| Out-of-range index | 68 |
| Uninitialised read | 54 |
| Type confusion | 36 |
| Leak | 36 |
| Use after free | 16 |
| Format string | 15 |
| Infinite loop | 10 |
| Division by zero | 10 |
| Wrong free | 3 |
| Other | 13 |

By what triggers them: 267 by map or script data, 236 in normal play, 65 by saves, profiles or settings, 15 by a server the client joins, 16 by a client of a game it hosts, and 11 by both.

**The most significant for players:**

- `game_app.cpp:823`, `loader_screen.cpp:220/279`, `interface_rollmenu.cpp:103`: player names and chat relayed by the server were used as `printf` formats. A player named `%n` could crash every client in the game.
- `net_search.cpp:73`: server names and addresses in the server browser were copied with `strcpy` at any length; a listed server could overflow a client that only browsed it.
- `gamespy_browser.cpp:1287`: a browser message shorter than its header hung the client forever.
- `car_net.cpp:543`, `car.h:82`, `car.h:340`, `car_net.cpp:305-335`, `car_seats.cpp:49/344`: car, wheel, part and seat-weapon messages indexed past their tables (out-of-bounds writes).
- `module.cpp:54`: a message's module id was not range-checked; the call went through the globals after the module table (seen as a crash under Wine).
- `heavy_fire_support.cpp:123/645`, `controller_messages.cpp:396`: air-strike and inventory-check messages indexed past tables or read null definitions.
- `heavy_fire_support.cpp` (`RemoveArtillery`): the end of an artillery strike (item 244, 14 s after the call) crashed every client of a network game. The "under way" flags are indexed by the team, 2 on a client, which is one past them: the low byte of `g_vertexAnimModule`'s vtable pointer (0x0089b474, written at 0x00472405).
- `interface.cpp:1529`, `interface_signals.cpp:921`: the radar and the signals target kept a human who had been deleted (a player who left) and read freed memory.
- `game_menu.cpp:303`, `game_app.cpp:278`: the in-game menu freed its stock pointers twice; the app restarted a state it had just deleted.
- `interface.cpp:524`, `interface_command.cpp:1182/1207`: squads of more than six wrote past the HUD's panel and line buffers every frame on the command map.
- `player_profile.cpp:700/849`, `profile_roster.cpp:69/137/250`, `key_bindings.cpp:451/464`: profiles and key bindings wrote uninitialised values, copied names unbounded, and misparsed short records.
- `ai_controller.cpp:686`, `checkpoint_network.cpp:308`, `script_module_save.cpp:272/425`: a save game with a chunk cut short looped forever or read stale data.
- `actors_module.cpp` (`C_TemporaryActorsList::WriteState`): a mine placed armed in a mission's `items.dat` has no owner, and a host read its owner's id through null (0x0047842e; the dedicated server's 0x0049533e). Any multiplayer or co-op map with such a mine crashed its host when the map started with players connected, when a player joined or when a round restarted. Single player never sends this state, which is why Africa 2 to 4, Burma 2 and Czech 6 can have them. On the original, a co-op map must leave its mines unarmed (pick-ups).
- `item_defs.cpp` (`C_ItemDef::GetModel`): the civilian hat (item 224) and the knit cap (230) had no model, and a hit on the head that knocked one off crashed in `C_TemporaryActorsList::DropItem`. The game has both models, with wrong names: `d_ci_cap.4ds` has a mesh called `B_ge_lodAF`, and the cap's file is `B_en_kulich1.4ds`, not the `b_en_kulich` of `items.sav`. Both are found now, and seen on the head.
- `item_defs.cpp` (`C_ItemDef::GetModel`), `actors_module.cpp` (`C_TemporaryActorsList::DropItem`): an item whose model file is missing crashed the game or the server as it was thrown away, and a client of a network game did not see it on the ground. It happens with an item mod whose `items.sav` names models that are not installed. Ammunition gets the original's box (`w_ammo`) then; anything else without a model stays with its owner.
- `checkpoint_search.cpp:76`, `mission_loader.cpp:112/219/330/659`: fixed 10,000-point arrays overran on large AI networks, and map object names were used as `printf` formats: custom maps could crash the game.
- `melee_tracker.cpp` (`Tick`, `Update`, `RestartMission`): a dog on the map crashed every client of a network game at its first tick (0x005d56dd), as only the server makes a dog's controller. `human_combat.cpp` (`IsFriendOf`): a co-op host crashed as it loaded a mission with a dog and an enemy, as the dog was read as a human.

Every site is marked `Fix:` in `src/`; `grep -rn "Fix:" src` lists them all.

### Fixes that change what players see

These go beyond avoiding a crash. They matter when comparing the port with the original side by side, or when sharing saves.

| Where | Change from the original |
| --- | --- |
| `vehicle_params.cpp:250` | The vehicle blob writer stores two values it used to duplicate. Car data in the port's saves differs from the original's. |
| 15 format-string sites (`game_app.cpp:823`, `loader_screen.cpp`, `interface_rollmenu.cpp`, `player_profile.cpp`, `key_bindings.cpp:288`, ...) | Names and text containing `%` show literally instead of being expanded or garbled. |
| `main_menu.cpp:617/2518`, `profile_roster.cpp:137` | Typed names are capped at 99 characters; soldier and session names are cut to their fields. |
| `interface_rollmenu.cpp:152` | Supply boxes with more than 10 items and vehicles with more than 9 seats drop the extra entries; the original overwrote the chosen entry. |
| `loadout_presets.cpp:152` | Fewer than four presets are laid out one per row. |
| `interface.cpp:1529` | A deleted human's radar blip vanishes at once instead of fading. |
| `interface_map.cpp:940` | An objective without its parts is not shown; the original showed it half set up. |
| `geffects.cpp:876` | A frame that is not a light but is named like the lightning light no longer flickers. |
| `squad_commander.cpp` (5 sites) | Squad orders skip allied NPCs and members the player took over. |
| `human_special_moves.cpp:180` | A human's collision is restored after a wall push; the original left them non-collidable. |
| `human_idle.cpp:369` | No random seat swap for a living occupant. |
| `debris.h:43` | Wheel debris no longer fades or stays at random. |
| `ai_movement.cpp:318` | A one-point path counts as arrived. |
| `formation.cpp` (`IsFormationLeaderStill`), `squad_controller.cpp:653` | A formation leader moving slower than 0.1 m/s across the ground counts as standing, so float noise in a standing leader's position no longer turns the followers' slots round it (issue #25). |
| `melee_tracker_ai.cpp:1776`, `melee_tracker_movement.cpp:1599` | Dogs send no uninitialised velocity; the slope-slide path is always off. |
| `squad_actions.cpp:1340`, `team.cpp:382` | Swapping a uniform with a non-human fails; removing a team member shows the right member. |
| `ls3df/src/igraph/itexture.cpp` (`DecodeDdsPixels`) | Bullets hit a texture from a 16-bit 5:6:5 `.dds` file. The original never fills the copy of such a texture that its collision tests read, so they went through or not by what the memory held. |
| `common/os_files.cpp:114` | If a directory cannot be entered, nothing is deleted; the original deleted in the current directory instead. |
| `submarine.cpp`, `melee_tracker*.cpp`, `train.cpp`, `air_attack.cpp` | Submersibles, dogs, trains and attacking planes work on the clients of a network game; the original sends nothing about them ([more](HD2_1.12_Improved_Fixes.md#actors-the-original-left-out-of-network-games)). |
| `net_session.cpp:266`, `mp_settings.cpp:310` | When hosting: works without DPNSVR on IPv4, and the server description writes the keyword's name instead of garbage. |
| `transport_dplay8_setup.cpp` (`OpenHost`) | Hosting takes the first device with an IPv4 address; the original took the first of all, which can be an IPv6 one. |

## Port issues and open problems

The port plays, but it needs its own engine DLL, and two problems seen in co-op play are unexplained.

| ID | Where | Issue | Severity |
| --- | --- | --- | --- |
| P1 | `README.md`; `_re/RUNNING.md` | The original `LS3DF.dll` cannot be used: its `S_vector::operator*(S_matrix)` and kin write 16 bytes into 12-byte results, which MSVC 6's stack layout hid. With a modern compiler the port crashes loading a mission. | High |
| P2 | README, "Known problem" | A crash while healing a teammate in a co-op game, on a port client; other heals worked. No crash report has been seen. The unchecked slot writes C1-C5 are candidates. | High |
| P3 | `_re/RUNNING.md` | Dropped enemy weapons seen floating above the ground in co-op. The client places a resting item where the server says, as the original does; not yet compared with the original client on the same server. | Medium |
| P4 | `game/module.cpp:57` | A module message of type 25 crashed a client under Wine. The port now drops the rest of the packet; what put the stream out of step is unknown (C11 is a candidate). | Medium |
| P5 | build settings | Game results, saves and network quantization depend on x87 floats at 24-bit precision (`/arch:IA32`, `_controlfp(_PC_24)` in `app.cpp:628`). Any move to SSE2 or 64-bit changes them. | Medium |
| P6 | `game/app.cpp:399-417` | The frame limiter waits on a 10 ms multimedia timer: about 96 frames a second at 96% of real time. The original's own ratio was not measured. *(OpenHD2: fixed, with a high-resolution timer and an exact clock, Q21.)* | Medium |
| P7 | build settings | The port is large-address-aware; the original is not. Like the original it has no DEP and no ASLR (base 0x400000, not relocatable). | Low |
| P8 | `_re/RUNNING.md:57` | `vtable_audit.py` (which had looked for the engine beside the checkout, not in `ls3df/`, and so compared nothing) now compares 751 slots and also tells pointers from integers. `ISND_source::SetSound` and `CreateJointOverride` / `Add` no longer differ. Its new check found arguments that only break in 64-bit, since fixed: `IntersectFrame`, `PickFrame`, `GetLightIntensity`, `Relight` (a float passed as an integer), `SetPoseWeight` (likewise), `Reproject`, `SaveShot`, a texture's `Lock` and the driver's `Init`. `I3D_joint::UnknownA8` (slot 0xA8) is still past the LS3DF header, behind a debug switch. | Low |

**Not yet tested:** hosting from the game with another player joined; missions past loading other than Training, Snowball and Africa 1, 2, 5 and 6; the squad orders that need particular gear; a side-by-side measurement of combat balance against the original.

**Documentation drift.** `_re/RUNNING.md:75` still warns that `app.cpp` was ported before the later rigour, but `app.cpp` and `game_app.cpp` have since been diff-tested against the original (`_re/COVERAGE.md`, 2026-12-07). `RUNNING.md` lists windowed mode as untested while the README lists it as tested. Its engine section is also stale: the sky (`backdrop_visible.patch`), saved-game loading (`joint_uninit.patch`) and rain fixes it says to apply by hand are all in this repository's `ls3df/` now (LS3DF main `d8ced1c`). The mission scripting reference's own port bugs (its P1-P12) are all fixed.

## Quirks that define behaviour

These are odd but part of how the game plays and runs: missions, AI tuning, players' habits and original servers may depend on them. Keep them by default and gate any change behind an option. Of the 243 `Quirk kept` sites, 240 can run in the client; 144 are quirks rather than bugs, most of them small interface details.

### Gameplay

| ID | Where | Behaviour | If changed |
| --- | --- | --- | --- |
| Q1 | `human_control.cpp` (`SetLeader`) | *(Withdrawn, 30 December 2026: not in the original.)* The scale of the followers' formations was said never to be written, so that every follower's place was the leader's. It is the squad commander's own (`C_SquadCommander::m_formationScale`, 0x0089ad40 + 0x110), which `UpdateScale` writes through the object: 3.75 m to begin with. Earlier versions of the port had it as a separate variable that stayed 0, and followers crowded and circled round a standing leader (issue #134). | |
| Q2 | `car_callbacks.cpp:201` | In multiplayer a car hurts no human for 3 s after anyone leaves any of its seats: an exploitable no-roadkill window. | Medium: vehicle combat |
| Q3 | `car.h:66` (`Hit`) | The ray that finds which car part was hit starts at `pos - 2*dir`, moved back twice. | Medium: hit zones and damage |
| Q4 | `vehicle_collide.cpp:243` | Dents and wear use the largest impulse of the step so far, not each contact's own. | Medium: vehicle damage rates |
| Q5 | `vehicle_setup.cpp:636` | The ballast "sort" inserts at the wrong index; nothing is sorted. | Medium: vehicle handling |
| Q6 | `mission_loader.cpp:146` | Without `check2.bin`, `check.bin` is opened but never read: those missions get an empty AI checkpoint network. | Medium: AI on old maps |
| Q7 | `bike.cpp:495`, `door.cpp:531`, `junkers88.cpp:1904` | A collision volume's sphere centre is the frame's bound centre in the frame's own space. | Medium: collision |
| Q8 | `car.h:450` (`IsSimulatedHere`) | A car with no driver counts as simulated here when there is no local human. | Medium: who simulates idle cars |
| Q9 | `seat_weapon.cpp:927`, `:659`, `:1083` | `PlayShot` ignores the barrel it is given (each machine alternates on its own); a barrel with no lower elevation limit is held at its top. | Low |
| Q10 | `bike.h:30`, `:46` | `Drive` ignores its speed argument; the bike keeps its 7 km/h top speed. | Low: scripts |
| Q11 | `vehicle_parts.cpp:34` | The deform group number is read at a fixed offset, so `BUMPER`, `MIRROR` and `LIGHT` deform groups are always 0. | Low |
| Q12 | `mine.cpp:253`; `train.cpp:321` | A mine's explosion is centred 0.4 m above it; a train missing a wagon frame never starts. | Low |
| Q13 | game behaviour, also in the original | An item now and then will not move from backpack to pouches in multiplayer (seen with a clam mine). | Low |

### Interface and camera

| ID | Where | Behaviour |
| --- | --- | --- |
| Q14 | `interface_command.cpp:1827` | Inverted mouse on the command map negates the frame's shared input value, which other readers then see inverted too. |
| Q15 | `first_person_view.cpp:589`, `:657` | Bringing the first-person weapon back towards a lowered stance tests the wrong way round, so it jumps to -0.2 at once instead of easing; the muzzle flash light is switched off again every frame after it ends. |
| Q16 | `camera_module.cpp:470`, `:1133`, `:1250` | Vehicle and turret camera pitch is wrapped by pi, not 2 pi, when it leaves -pi to pi; the wanted direction is not a unit vector. |
| Q17 | 70 sites in menu and HUD files | Drag depths, text placement, leaked screens and similar small details, kept for pixel-identical menus. |

### Process and platform

These shape how the game starts and runs. Changing them is low risk for play but affects launchers, shortcuts and community fixes.

| ID | Where | Behaviour |
| --- | --- | --- |
| Q18 | `game/app.cpp:104-150`; `game/game_app.cpp:148-193` | Switches are found with `strstr` anywhere in the command line, folder names included: a folder named with ` -c` puts the game in console mode and hides its window. |
| Q19 | `game/app.cpp:83-96` | Video settings are a 0x23-byte `LS3D_setup` blob read only from `HKLM` (under `WOW6432Node`). The port checks the version of the value it read; the original compared the current settings' own version, so it always passed. |
| Q20 | `game/app.cpp:674-727` | An instance mutex and a broadcast message stop a second copy; exit result 2 restarts the executable. |
| Q21 | `game/app.cpp` (`LimitFrameTime`) | The game advances in whole milliseconds, once a frame, and the frame limiter holds a frame at 10 ms or more: never above 100 frames a second. A frame that was held counts as 10 ms even when the wait took longer, so the game's clock falls behind. Measured on the 64-bit port (December 2026): 96.5 frames a second, and the game 3.6 % slower than real time. The original was not measured. OpenHD2 fixes the clock ([Q21](HD2_1.12_Improved_Fixes.md#simulation-always-on)); 100 is the default limit, and `FrameLimit` sets others. |
| Q22 | `net/gamespy_browser.cpp:811`; `net/gamespy_qr2.cpp:178` | The server list and master server are fixed to `gamespy.com` hosts, which no longer exist; internet play needs a DNS or hosts redirect. *(OpenHD2: `openhd2.org` hosts, a community master; no redirect needed. `multiplayer.toml` can name another.)* |
| Q23 | `net/net_session.cpp` (`Connect`); `net/net_create.cpp:26` | Joining or hosting calls the Windows XP firewall API on the system. Its version test (`major == 5 \|\| minor == 1`) is also true on Windows 7; on Windows 8 and later it does nothing. |
| Q24 | `game/mp_settings.cpp:209-237` | A server's rules overwrite the client's frame limit, ping and inactivity limits. |
| Q25 | `net/gamespy_util.cpp:1007` | GameSpy's unique id is written to `HKCU` (`Crypt`); everything else in the registry is only read. |

## Recommended fix order

Start with multiplayer input: those fixes need no protocol change, because the game can validate what original servers and clients already send.

1. **Make the client safe against servers (C1-C14).** A capacity-checked `C_BitStream`; every slot, count and index from a server checked against the player table and its own table before use; the local slot checked on connect; bounds tested before the respawn write; the server link bound to the server's address.
2. **Make hosting safe (N1-N12).** Apply the server document's network fixes to the shared code: carry the sender's connection into the command handlers, require admin for console commands, count one vote per player.
3. **Stabilise the open port problems (P2-P4).** Reproduce the co-op heal crash under the checked build, compare dropped-item placement with the original client on one server, and log the stream position whenever the module-type guard fires.
4. **Fix saved-game state loss (F1-F4)** without changing the save format, so saves stay readable by the original game; add length checks to each subsystem's loader.
5. **Fix the interface bugs (U1-U5)** and the latent hangs and null reads in the menus.
6. **Modernize the platform (Q18-Q25, X1-X3, P5-P7).** Real argument parsing, per-user settings, a configurable master server (done in OpenHD2, Q22), no system firewall changes without asking, a high-resolution frame timer (done in OpenHD2, Q21). Pin x87 behaviour with tests before any SSE2 or 64-bit move, then turn on DEP and ASLR.
7. **Fix simulation bugs behind an option (B1-B18).** Several run on every machine in a multiplayer game (B2, B3, B7, B15), so ship them to clients and servers together or leave them off by default.
8. **Leave the quirks (Q1-Q17) as they are** unless a mod asks for a change, then gate it.

Keep every existing `Fix:`, the original's wire format and the save format throughout: original servers, clients and saves must keep working.

## Sources

- This repository at commit `423c027c`: `src/` (excluding `src/tier1`), `ls3df/`. Paths in the tables are relative to `src/game/` unless they start with another folder.
- `README.md` and `_re/RUNNING.md`: status, bugs found by running and playing, open problems.
- `_re/TRIAGE.md` and `_re/COVERAGE.md`: unported code and test coverage.
- [HD2_Mission_Scripting_Language.md](HD2_Mission_Scripting_Language.md), section 10: the script engine's bugs and quirks.
- [HD2DS_Known_Bugs_and_Quirks.md](HD2DS_Known_Bugs_and_Quirks.md): the dedicated server's list, whose network items apply to hosting.
- Ghidra, `HD2_SabreSquadron_unpacked.exe`: `HandleClientCommand` (0x00728820) and `HandleServerCommand` (0x00727bd0).

Items marked "latent" or "unverified" were found by reading and have not been triggered.
