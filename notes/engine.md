# Engine, port and game memory (game states, party, camera, strings, triggers, level files, Frida, game calls)

Moved word for word from NOTEBOOK.md when it was split (2026-12-16). The summary and the index of notes are in NOTEBOOK.md.

  - gameMode on state 4 (23:15): West Moria's caves are free walking in state 4 with the walking flag 1 (F12
    picture: the hero standing in a cave, minimap road); a level load is state 4 with the flag 0 ("other").
  - gameMode on state 5: a message word != 0 is "message" (quest banners in state 5; Cross closes them), the
    walking flag 1 is "explore" (state 5 is also free walking in parts of Eregion), else "film". Results screens
    can be state 5 too (hero in the arena far below).
  - Game state 7 is free roam too (zones past Trig_Zone056 at (-163, -225)): the plain port walked on there (run20,
    state 7, hero 17 m further); the walking flag 0x3B26E4 reads 1 walking, 0 with the Start menu open (RAM diff
    s7_walk / s7_menu). gameMode() takes 6 and 7. Before the fix the walker stopped there and the test scripts
    looked frozen.
- LEVEL PACKS GIVE THE WHOLE LEVEL (2026-11-29 19:40-20:30, Claude). The port extracted the disc to
  C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\build\disc\DATA\GAME\E0xC\E0xC0y.SCP (East Moria = E01C\E01C04.SCP).
  tools\scpdump.py lists / extracts resources with the port's own reader (source\tools\tta_textures.py):
  - 'coll' = 'PSCD' collision blocks (+0x30 vertex count, +0x34 triangle count, +0x40 vertex offset, +0x44 index
    offset; float x, y, z, u16 triangles). PROVEN: all 8 Havok subparts the mod read in RAM in East Moria equal one
    of these blocks vertex for vertex (same world coordinates). East Moria: 26 blocks, 24406 triangles; RAM holds
    only the zones streamed in (about 2400). tools\collfile.py builds research\scp\e01c04_coll.bin, shaped like a
    RAM dump, so gridprobe.py / floorsat.py / subparts.py read the whole level.
  - 'Cnam' = id -> name table (u32 id + 28-byte name, from +16; ids 1000+). 'Cact' = one record per entity:
    'TCAt', size, id, class, position x y z (+0x10); class 0xaf0 = triggers (+0x1c flags, region link 'aRSL' ->
    'Crgn' index). This is the full trigger table with names and places, zone triggers included (Mau1..Mau6_ZoneTrig,
    *_MapTrigger, *_TeleportTrig, *_Enc*_Trigger, *_ArenaTrigger).
  - 'LuaS' = the level script, Lua 4.0 bytecode; tools\lua40.py prints it as pseudo-code
    (research\scp\e01c04\level.lua.txt). Zones are loaded by the script: SendMsg(self, 900, 0, 0|1, {zone ids})
    inside scripts[N] run by triggers; story flags gSavedGame_*Finished; 3301 to entity 1218/1228 = turning
    random-encounter zones on/off (Hall3_Mausoleum_RandomEnc, Hall3_PostMausoleum_RandomE).
