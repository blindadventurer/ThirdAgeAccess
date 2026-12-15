# Autowalk, the collision planner and the level maps

Moved word for word from NOTEBOOK.md when it was split (2026-12-16). The summary and the index of notes are in NOTEBOOK.md.

  - 23:33 installed access.dll build 23:25:17 e88b5624ee (md5 a369a0e7) + door links of Helm's Deep (12), Osgiliath
    (6), Minas Tirith (7) in pcsx2\access\maps (tools\levellinks.py over dev dumps of slots 9-11). MULTI-FLOOR
    PLANNER (player's plan: Helm's Deep scouting, then the planner built on its failures; old file
    research\port\collnav.before-floors.cpp):
    - collPlanFine and collReach search (cell, floor) states (state ids only for floors that exist, max 8 per cell);
      door links taken only from the trigger's own level (floor <= centre + 1 m, >= centre - 3 m); trigger-box
      costs only on the box's level; the walker drops a waypoint only on its floor (|dy| < 2.5) and says "Пришли"
      over a goal on another floor only when the plan could not reach its floor.
    - PROVEN (dev, slot 9): Gamling's marker (240.2, 25.3, 136.0) sits in the armory room UNDER the terrace (floors
      25.3 / 27.9 / 31.0 at one x, z; tools\collfloors.py reads a level's .coll); before: "Пришли" 6 m over it or
      "to the loaded edge"; after: 83 m from the stable start, down the stairs, through Trig_Armory_In_a (219.6,
      27.7, 130.0) -> (232.9, 25.3, 136.0), "Пришли" at (239.3, 25.3, 136.0) in 20 s, Cross: "Gamling: I see some
      of you are from Rohan..." then "Speak with Aragorn's friends, then return to me." Théoden's talk came by
      walking into it (Epic Scene offered). Scanner: GameSave_Stable now "Точки сохранения, 1, рядом" (was 0).
    - Regression: Eregion regwalk "Пришли" 195 s, 8 blocks; Rohan bridge "to the goal, 78 m" at once (no retry),
      no throw (plans 100-250 ms).
    - Delete skips goals reached in the last 3 minutes while another goal shows (Helm's Deep flags both armory door
      sides Blink_Arm1/Arm2: Delete went through the door and back for ever); Blink_<name> markers named by the
      started quest whose name has a word starting with the suffix (Blink_The -> Speak with Theoden ...); the
      goal-flag arrival rule only within 4 m on the goal's floor (it said "Пришли" 9.8 m short of Blink_Bak1).
    - Open from the scouting: most Helm's Deep goal markers are doors (Arm, Bak, Wal) and speak as plain
      "Метка задания"; gameMode reads "battle" during talks and treasure (state 3/6, walking flag 0).
  - 21:36 installed access.dll build 21:27:51 6e27d8fd81 (md5 d42d07a8), the player's choice "teleport + trigger
    boxes" to lower the playthrough's risks:
    - Ctrl+End / dev tp on EVERY level in PCSX2: the hero's physics body position *(*(actor+0x138)+0x30)+0xB0
      (Eregion 0x4d8260, Moria 0x51a2d0, Rohan 0x518d10; dev tp moved him 2-3 m and he settled on the floor in all
      three, 21:11-21:12). Still only onto ground the game has loaded (collFloorUnder reads RAM meshes only).
    - routes keep out of the real boxes of teleport triggers (smallest box holding a link's entry; sound areas AT_*
      and fired one-shot triggers left out) instead of 6 m squares; a plan with no way to the goal is tried again
      with the boxes only, then without bump-learned walls (see Pitfalls: one floor per grid cell).
    - ROHAN BRIDGE SOLVED (dev 21:28-21:31 from savestate 2 at PIW_Bridge): walk west 78 m, no throw to the village,
      the scripted bridge fight fought, trophies, Epic Scene offered. Forest self-check after: "Пришли" in 191 s.
    - battle: two enemies with one name no longer both "2" (ties sorted by address).
  - Autowalk: the mod sets the analog stick itself (no keys posted), re-aimed from the real camera every 3 frames;
    walls bend the heading 45 degrees per blocked 0.4 s. Chest_01 at 36 m reached in 10 s ("Пришли"); a random
    battle stops it ("Ходьба прервана"). No route map yet: a walk can stall behind walls ("Застрял ... Ctrl+End").
  - Teleport: the game's TeleportActor 0x11a880 run as the main loop's next call (request_call); Chest_013 53 m
    away, settled, Cross opened it ("Party: Longbottom Leaf"); Ctrl+Home put the hero back. Needs the tta.exe built
    03:31 or later (older loaders: "Телепорт заработает после перезапуска игры").
  - History (replaced by the rebuild below): the 04:56 walker (in the player's folder) took cells with no mesh as
    open ground and fell back to the walked map or straight walking; run 2 (research\port\walktest.log) reached 3
    of 7 markers only by walking through the void, the rest failed at walls and void. Player test 03:55: Chest_033
    unreachable by walking (wall at z -174.6), reached by teleport.
  - Walker rebuilt 2026-11-28 18:00 (test copy only; the player's folder still has the build of 04:56):
    collnav.cpp plans over mesh floors ONLY (no mesh = void, not walkable), floors rasterised with a 0.3 m margin
    (no holes at seams), no corner cutting, A* over the whole loaded ground, y up (see Havok world).
    A goal past the loaded ground gets a route to the loaded floor nearest to it ("дальше дорога ещё не
    загружена"); the walker plans again whenever the meshes change (collMeshKey every second) and waits 4 s at the
    edge for the next zone ("Дальше дороги пока нет"). No straight walking into the void any more; the walked map
    is no longer used for routes. gameMode: state 5 with the walking flag 1 and no message is free walking (inside
    the Elf Outpost). Ctrl+End only onto loaded ground (collFloorUnder), half a metre over the floor.
  - PROVEN (test copy, tools\storywalk.py, research\port\storywalk.log): from the forest start the walker took the
    real path east (zones streamed in 7 times, each plan 30-60 ms), entered the Elf Outpost: the game said "Quest
    Completed: Journey to the Elf Outpost"; then outpost -> Defend the Elf Caravan marker "Пришли" in 76 s
    (hero on the ground at y -15.9, zones streamed 7 times, the caravan battle on the way).
  - Past the loaded ground (18:05-18:25, test copy, research\port\storywalk.log): the walker goes to the loaded edge
    nearest the goal, waits 4 s for a zone, remembers a dead end (12 m) and tries the next edge (an edge: a
    reachable floor within 1.5 m of void), then walks through zone triggers and zone links (Trig_Zone*, *Teleport*)
    on the loaded ground; the hero's own 1.5 m ignore widened walls (he leaned on a fence at (-6.7, -126.9) and the
    planner shut him in). Caradhras Pass from the caravan: NOT reached. Edges tried: the east bank at (24, -113)
    and (22, -124) (screenshot: a river below; the game itself stops the hero at (26.9, -109) in every direction),
    the outpost side (-74, -162), (-44, -192); triggers 027, 028, 047, 049 loaded nothing new. The minimap there
    shows the pale walkable area going on past the loaded meshes. HYPOTHESIS: the way on is gated by the story (the
    wild men warbands at the junctions, walkthrough E5) or goes through a door / zone link the walker does not use
    yet; the minimap's road shape would show it. Timeboxed here.
  - Wall model since 18:37 (proven by the outpost and caravan walks again): a steep triangle is sampled every
    0.25 m and each cell gets only its local height range, no widening (the whole-triangle range turned
    embankments into walls; widening shut the outpost doorway); y up. Walks no longer stop for a tip: like a
    battle, the walk resumes by itself ("Пауза: сообщение, продолжу после"). Walking is refused with no loaded
    ground under the hero ("Под героем нет загруженной земли"); Ctrl+Home back only onto loaded ground.
  - Test state: research\port\states\caravan_19044.state (the caravan quest just completed, hero by the caravan).
    PS2X_STATE_SAVE_AT=<s>,... saves the hidden test copy to %APPDATA%\TLOTR_TTA_Recomp\states\slot0.state.
    Dev commands added: plan X Y Z, triggers, walktrig NAME, walls up|off|down.
  - DEPLOYED to the player's game 2026-11-29 03:47 (build 22916cfb7e, player's request: "сделай повторы и
    клавишу для Наблюдателя, потом ставь"), not yet tested by the player. New since the 04:56 build: the whole
    rebuilt walker (real ground only, zones, edges, triggers, zone links, ramps, stairs), scanner goals and Moria
    names, treasure screen, and:
    - auto-retry: "Не могу пройти" / "Застрял" / "Дальше дороги пока нет" try again by themselves from a fresh
      plan up to 3 times ("Пробую ещё раз"), 1.5 s of free walking after; End resets the count.
    - F9 (free in the port): starts the Watcher in the Water fight (Enc27_WatcherBattle, StartEncounter 0x17f040)
      when the hero stands within 40 m of the West Gate marker in free walking; elsewhere "Бой с Наблюдателем
      начинается у Западных ворот Мории. Подойдите к ним", outside Eregion "Здесь нет боя, который нужно
      запускать" (both proven on the test copy; the call itself proven before by the dev server).
  - Zone links learned (04:45, installed for the player 04:55): a jump of more than 10 m while walking is recorded
    as a link (where the hero stepped in -> where he stood after; static list for the session, not saved) and
    the planner uses it as one step (A* edge, cost 4); unlearned Teleport triggers cost +200 per cell within 3 m
    so routes do not ping-pong through them (04:19); dev "linkavoid 0|1". Learned both ways at the drummer:
    (95.9, -154.5) -> (92.9, -169.4) and (94.7, -168.1) -> (97.6, -154.1).
  - Zones also stream by distance (ZoneManager2): walking to and fro between (-7, -92) and (2, -76) changed the
    loaded triangles every second (6167 / 9373 / 12579 / 18991); the walker re-plans on each change (30-90 ms).
  - PROVEN: zones stream by walking. Past Trig_Zone056 the game posted 0x1aec98(900, 0, 1, {6 zones: 12, 13, 1, 2,
    3, 24}) and a 2947-triangle mesh (x -98..-27, z -225..-149, the outpost) appeared; the arena mesh went.
    Teleporting into a trigger does not fire it.
  - SETTLED 2026-11-28 afternoon (Frida on the test copy, see Proven facts "Havok world"): there is NO height
    field and NO ground outside the 6 meshes. The planner's rule "a cell with no mesh is open ground" is WRONG:
    those cells are void. The 3 "arrivals" of run 2 (Elf Outpost marker, Caravan, Hadhod) were walks through the
    void at the start height, outside the game's world; the failures were the same void. Next design: plan on
    mesh floors only, and reach other places through the level's own route (walkthrough below) and zone links.
- FULL MAPS OF ALL LEVELS (2026-11-29 20:50, tools\levelmaps.py -> mod\maps\<level key>.coll / .trig / .ents, copied
  to tools\pcsx2_dev\access\maps): 9 levels (E01C01 Eregion 1675_..., E01C02 West Moria 966_..., E01C04 East Moria
  1043_..., E02C01 916_..., E02C03 1421_... (112k triangles), E02C05 Helm's Deep 1041_..._Trig_Water, E03C01
  Osgiliath 1368_..., E03C02 1072_..._TriggerStart, E03C03 1152_..._player_start). The key is the mod's own level key
  (names count + two lowest ids' names). Level scripts as pseudo-code: research\scp\<pack>\level.lua.txt.
  - The mod loads <key>.coll at each level change (collSetLevel from navmapLevel; log "COLL full map"); collPlan
    plans over RAM + the file's blocks not in RAM within 120 m (window 140 m; plans 0.4-0.9 s); file-only ground
    costs 3x (the hero cannot step there before its zone loads: a ledge stop); learned blocks are cleared when the
    meshes change. Dev "fullmap 0|1". PROVEN 21:00-21:28: with it the walker found the Mausoleum's real ways
    (lower floor, then the walkway north of the hall's diagonal wall) and the bot got to the Khazad-dum bridge
    (quest 1401 completed, "Epic Scene" offered).
  - tools\reachcheck.py KEY floods the whole level from the player start, save points and PIWs (planner rules):
    about 90 % of chests, save points, quest markers and story triggers reachable on foot (1208 of 1338, 21:35);
    the rest: debug / spare / buffer objects, and places behind teleports or climbs (East Moria altar depths,
    Eregion Trig_Teleport_X_to_Y areas).
- Teleport links per level: tools\levellinks.py RAM.bin (a dump of the running level) -> mod\maps\<key>.links
  (trigger, its place, destination placement): East Moria 18 (Cat1/Cat2/Mau1 doors, Drum <-> Altar, Hall3 <->
  ChasmStairs, Hall3ToKD_fade -> KDEntryPos (189.95, 0.37, -14.2) ...), E02C01 1 so far. The mod reads it with the
  full map ("COLL n teleport links") and plans through them (Shortcut*/Test/cheat left out); tools\reachcheck.py
  follows them too (East Moria from the start only: 112 of 131 places). Dumps of the other levels are needed as
  the bot reaches them (run levellinks on research or the bot's dump at each new level).
- Deployed 2026-11-29 22:15 to the player's emulator copy pcsx2\access: access.dll with the full maps and links,
  and maps\*.coll/.trig/.ents/.links (4.5 MB). The port copies (game\access) are not updated: there collPlan runs
  on the game thread and a 0.4-0.9 s plan would stall the game.
- 00:55: the dev bot's walked maps (Eregion 163 KB, West Moria, East Moria, E02C01, Rohan so far) copied as baked
  maps (<level>.json, read only) into mod\maps and pcsx2\access\maps, so the player's walked-trail fallback has
  the bot's trails; the player's own .walked.json files untouched (old Eregion baked kept as .json.before-bot).
- Walked-trail fallback (00:40): after 6 blocked replans the walker follows the walked map's trail (navmapRoute)
  toward the plan's end when it gets closer. PROVEN 00:42: in Rohan's Warg cave (steep rock walls pass the
  planner's slope rule: 22 replans before) "walked trail: 21 points", 7 s later the camera link carried the hero
  west to (-257, 235). Build 00:40:41 in pcsx2\access and the dev copy.
- Links whose far end is past the planning window (Rohan's village camera link -> PIW_South 400 m west) were
  ignored, so the walker paced at the village toward the Stockade (00:30); collPlan now routes into such a link when
  its far end is 20+ m nearer the goal than any loaded edge ("to the loaded edge, 30 m, then 295 m left" from
  (134, 71) to Trigger_Liberate_Quest1). Build 00:34:23 in pcsx2\access and the dev copy.
- Long-route fixes (02:27-02:47, build 02:40:04, both copies): a leg aims at the link's own entry point (Rohan's
  Trigger_To_SEvillage1 sits 1.8 m off its 2 m cell's centre: the walker "arrived" at the centre and re-planned
  the same leg dozens of times a second); stepping out first only when standing within 1.5 m of the entry (4 m made
  the hero swing in and out without entering); the same leg 4 times without moving ends the leg chain;
  collWatchLinks: a teleport stood in 4 s (2.5 m) without carrying the hero is left out of routes for 10 minutes.
  PROVEN 02:46: from Morwen's SE village the link carried the hero back to the bridge (-226.6, 254.2).
- Step limit from the hero's own walking (02:17, build 02:16:52): of 12379 walked steps (0.6-1.6 m) over five
  levels the rise/run is under 0.73 (36 degrees) in 99.5 %, 1.06 (47 degrees) in 99.9 %; collnav kStep 0.7 per
  0.5 m cell (54 degrees, the Warg cave's walls) lowered to 0.5 (45 degrees). tools\reachcheck.py --step 0.5 gives
  the same reachable places as 0.7 in East / West Moria, Eregion and Rohan (no real way cut). The controller's own
  limit was not found in the code (no slope / step strings; Havok callbacks StCollide, TtIslandPostCollideCb).
- LONG ROUTES (2026-11-30 02:07, build 02:07:39, dev copy and pcsx2\access): a coarse map of the whole level
  from its file (2 m cells, up to 3 floors, moves within 1.6 m of height, the level's teleport links as steps,
  minimap-dark cells 3x), built once per level ("COLL long-route map: 1927x781 cells" for Rohan); goals over 110 m:
  the fine plan aims at the coarse route's farthest point within 100 m or the next teleport's entry ("long route
  leg"), stepping 8 m out first when the hero already stands in that teleport; the walker plans the next leg at
  once at the end of a leg ("WALK next leg"). Coarse A* 0.03-0.1 s. PROVEN 02:08-02:14: Rohan from the riders'
  village through Trigger_NWvillage1's link to the Warg cave (175, 95), through the camera link west to the bridge
  (-225, 260) in 6 minutes (before: "Застрял, осталось 1319 метров").
- Zone triggers must be crossed at floor height: the hero standing in the void (0.5 m under the unloaded floor)
  walked through Mau4_ZoneTrig2 / Mau5_ZoneTrig without firing them; lifted to the floor (y 87.2) he fired them and
  the east hall's 1213 triangles loaded (21:20). The walker now counts *ZoneTrig* names as zone triggers.
- Hero position in Moria: writing x at 0x51a2d0 moved the hero (PCSX2 19:12; copies at 0x3d2040, 0x4ab2c0,
  0xc34a30 follow). A hero put on a part whose collision is not loaded stands in the void and triggers there do not
  fire (teleport to (118, 89.4, 5.3): floor really at 85.56, coll_195 not loaded): teleport is no route past
  unloaded zones.
- Havok world (2026-11-28, Frida on game_test: tools\fcount.py, fdump.py, subparts.py, triggers.py; dumps
  research\port\live_east.bin): hkWorld object 0x4a5070; collidables {shape, -1, transform, 0} follow the world
  word, 314 of them: 293 + 8 phantoms/spheres (shape vtables 0x382c00, 0x382e98 with the radius at +0xC), 6
  characters (0x382c88), 6 BvTree meshes (0x382e20, mesh +0xC with 1 subpart each) = the 7 subparts the planner
  reads (5 forest pieces x -235..-56, z -244..-65, the battle arena, a 2-triangle stub). The same 7 subparts in
  every dump (forest start, x -69, north, save point 7 at (-22.6, 27.8), after walking east): nothing streams.
  No height field object; the height-field agents 0x33f380, 0x29d1d0, 0x29cdd0, 0x29d6e0 never ran (also off the
  meshes). On the meshes only the BvTree agent 0x293d50 runs (972 calls in 4 s).
- Under the ground (Rohan village, test copy 07:17-07:27, picture research\port\states\rohan_under.state): the
  hero stood at (574.6, 1.14, -190.5) in river water 4.6 m UNDER the village mesh (floor 5.79 at z -186) and could
  not move at all; only the BvTree agent ran (Frida fcount: 480 calls, the village mesh and the hero's own shape;
  height-field agents 0). How he got there: unknown (HYPOTHESIS: walking off the village's south edge). nav.cpp
  now: no floor under the hero -> liftOntoFloor (a floor over him or up to 5 m around, within 10 m up: teleport
  0.5 m over it, then resume the walk), else walk straight at the goal and plan again once a mesh is under him.
  Proven 07:27: "lift onto the floor at 574.6 5.5 -186.5", then a 61-waypoint route.
- Duplicate mesh descriptors (Snowbourne, test copy 08:10): copies of a subpart descriptor (same vb/ib/nt, other
  address, e.g. 0x1082a0 next to 0x4af794) appear and vanish from second to second; the planner saw 10288 / 16668 /
  23048 triangles in turn (one mesh of 6380 listed 1-3 times), the mesh key changed each second and the walker
  replanned to other edges, pacing. collnav.cpp findSubparts keeps one entry per (vb, ib, nt) and collMeshKey
  hashes vb/ib/nt only. After it: a steady 10288.
  Osgiliath 11:32: the key still changed every few seconds with 2305 triangles: 2-triangle stubs move about in
  RAM. collMeshKey now sorts the entries and leaves out subparts of 2 triangles or fewer; after it a key change
  came only with a real new mesh (2305 -> 3910) and the route reached "to the goal, 59 m".
- Start pocket (Snowbourne GateWinch6, 07:55): the planner reached 5 cells by the winch post although the hero could
  walk (a stick push of 1.5 s walked him out; the plan then had 96 waypoints). nav.cpp nudgeOutOfPocket: "nothing
  nearer" with under 30 cells -> push 1.5 s at the goal, resume; at most 3 per target.
- 2026-11-30 21:19-21:28: the collision planner (collPlanFine) keeps ONE floor height per grid cell, the one the
  cheapest path brought. Any cost change (link squares, boxes) can give a bridge deck's cells the bank's height
  under it, and the deck becomes unreachable: Rohan's Trigger_Bridge2 read "to the loaded edge, 212 m" (via the
  village teleport) with link avoidance, "to the goal, 78 m" without. Worked round by retrying a failed plan with
  the boxes only; the real fix is a state per (cell, floor).
- 2026-11-30 21:15: a bump while a scripted fight's enemies stood on a narrow bridge was learned as a wall and kept
  for the next walk to the same goal (blocks live while the target stays).
- Deployed to the player 2026-11-29 12:04 (game\access and pcsx2\access, build daac3e482d): hero slot by camera and
  by the parked members, lift from under the ground, straight walk over open ground, start-pocket push, duplicate
  mesh descriptors, stable mesh key, results screen as a message, Helm's Deep state 3 walking, goal on its own
  floor, PCSX2 teleport (write_mem), test-only god mode (dev command). Not yet tested by the player.
- A level-independent hero position to write (Moria: 0x51a2d0 moved the hero; E02C01's copies 0x4b7670 / 0x4ab4c0
  untested while the bot walked): needed to lift a hero left in the void (unloaded zone) after a fight.
- Collision meshes in RAM (2026-11-28, ram_15000.bin, forest free roam): Havok mesh subparts {vertex base, 12 (vertex
  stride: x, y, z floats), vertex count, index base, 1, 6 (three u16 indices), triangle count} (strings
  vertexBaseArray, index32BaseArray, numTrianglesArray in the ELF). 7 subparts, 5079 triangles, 3211 vertices in world
  metres: the loaded zones around the hero (x -235..-56, z -244..-65) plus the battle arena near (-1500, -621, -2400).
  214 triangles within 12 m of Chest_033, 82 of them steep (walls). A 0.5 m grid made from them shows the corridors
  and the wall at z -174.6. Not finished: the grid took the TOP floor of each cell (an overhang 6 m above Chest_033)
  and found no path; it needs every floor level per cell (the one within a step of the hero). HYPOTHESIS: the zones
  stream in as the hero moves (Stream/ZoneManager2.c), so the mod can read the meshes of the zones around him.
  Strongest navigation route found so far: the game's own collision, no exploration needed.
- Navmesh: the program has no navigation or path-finding names (strings searched 2026-10-30: only HideNavMenu, ShowNavMenu, iNavm, navigationmenu); enemies are not placed and battles are turn based, so HYPOTHESIS: the game has none.
- Navigation routes on the port, to weigh with the player (2026-11-28):
  - minimap road shapes -> a walk graph for every region without exploring (strongest if the shapes are complete);
  - Havok castRay from a hook on the game thread: walls and line of sight around the hero, an autowalk that sees
    obstacles (capture the game's own call first: camera or physics);
  - native analog stick through the port's pad input (exact direction, no key posting, no keyboard layout issue);
  - the game's TeleportActor 0x11a880 as the fallback, called on the game thread;
  - the PCSX2 route's map of walked places, baked by a headless bot (headless runs are faster than real time).
- Whether Trig_*Teleport* places are usable exits, and where real area exits and doors are: the player's test of "Переход" entries will tell.
