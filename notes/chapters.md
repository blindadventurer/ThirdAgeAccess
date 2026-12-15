# Story progress by chapter (walkthroughs, Claude's runs, chapter-start saves, quest codes)

Moved word for word from NOTEBOOK.md when it was split (2026-12-16). The summary and the index of notes are in NOTEBOOK.md.

  - MULTI-FLOOR MAPS survey (scratchpad stacked.py over mod\maps\*.coll, 2 m cells with floor triangles >2.5 m
    apart): Osgiliath 22 %, East Moria 13 %, E02C01 13 %, West Moria 12 %, Eregion 10 %, Helm's Deep 7 %, Minas
    Tirith 4 %, Pelennor 0 %.
  - Osgiliath (dev slot 10, warped: no chapter quest started, so Delete says "Цели на карте нет"): the start
    (-63.7, 0, -17.3) sits between BeachEncounter_Trigger1-3; any walk sets off the beach fight chain (4 waves, then
    the orc commander). Plans from the start: ruins chests and the plaza (87 m) reachable; RoofChest_1/2 (y 7.3) and
    the sewers (y -6 to -10, x -160..-215) "to the loaded edge": HYPOTHESIS story areas entered by the game's own
    moves, not by walking. Pitfall: a dev "tp" right after loading slot 10 left the game frozen in state 6 with
    message kind 1 (Epic Scene question answered No). The dev bot could not finish the orc commander fight there
    (kill mode held him at 1 health; the menu stayed dimmed): Osgiliath's walking stays for the player's live run.
  - Minas Tirith (dev slot 11, 02:10-02:45, tools\hdgo.sh goal x16, fights ended by tools\hdzero.py): Delete led
    through the courtyard blockers (BlockingTroll, adv_gank), blinky_teleport2alley ("Пришли" + Quest Journal
    updated), adv_troj_03 ("Пришли" 5 m) and up the levels: hero y 2 -> 13 -> 15 -> 21 -> 34. PROVEN live:
    "Задание выполнено: Slay the Rampaging Troll" (mt01), "... Defeat an Outer Wall Troll" (mt02), mt03 Save
    Troops from a Troll. Seen: "WALK blocked" replans near (206-211, 86) where the blockers stand (the fight then
    starts); "Цель пропала" after a fight when the marker is gone (press Delete again). HYPOTHESIS bot artifact:
    "Бой." alternated 4 times in 18 s between the Veterans and the Fell Beast Captain while hdzero zeroed health.
  - CHAPTER-START SAVES for the later chapters, made without downloads (player's choice): PROVEN that a save made
    in the PORT (folder card, research\port\cards_saves\mc0\BASLUS-21027LOTRs00N: data file, icon.sys,
    lotrtta.ico) loads in PCSX2 with the US disc at the very spot it was made (Eregion test 22:14). tools\chapsave.py
    MAP SLOT (port warp from forest_14900.state, save point, save), mymcplus (C:\tools\mymcplus, PyPI, installed
    22:1x) puts the folders into tools\pcsx2_dev\memcards\Mcd001.ps2 (backup research\port\Mcd001.dev-before-
    chapters.ps2), tools\cardload.py CARD STATE loads one in the dev PCSX2 and keeps a PCSX2 slot. Dev PCSX2 slots
    now: 9 Helm's Deep Stables (221.4, 18.6, 150.8), 10 Osgiliath Landing (-63.7, 0.0, -17.3), 11 Minas Tirith
    Courtyard (202.4, 2.1, 74.1). Party: the forest's levels (6 members); fights need dev god / kill.
    Pelennor NOT made: after the warp (and from pel_start.state) the hero never moved (state 3 / 4, stick and buttons
    did nothing, a fight menu "Attack" came once). Ways left: play Minas Tirith to its end in PCSX2 from slot 11, or
    the EU save "before the Witch King in Pelennor" (GameFAQs archive on archive.org, 10561.max, not downloaded).
    Found but not downloaded (archive.org gamefaqs_savegames, ps2_savegames.zip, folder "Lord of the Rings_
    Nakatsu Kuni Daisanki"): US 19494.max (52 %, before the breached wall battle), 23264.max (99 %, before the final
    battle); EU 10537/10542/10547/10561/10563 (before the Balrog, Grima, Gothmog, the Witch King, the Eye).
  - Seen while making them, to fix: Helm's Deep start "Точки сохранения, 0" (GameSave_Stable 18 m away is hidden
    as unreachable: the stable's floor not loaded yet); in the save menus gameMode reads "film" (state 5); at the
    Pelennor start a fight showed no "BATTLE start" (walking flag stays 1 there: battle.cpp's battleNow).
  - SETTLED 19:20: the way to Caradhras is a STORY gate, not a routing problem. Before the caravan quest was done
    the game stopped the hero at the east bank (26.9, -109); once "Defend the Elf Caravan" completed (Rescue at
    Caradhras Pass + Hunt the Wild Men started) the planner found the whole way (179 m) and the walker reached the
    ResCah marker "Пришли" at y 24.7 (up the pass) in 109 s, a tip ("Encounter Meter") on the way. Walking to the
    three Trig_OrcWarBand triggers started no fight. So: a goal the story has not opened yet ends honestly with
    "Дальше дороги пока нет", and the player should take the quests in the story order (the walkthrough above).
  - Chapter 1 story walk on the test copy, 19:00-21:10 (tools\storywalk.py; states research\port\states\
    caravan_19044.state, altar_road_1953.state):
    - Caradhras Pass marker "Пришли" (quest completed, Elegost joined); warg camps Trig_WargCamp01a, 01b, 04b, 04a,
      02 and the film triggers Trig_igc05_Prime, Trig_IGC05aXsection_01 all "Пришли" (fights on the way); then
      "Follow Fellowship to Moria" completed on the walk.
    - Zone link Trig_Teleport_7_to_8 (103, -147) carries the hero to (140, -172) by walking into it; the walker
      now re-plans after such a jump ("WALK zone link").
    - Healing Altar ruins (gs04 circle, x 102..157, z -274..-198): their mesh descriptor has 0x01067001 in the
      index-type word (low byte 1): the old scan (word == 1) missed it; fixed (low byte). Multi-level with 1 m
      switchback stairs as steep ramps (ny 0.35-0.6): floors now ny >= 0.3 (the 0.7 m step per cell keeps cliffs
      out), a wall must rise 0.65 m over the floor, wall samples count only within 0.2 m of a cell centre
      (tools\gridprobe.py replays the grid on a dump). Still NOT walkable end to end: the hero stuck on the
      stairs' turns; reached by Ctrl+End (teleport onto loaded floor, settled at 24.3).
  - CHAPTER 1 (Eregion) DONE on the test copy 2026-11-28 22:20 (Claude, storywalk + walktrig): after the altar,
    the level's own story triggers in order: IGC07_Trigger (the film moved the party to altar 3, "Reclaim
    Elrond's Map" started), Trig_AltarBattle02/03, IGC09_Trigger, Hadhod (party 4), IGC10_Trigger; "Find Moria's
    West Gate" completed by walking ("Пришли" in 69 s). Two fixes on the way: the planner takes the HIGHEST floor
    within a step (a ramp laid over a flat floor: the cave troll's cave by Hadhod), and the cave exit then
    planned (174 m to the gate). The Watcher fight never starts in the port (the port author started
    Enc27_WatcherBattle 2133 by debug too; danger zones are never entered in the port, its notes): started here
    with the game's StartEncounter "call 0x17f040 2133" from the dev server; after it the game loaded West Moria
    (level "966_Enc01_Watcher_E1C2_Enc02_Balins_E1C2"). HYPOTHESIS: the player meets the same wall in the port;
    a mod key could start that fight (to discuss).
    The level's film triggers are the handles IGC<nn>_Trigger (Trig_igc<nn>_Prime only preloads); scripted
    fights Trig_AltarBattle*, Trig_OrcWarBand*, Trig_WargCamp*.
  - West Moria walk 23:34-00:10 (from research\port\states\moria_mine.state): "Пришли" at DwarfRune_A2, A3, A4,
    Necro_gamesave, BalPit_gamesave; the game completed a quest (23:50) and started "Find the Book of Secrets".
    Not reached: Mine_gamesave, DwarfRune_A1 ("Не могу пройти" 60 m), MidQuest_Blink2, Dwarrow_gamesave,
    PitQuest_Blink1, DwarfRune_A7 (timeouts), MidMoria_gamesave (30 m left), MidQuest_Blink1 (10 m left, next to
    SecretDoor_A at (138.7, -28.5)). Epic Scene movies play in state 4 with the flag 0: Start skips them.
  - East Moria bridge SOLVED in PCSX2 (2026-11-29 18:28-18:47, Claude by hand with dev walktrig): the east
    catwalk (x 90-92) is a real dead end at (91.8, 85.6, -140.5); the way is WEST of the save point, at the
    spike barricade (75.1, 85.6, -165) by the GreatHall2 stairs (floors 85.6 and 87.3 at (71, -165)). Two
    battles there; after the second one the hero stood on the upper walkway (80.9, 88.9, -140) (HYPOTHESIS:
    the battle returns the party past the barricade / up the stairs; the climb itself was not seen). Walkway:
    (79, -131) -> (76.5, 87.3, -116) -> (72.3, 88.1, -101.7) -> (82.3, 89.4, -86.5) -> Catwalks_ArenaTrigger
    (91.8, 88.8, -86.7, no fight by itself) -> Hall3_Enc11_Trigger (101.9, 86.3, -80.3): fight, "Defeated Troll
    5 of 9" and "6 of 9" -> Hall3_Enc12_Trigger (117, 85.6, -74.6): fight with treasure -> stairs up from
    (108.2, 85.8, -72.8) to (108.9, 94.7, -58.3) -> Mau1 teleport (104.7, 97.0, -40.6): film, then the Goblin
    Chieftain ambush (guide "Kill the Goblin Chieftain"). walktrig Cat2_TeleportTrig alone stops 4 m below it
    at (104.3, 95.5, -54.3); the next walk north carries on.
  - East Moria zone links: Drum_TeleportTrig (96.7, -153.4) carries the hero to the catwalks (92.9, -169.4) and
    Cat1_TeleportTrig back; Cat2/Mau1_TeleportTrig and DrumToAltar_TeleportTrig further on. State
    research\port\states\emoria_catwalk.state.
  - East Moria (bot, 01:41-03:45): completed "Find Balin's War Axe", "Slay Goblin Spirit Wielder", "Stop the Goblin
    Drummer"; a Statue_Blinky goal vanished unreached; the bot lost an hour answering "View it now?" with Yes
    (the Scenes viewer replays a movie on every Cross): goalwalk now answers No. States emoria_start.state,
    emoria_0345.state.
  - CHAPTER 2 (West Moria) DONE on the test copy 2026-11-29 01:39: throne room (BookQuest_Blink1, "Find the Book
    of Secrets" completed 00:47), runes 5 and 6 opened with Cross ("Found Rune 1 of 7", "2 of 7"), then the goal
    MidQuest_Blink2 (57, 84, 62): "Quest Completed" (Find the Chamber of Records) and the game loaded East Moria,
    level "1043_Enc01_Ambush_E1C4_Enc02_DrumGob_E1C4" (state research\port\states\emoria_start.state). The
    secret door near MidQuest_Blink1 was not needed. Walker fixes on the way: a bump with no way on and a start
    with nothing nearer enter the loaded-edge logic (no instant "Не могу пройти"); a 20-frame debounce on leaving
    free walking (state 5/6 flicker at area borders); dead ends and tried triggers kept when a walk resumes;
    a zone change replaces the route only when the new one leaves 5 m less (to-and-fro between two edges);
    West Moria's area triggers (Mine_Trigger3, UpMorThrone_Trigger2, BackupTrig_..) count as detours; walktrig and
    the scanner walk the pool by both links (+0 and +0x70: MidQuest_Blink2 is only on +0x70).
    tools\goalwalk.py now follows the game's own current goals (flag 0x80000) one after another.
  - IGN wiki walkthrough, one page per chapter, readable in the built-in browser (player's link, 2026-11-29):
    https://www.ign.com/wikis/the-lord-of-the-rings-the-third-age/Walkthrough:_East_Moria (also Eregion, West
    Moria, East Emneth Gullies, Plains of Rohan, Helm's Deep, Osgiliath, Minas Tirith, Pelennor Fields): quests in
    order with their battles, chests and exp. East Moria order: Balin's War Axe (cave troll 1), Dwarf Lord Statue
    (door, stairs down, troll 2), Slay Goblin Spirit Wielder, Stop the Goblin Drummer (troll 3), Find Dwarven Dragon
    Armor (bridge, trolls 4-5), Kill the Goblin Chieftain, Find the Goblin Bow, Reach the Bridge (trolls 6-7 at
    once), Kill Nine Trolls (8-9 after the bridge film), then the Balrog with Gandalf.
  - Eregion route (GameFAQs guide by sarahlsy, 2004, read through web.archive.org 2026-11-28; live GameFAQs and
    StrategyWiki block fetches, StrategyWiki has no Eregion page): a chain of paths with junctions and dead ends.
    Order: forest path (Chest: Gondorian shield, then a large area with Idrial's pendant), orc ambush, save point
    with a chest on its left, a DOOR right of it into the Elf Outpost (room with chests) -> path to the caravan
    (room on the left; orc fight ends Defend the Elf Caravan) -> junction: left area (2 chests, wild men band 1),
    right area (two dead ends with chests, bands 2 and 3), then straight to a save point, Elegost joins, wolf fight
    (Rescue at Caradhras Pass) -> warg packs: left junction dead end (chest, pack 1), back the other way (pack 2),
    path splits, left (pack 3), straight to the end, right -> loop: near branch dead end chest, round the loop a
    film (Follow Fellowship), other branch to a save point in a circle; stairs up (chest); stairs down on the left,
    a room on the right, stairs up and down, orc fight (Elf Healing Altar) -> Elfstone ahead, film -> grassy area,
    small right path to a dead-end chest; stairs up in the circular area, fight, statue (artifact 2); save point
    with a chest beside it; fight, statue (artifact 3); save point, right junction chests; other path, orc fight
    (Reclaim Elrond's Map) -> statue (artifact 4), back to the save point, other junction, next save point,
    "follow the orange dot" to a film and the Cave Troll fight (Find Hadhod) -> back to the save point, other
    junction (orange dot), winding path up to a save point, past it the Watcher fight, then West Moria.
    The game's quest ids (qst_1101..1109) are NOT the story order. The minimap's orange dot marks the current goal.
- Plains of Rohan (chapter code 23, quests pr05..pr10, level map_e2c03_rohan; test copy 2026-11-29, dumps
  research\port\rohan_gate.bin, rohan_now.bin; IGN walkthrough "Plains of Rohan"): village at x 468..633,
  z -188..37; RohanA1_WarpTrig (555.6, 10.7, -154.9) carried the hero to the bridge end (-253, 6, 226) (zone link).
  The minimap goals there are GateWinch1..8 (gate switches of Snowbourne beyond the bridge, x -570..-690): not
  reachable while "Riders on the West side of the Warg hive" (pr09, state 1) is open; the bridge guards
  (Bridge_Guard1..3, a film at the bridge) hold the way. Rider triggers (tools\triggers.py): east side of the hive
  x 173..199, z 88..96 (Trigger1_Riders3..6/10..13, Trigger_Hive_Morwain*, HiveHorse objects at 184..188, 83..87);
  west side x 110..116, z 87..95 (Trigger_Hive_Riders1 (111.8, 3.5, 87.7), Trigger1_Riders2/7/8/9), next to
  AT_Cave2Bridge (107.6, 1.1, 93.4). HYPOTHESIS: the west-side riders are met at Trigger_Hive_Riders1. Lesson:
  the minimap flags can point past a gate the story has not opened; goalwalk then paces at the gate.
- PCSX2 quests (dev copy 07:58): the minimap goal flag stayed 0 on every MapBlink marker while 1111 Collect Elf
  Artifacts, 1112 Hunt all Warg Packs, 1115 Hunt the Wild Men were open; the main quests after Rescue at Caradhras
  (1103) wait for those fights. Chapter 1 codes (string table): 1101 Journey to the Elf Outpost, 1102 Defend the
  Elf Caravan, 1103 Rescue at Caradhras Pass, 1104 Find an Elf Healing Altar, 1105 Help Idrial to Lothlorien,
  1106 Reclaim Elrond's Map, 1107 Find Hadhod the Dwarf, 1108 Find Moria's West Gate, 1109 Enter Into Moria,
  1110 Help Hunt Orc Warbands, 1111-1115 as above plus 1113 Defend Elf Healing Altars, 1114 Follow Fellowship.
- Rohan progress (test copy 08:55): pr03, pr05, pr07, pr08, pr09, pr10, pr11 done; pr06 Morwen's Family open
  (cave, Sharku). Snowbourne triggers: Trigger_Trapped (-685.8, 63.5, 266.9) by the Great Hall, Trigger_Exit*,
  Trigger_Wargs (-760.9, 51.6, 101.9), Trigger_Travel_Helms (-761.8, 49.2, 20.6).
- Helm's Deep (chapter code 25, level 1041_..._Trig_Water; test copy 09:29-10:46): state 3 with the walking flag
  1 is free walking there (nav.cpp gameMode). Minimap goals Blink_The/Gam/Gim/Leg/Ara/Arm1-2/Bak1-2/Wal1-2/Nit1-2
  stay flagged after arrival; the talks are triggers Trig_Theoden_e2c5v3 (206.8, 31.2, 142.7), Trig_Gimli_e2c5v6
  (250.9, 32.0, 134.7), Trig_Aragorn_e2c5v5 (224.0, 18.6, 156.5), Trig_Legolas_e2c5v4 / Trig_Gamling_e2c5v8 (at
  the origin until active); quest messengers Quest_Find<Name>_Start/_Finish. Quests hd05, hd07 done; hd01, hd09
  open at 10:45. goalwalk now walks to NPC-named triggers first.
- Chapter 1 in PCSX2 (dev copy, 08:43-10:45 from the forest state, god mode): Outpost, Caravan, Caradhras, Wild
  Men, Warg Packs, Healing Altar (last metres by dev tp as in the port), IGC07, altar fights, Elrond's Map, Hadhod,
  West Gate reached 10:44 (IGC11_Trigger). The PCSX2 bot reaches the same story as the port with real battles.
- Helm's Deep BLOCKED for the bot (test copy 10:00-11:10, state research\port\states\helm_hall.state): quest names
  hd01 Speak with Gamling, hd02 Legolas, hd03 Gimli, hd04 Aragorn, hd05 Theoden (done), hd06 Return to Gamling,
  hd07 Retrieve Helm's Hammer (done), hd08 Aid Aragorn at the Gate. The rooms below the hall (the stable with
  GameSave_Stable and chest hd01 at y 18.6, Gamling's room) have no collision loaded until the hero walks in by
  their doors; teleported there the hero floated in the dark (chest opened, no talk with Cross in 8 headings).
  Blink_Gam (240.2, 25.3, 136.0) lies under the hall floor (y 31) and outside any loaded room. Talking to the
  "Rohan Villager" by Trig_Theoden_e2c5v3 works with Cross. Mod changes from it: the planner wants the goal's own
  floor (within 4 m of its y) and goes to an edge first when that floor is not loaded; the walker does not say
  "Пришли" over a goal on another floor while the route goes on. tools\talkaround.py (Cross in 8 headings).
  Next chapters tested by --warp osgiliath@15200 from forest_14900.state (11:10, TTA_CHEATS=win, party 6).
- Osgiliath (chapter 31, quests os01-os05; warped 11:10, test copy): Gothmog fight, Plaza Gate done (os03 state 2).
  After IGC13 (36.6, 5.5, -30.2) the hero stood in a walled box on the wall top (x 31.7..40, z -25.8..-32.5, y 3.9):
  stick pushes proved the walls; the plaza (y -0.5) unloaded. Blocked there at 12:05 (state
  research\port\states\osg_plaza.state). Many Osgiliath triggers carry garbage positions (1e30, nan); the fight
  places are pool objects *_Encounter_Template (wave01.., witch01.., naz01..) and Beach_Enc01, many only in the
  pool's +0 chain (goalwalk now reads both chains).
- Minas Tirith (warped 12:05, level 1072_..._TriggerStart, test copy): goals blinky_teleport2alley, adv_troj_02/03
  (troll fights), blinky_teleport2siege. A marker and a trigger handle share the name blinky_teleport2siege 313 m
  apart: dev walktrig took the trigger while Ctrl+End took the marker. navWalkTrigger now looks in the pool first
  (12:39). Streets block the walker often (carts, people: no mesh); the learned blocks handle it slowly.
  12:53-13:00: on the way to blinky_teleport2hall the port went to state 2 with the Start menu on screen and
  stayed there: no button changed anything (pad reads went on). State 2 is also the start's film, which needs
  Start/Cross, so the bot keeps pressing there. HYPOTHESIS: Start pressed during a part load hangs the port.
  The test copy was relaunched at Minas Tirith 13:00 (progress of that run lost; tried list cleared).
  Second run 13:00-13:34 reached the same spot faster (siege marker in 13 s with the pool-first walktrig) and hung
  the same way at 13:27: walking to Trigger_play_IGC near blinky_teleport2witch put the port in state 2 at
  (40.996, 138.112, 160.006), the very spot of the first hang. Start/Cross only rebuilt the Start menu (iMain
  "Stats" with a new array each press); state stayed 2; the hidden window gave no picture. HYPOTHESIS: the film
  there (Minas Tirith has VidOv_FMV video triggers) stalls in the hidden pad-script run. Needs a visible-window
  test. Trigger_quest_start_WK (-6.7, 135.9, 165.1), Trigger_teleport_witch (-10.7, 135.9, 165.8),
  Trigger_fourthgate2witch_tr (3.0, 136.5, 162.4) sit at the Witch-king marker.
  13:34: test copy warped to the Pelennor Fields (level 1152_TriggerStart_player_start).
- East Moria quest codes (string table, PCSX2 17:58): 1402 Find Balin's War Axe, 1403 Kill the Nine Trolls of Moria,
  1404 Find the Dwarf Lord Statue, 1405 Find Dwarven Dragon Armor, 1406 Slay Goblin Spirit Wielder, 1407 Stop the
  Goblin Drummer, 1408 Kill the Goblin Chieftain, 1410 Find Lorien's Golden Helm, 1411 Reach the Bridge of
  Khazad-dum. PCSX2 at 17:58: 1402/1404/1406/1407 done; 1403, 1405, 1408 open; level 1043_..._E1C4. At the catwalk's
  north end (91.8, 85.6, -140.5) the hero could not move in any heading tried (north, NW, NE, west): the stop is
  real in the game too. West Moria 1203 Find Seven Dwarf Runes left open (side quest).
- East Moria: is the Mausoleum hall's NE passage (x 112-115, z -20.8..-22.9, north of the diagonal wall) walkable
  in game? The full-map flood does not pass it and the bot reached the east hall only through the Maus_Enc05 fight.