- Trigger objects (Ghidra 0x1b6498, the fire; 0x26bfd0 runs the level script's scripts[n](self)): handle
  signature 0x00020AF0 at +0x24, +4 name id, +0x10 the scripts[] index run on entry, +0x18 a second script
  (direction), +0x1c the placement blob (position at blob+0x70), +0x20 flags: bit 0 = has fired (one-shot), bit 2 =
  fires every time (zone, camera, sound triggers). tools\triggers.py prints "script N fired|ready|repeat"; goalwalk
  skips fired ones (it went 350 m back for a film long played, 21:37).
- Level script messages: SendMsg(self, 900, 0, 1, {zones}) sets the zones kept loaded; (7, 0, 71, ID) teleports the
  hero to entity ID (a *_PIW placement: Cat2_TeleportTrig -> Mau_PIW (104.66, 97.23, -40.57), seen in game);
  (1500, ID, 502, 1|0) turns trigger ID on/off; (3301, ID, 200|201) random-encounter zones on/off.
- gameState 5 also means "a prompt is offered" (the save point's X): the state stays 5 while the hero walks near a
  save point or in the Mausoleum west room. A battle can run in state 6 (Hall3, 20:30): battle = Menu0 built
  (0x3b1064 - 0xc == 1), not the state.
Each fact with how it was proven (file and line, log line, in-game test).
Native PC port, US build (2026-11-28, Claude, headless runs of game\tta.exe; logs research\port\run1.log, run2.log;
RAM dump research\port\ram_15000.bin, state research\port\states\forest_14900.state; tools\gdec.py on Ghidra):
- The port builds and runs on this PC: pad_explore.txt from a new game reached free roam in the Eregion forest; 15000
  game frames in 111 s headless (faster than real time), a hidden window run held 58 frames/s.
- Every game text passes through the string lookup 0x190a68(key) -> text (TTA_STR_TRACE): memory card message, title
  "New Game" / "Load Game" / "More", battle actions with hints ("crd_Aspr_hlp" -> "Attack a single target."), names
  ("npc_wraith1_nm" -> "Ringwraith Shadow Captain"), "[dam] HP", tutorial tips "tut_adventure", "tut_chests", "Quest
  Journal updated", the Epic Scene question with Yes / No, loot "Berethor: [num] [item]" + "3rd Age Gondorian Scouting
  Shield". One hook there gives the text of every screen; the caller (ra) tells which screen asked.
- Party list 0x3a6e50 (from the port's notes): count +8 = 2 in the forest; member 0's actor 0x00cd11e0 at
  +0xba4, position x, y, z at actor+0x40 (-228.43, -40.72, -195.71) and a copy at +0x50: the same world coordinates
  as the PAL disc (Chest_054 at -227.88, -40.81, -201.10 in both). Game state word 0x3a5294 = 6 while exploring (5 film
  or prompt, 3 battle, port notes).
- Map record table *(0x3dff84) = 0x00874080 "manC", 1675 records in Eregion (same table as PAL's Cnam).
- Entity pool head (US) 0x003BAD18 (PAL was 0x003BA118): same slot layout, slot 0x00cd7bc0 = name id 0x6d2
  "EregionChest_054", type +0x88 = 0x22, position +0x40. The scanner's data reads carry over with new addresses.
- The game's teleport 0x11a880 (Ghidra, named TeleportActor) (actor, position*, flag): writes the position to
  actor+0x40 and +0x50, updates the actor's matrix (0x15aa30), and when the actor is the player (0x15c030) and flag != 0
  runs the region check. Lua's TeleportToPos calls it. A native call replaces the PCSX2 route's memory writes.
- Lua API of the level scripts (strings next to TeleportToPos): actors, encounters, combat, popups, containers; no walk,
  path or navigation function. The game has no pathfinder to call (agrees with the PAL finding).
- Havok collision is in the code: strings castRay, LtHeightField, hkCollisionFilter, pSphereCollisionGeometry*.
- Camera (Ghidra on 0x1aabb8, the camera update, + live reads in both copies 2026-11-28): table 0x3dff00, entries
  of 0x1c: render context +0, camera object +4, active byte +8. Camera object: eye x, y, z at +0, look-at point at
  +0x10 (the hero's head, 2 m above his position), a horizontal direction at +0x20. The eye sits 0.2-1 m behind the
  head (the over-the-shoulder view of the captures). The stick's up walks along eye -> look-at: held 100 frames,
  up gave rel 0 degrees in four samples, left +75, right -75, down -165 (the camera swinging after the hero).
  0x3B5F70 (PAL camera + 0xC00) matched in the player's game but held (0, 0, 1) in the test copy: not used.
- Walking flag 0x3B26E4 (PAL 0x3B1AE4 + 0xC00): 1 while walking freely, 0 with the Start menu open (live reads in
  the player's game and the test copy). gameMode(): state 3 battle, 5 film, 6 + message kind != 0 message, 6 +
  flag 0 menu, 6 + flag 1 explore.
- String table: each key is followed by its text ("qst_1101_nm\0Journey to the Elf Outpost\0" at 0xbd22a6; the
  lookup 0x190a68 returns that text's address); other copies of the key sit in key lists. nav.cpp reads it there.
- The controlled hero is the party member the camera looks at, NOT always slot 0 (2026-11-29 06:16, test copy,
  dump research\port\rohan_village.bin): party 0x3a6e50, count +8 = 5, actors at +0xba4 + k*0x20; slot 0
  (0xcce6c0) stood parked at (-169, 403, 2) on a 10-triangle stub while the camera look-at (514.4, 2.56, -85.0)
  sat 1.4 m over slot 4 (0xcd11e0, 514.4, 1.14, -85.0). game.cpp heroActor() now picks the slot nearest the
  look-at (within 5 m), keeping the last one otherwise; the planner then found a 23-waypoint route there.
- The world's y points UP (live: the camera's look-at point, the hero's head, 1.3 m over his feet in y; scanner
  "выше" for markers agrees; the port notes' "y down" is render space). Off the meshes the hero keeps his height:
  teleported to y 0 over RecMap / Hadhod he walked at y 0. Teleported 3 m over a mesh floor he drops onto it
  (-36.6 -> -39.63); 3 m under it he stays under it and walks there (-42.6). So a teleport goes half a metre over
  the floor. At (2.5, -81.5) the hero could not move at all (the run 2 "Застрял" spot).
- Trigger handles (tools\triggers.py): 125 Trig_* in Eregion, among them Trig_Zone01..056 all over the level,
  doors Trig_LOutTeleport (-38.7, -11.3, -220.2), ROutTeleport, LLOutTeleport, LROutTeleport, zone links
  Trig_Teleport_7_to_8 / 8_to_7 / 8_to_11 / 11_to_8 / 19_to_27 / 27_to_19, Trig_Turnback01/02, Trig_EndLevel_Travel
  (88.9, 14.4, 74.9). A teleport into Trig_LOutTeleport changed nothing (no load, same meshes, state 6). Port notes:
  the level scripts load zones with SendMsg(self, 900, 0, 0, {zones}) (Lua SendMsg binding 0x266758).
- Frida on the port: tta.exe keeps its symbols; nm (kit\ucrt64\bin\nm.exe) gives func_0x<guest> addresses,
  args (rdram, ctx, rt), guest registers at ctx + 16 * n. session.detach() hangs after Interceptor use: the tools
  end with os._exit. MemoryAccessMonitor on rdram caught no writes (not usable here).
- Calling a game function from inside a hook (call_game) is unsafe: 0x190a68 called from the tick with a bad key
  address never came back (pc 0x1908f0 / 0x31d830) and the main loop froze (test copy 03:25, and the PLAYER's game
  03:36, which they had to close). Safe way, proven: request_call queues it as the main loop's next call (pc =
  function, ra = the loop's jal 0x216118 again; both call sites 0x1c0150 and 0x1c36b0 have a nop delay slot and
  test v0 after), as tta_debug.cpp does for StartEncounter.
- Port build (2026-11-28): tta_build.py deletes every file under source\ that release_files.txt does not list
  (remove_stale_sources): our tta_access.cpp vanished and the link failed until apply_patch.py listed it there.
- Port kit compiler: g++ from kit\ucrt64 links only with GCC_EXEC_PREFIX and LIBRARY_PATH set as tta_build.py's
  configure_gcc_paths does (else "undefined reference to __mingw_fe_dfl_env"); access.dll is built without -static
  (only -static-libgcc -static-libstdc++ and static winpthread) and imports Windows' own DLLs only.
- A std::thread object still joinable when the game exits ends the process with "terminate called without an
  active exception" (exit 127): the DLL keeps its threads behind pointers it never destroys at exit.

- Port recon (moved from the Recon stage line): The port is open source
  and built on the player's PC, so the mod can live inside it: BozoEngine's override registry
  (bozo::port::Registry::registerFunction(guest address, handler)) runs our C++ on the game thread at any game function,
  with full RAM access, and can call the game's own functions. Every registered address must be in
  runtime\*.cpp as a literal (tools\tta_overrides_list.py feeds the recompiler), so a new hook address needs a rebuild
  (incremental, minutes), not a new port.
- The loader in the port (moved from the Injection stage line): Route: loader built into tta.exe
  (port_mod\runtime\tta_access.cpp + tta_access_api.h, put in by port_mod\apply_patch.py, which also patches
  tta_port.cpp (installAccess after installDebug), tta_main.cpp (accessSetRam, accessWrapPad) and lists our files
  in source\release_files.txt). The loader is on only when game\access\ exists; it logs to access\loader.log, hooks
  0x216118 (main loop tick, chained before tta_debug's), 0x190a68 (string lookup) and wraps the controller input,
  and loads game\access\access.dll from a copy in access\loaded\. Proof (headless and hidden runs): loader.log
  "hooks: tick 0x216118 (chained), string lookup 0x190a68; 11148 game functions callable", "controller input
  wrapped", "access.dll loaded (load 1)"; access.log "ThirdAgeAccess build ... loaded (load 1)".
