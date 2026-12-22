# Test log

Moved word for word from NOTEBOOK.md when it was split (2026-12-16). The summary and the index of notes are in NOTEBOOK.md.

One line per in-game test: date, what was tested, result.

- 2026-10-30 01:48 (Claude, silent): inject-1 probe; first run known=True, second run read 0 at the entry point (fast boot race), fixed in inject-2.
- 2026-10-30 01:48-01:49 (Claude, silent): inject-2 probe, 3 runs, all known=True, EEmem match.
- 2026-10-30 01:56 and 01:58 (player, shortcut): inject-2, NVDA spoke "Третья эпоха: мод доступности загружен." both times (player confirmed), PCSX2 exit code 0.
- 2026-10-30 02:37-02:45 (Claude, dev copy, tools\menutest.py): language, memory card, title, More sub-menu and battle action list each gave one MENU line per move with the right label; Portuguese labels decode correctly.
- 2026-10-30 02:52 (Claude, main copy, silent): menus-1 spoke "New Game" during the language screen (title object prepared early); fixed with the P-0x0C activated check.
- 2026-10-30 02:54-02:56 (Claude, dev copy through the launcher, --settings=tools\dev_settings.json, silent): English, Continue, New Game, Load Game, More, Evil Mode, Options, New Game after going back; no stray line.
- 2026-10-30 03:03-03:08 (player, shortcut, menus-1): player: "все озвучивается".
  Log: language list down and up, memory card Retry/Continue, title menu, More (Evil Mode, Options, Credits, Main Menu), "Berethor" then the battle actions with hints, one line per move.
  Gaps in the log: the Options screen (P=003B29F8, item class 00380BC8) and the Start menu screens (P=003B1DA0, 003B1E28, 003B1F28, item classes 00380E98 and 00380E50) spoke "пункт без названия";
  "Berethor" was cut by "Attack" (separate polls, both interrupting).
- 2026-10-30 03:4x (Claude, dev copy, menutest 5-8, menus-2): Start menu commands Equip..Options and tabs, Options rows with values ("Subtitles: Off" then "On" after Right) and help, "Difficulty: Medium", the Epic Scene question then "Yes"/"No", no doubled "Options". The Stats screen speaks only its tab name; tutorial tips stay silent.
- 2026-10-30 15:16-15:25 (player, shortcut, menus-2): player: "все что заявлено озвучивается отлично". Log: memory card message, title, battle actions, Epic Scene question, Start menu commands, tabs, party, Options values and hints. One stale burst of 6 lines at 15:24:53 (menus rebuilt). Player hears the unformatted-card message at every start (cards blank, see Memory cards fact).
- 2026-10-30 (Claude, dev copy, savestate 8, silent): hero walked forward twice and back once; hero position, metres, facing and the world-object table found (see World and positions).

- 2026-10-30 15:5x (Claude, dev copy, savestate 8, silent): tools\goto.py walked to Chest_054; tip "Chests" at 4.4 m, opened with Cross, loot notice on screen; chest fields 2/1 -> 0/2.
- 2026-10-30 16:05-16:07 (Claude, dev copy through the launcher, --silent, build scanner-1): key hook installed; PageDown x2, PageUp, Home, End at the language screen gave "Рядом ничего нет" (no names loaded); after loading slot 8 with F2/F3: "Сундук, 16 метров, сзади слева, 1 из 72", next "Сундук, 23 метра, впереди, 2 из 72", prev, repeat, dump of 106 slots.
- 2026-10-30 16:2x-17:3x (Claude, dev copy, tools\livetest.py, build play-1): tips Adventure/Scenes/Quest Journal/Epic question in order;
  orc battle from savestate 10: "Бой.
  Orc Sword Warrior, здоровье 102 из 102", Delete party, PageDown enemy, "Цель: ...", "35 HP", HP after the hit, "Fell Slash" on both party members, "повержен", Experience Earned with final EXP figures, Treasure Acquired, Party: Lembas, next tips;
  skill submenus with AP cost; save point to formatted card slot 1; scanner at the outpost;
  autowalk to Chest_054 "Пришли".
- 2026-10-30 17:4x (Claude, dev copy through the launcher, --silent, play-1): KEYS hook with End walk / F12 dump; PageDown, End, Delete, F12 on the language screen gave "Сейчас недоступно", "Отряд не найден", dump; loading a slot by F2/F3 failed because the focus change opened PCSX2's pause menu (harness).
- 2026-10-30 18:xx (Claude, dev copy, livetest, build play-2): title with a save puts the cursor on Load Game; Load Game slot read; Start menu Equip, Use Item (Kingsfoil used), Skills, Quests, Stats read; tab changes re-read; scanner quest markers named; orc battle regression: turn names queued, no status-panel interruption.
- 2026-10-30 19:xx (Claude, dev copy, walktest/explore, build play-3): camera-relative scanner directions and categories;
  autowalk with layout fix, routes and wall bending;
  explore.py baked the chapter 1 map (10 minutes of tools\explore.py from the forest start reached 486 nodes around the start, the Chest_054 trail, the ambush spot and the outpost approach (companion\maps\1675_TriggerStart_Eregion_PlayerStart.json);
  stopped early when the player asked for a better approach).
- 2026-10-30 20:02-20:14 (player, shortcut, play-4): player: "читается все хорошо, но навигация ужасна", "все в сканере страшно лагает".
  Log: End (camera turn) took up to 12 s per press and held the key queue, so PageDown/Home pressed meanwhile spoke in bursts (20:08:23);
  at the forest start the camera did not turn at all (-177 off after 12 s) yet the mod said "впереди";
  autowalk "Не могу пройти" twice (Chest_033 38 m, outpost marker 143 m); beacon never used.
- 2026-10-30 21:57-21:59 (Claude, player's copy through the launcher, --silent, play-5): with the copied card no "unformatted" message, title cursor on Load Game, slot read "1, Eregion Elven Outpost, время 0:11:31";
  F3 at the slot list loaded the forest start (hero -214.9 -39.6 -181.9, mode explore), with one stray "No" spoken on load (Epic question menu restored by the savestate);
  PCSX2 closed normally (exit 0), ini kept PINE and the card.
- 2026-10-30 2x:xx (Claude, dev copy, livetest, build play-5): teleport to Chest_033 (2 m after), back, teleport to Chest_054 then Cross opened it, teleport to the RecMap marker (on the ground, scripted battle started); autowalk to Chest_054 in 5 s; Chest_033 unreachable by walking (wall), walk ends with the teleport hint.
- 2026-10-30 20:xx (Claude, dev copy, livetest, build play-4): camera turn measured (H +140 deg/s, F -140, T/G none, hero does not move); End turned the camera to Chest_033 behind-left (2 deg off), beacon pan and pitch as expected; no navmesh in the program's strings (only menu names with "Nav").
- 2026-11-28 02:30 (Claude, port v0.1.4, headless, silent): new game with pad_explore.txt to frame 15000: boot, first
  battle, tips, forest free roam, Chest_054 opened; string traces as in the facts; state saved at 14900.
- 2026-11-28 02:3x (Claude, port, hidden window, silent): forest state, frames 14900-14930, TTA_2D_TRACE=2 and a
  capture at 14925: minimap with the road visible; 58 frames/s.
- 2026-11-28 02:41-02:44 (Claude, port + access.dll, headless and hidden window, silent): loader and DLL load, hot
  reload (load 2), dev server, pad and stick injection (see Injection stage).
- 2026-11-28 02:48-02:52 (Claude, new game headless with pad_explore.txt, silent, runs 6 and 7): menus, tips, Epic
  Scene question, loot read (see Screen text stage); fixed a stray "0" from DRAW_TEXT and a repeated Chests tip.
- 2026-11-28 03:17-03:36 (player, shortcut, port + mod): NVDA spoke the two start sentences and New Game, the
  Start menu screens (Equip, Stats, party "Berethor, здоровье 177/177, очки действий 65/65"); slight sound
  artefacts ("в целом приемлемо"); at 03:36 the first PageDown froze the game (call_game bug), the player closed it.
- 2026-11-28 17:26-18:25 (Claude, test copy, silent, new walker): forest start -> Elf Outpost (game: "Quest
  Completed"), outpost -> Elf Caravan "Пришли"; Caradhras, Healing Altar, Elrond's Map, Hadhod, Moria not reached
  ("Дальше дороги пока нет" / "Дороги к цели по земле нет"), no walk into the void. Not deployed to the player.
- 2026-11-28 16:45-17:40 (Claude, test copy, silent, Frida): Havok world census, no height field, no streaming,
  hero floats off the meshes, door trigger by teleport does nothing (see Proven facts "Havok world").
- 2026-11-28 03:25-03:40 (Claude, test copy, silent): scanner categories and quest names; autowalk circles fixed
  (camera table); walk to Chest_01 36 m "Пришли"; random battles stop the walk; teleport to Chest_013 and back,
  Cross opened the chest; staged tta.exe re-checked (teleport there and back).
- 2026-11-29 05:53-05:54 (Claude, dev PCSX2 + pcsx2_host, US disc, silent): teleport by write_mem, "tp" 3 m and Ctrl+End to EregionChest_018 both settled on the floor. Port bot (test copy, Gullies) meanwhile: Ambush_Elf done 05:52, walking to Stockade_Beacon.
- 2026-11-29 06:14-06:15 (Claude, dev PCSX2, silent): host --launch started PCSX2 with the US ISO, mod loaded, host quit when PCSX2 was closed.
- 2026-11-29 05:50-06:16 (Claude, port test copy, goalwalk): Gullies Ambush_Elf, Warg_Beacon, EndFight_Beacon done; Stockade_Beacon unreachable (67 m, road not loaded); then a new level (Rohan village, quests "Riders in the village", "Save the Warrior") where the bot stood still: wrong hero slot (fixed 06:17, hot reload).
- 2026-11-29 06:46-06:50 (Claude, port test copy): trigwalk to Trigger_Hive_Riders1 -> "Riders on the West side of the Warg hive" completed (pr09 state 2), pr11 started; the bridge guards had sent the hero back to the village once (Trigger_Bridge_Guards 602, 10).
- 2026-11-29 06:50-07:05 (Claude, dev PCSX2, goalwalk): forest -> Elf Outpost marker done; no goal until the hero left by the door, then MapBlink_DefCarav; Elf Caravan battle lost (real battle), chapter restarted; god mode added, slot 1 reloaded, bot restarted.
- 2026-11-29 07:30-09:30 (Claude, port test copy, goalwalk + fixes): Plains of Rohan finished: riders near the Edge of Fangorn, the bridge, the Snowbourne winches, the Great Hall, Morwen's Family (Eaoden joined, party 6); level changed to Helm's Deep (1041_..._Trig_Water) at 09:29.
- 2026-11-29 14:32-14:49 (Claude, dev PCSX2, goalwalk battle rule + god mode): the WATCHER IN THE WATER DEFEATED by the bot (Spirit Powers: Loudwater Fury, Flaming Fury;
  Company Might; Circle out of greyed lists): trophies "Elfstone of Nimble Crafting.
  Shelob Slime", then West Moria loaded (level 966_Enc01_Watcher_E1C2_Enc02_Balins_E1C2).
  Chapter 1 complete in PCSX2 with the story fight starting by itself (no F9).
- 2026-11-29 15:00-17:15 (Claude, dev PCSX2, keys input, kill + calm + stat points): West Moria quests 1202/1204/1205 done, runes, book, middle quest, then East Moria Statue / Shaman / Bow / Armor done in about 25 minutes;
  stuck at KD_Blinky (the old catwalk gap; only the drum part loaded, 2469 triangles).
  Dev "tp" did not move the hero in Moria (0x4d8260 is the Eregion hero copy; HYPOTHESIS: another address per level).
- 2026-11-29 18:28-18:47 (Claude, dev PCSX2, by hand): East Moria bridge crossed (west barricade, upper walkway), trolls 5 and 6, stairs to the Mausoleum, film, Goblin Chieftain fight; emulator bot restarted 18:47.
- 2026-11-29 18:50-20:50 (Claude, dev PCSX2, by hand + level files): Mausoleum: orb on the tomb gave "3rd Age Rohan Steel Long Sword" (Cross at (103.6, 96.4, -7.4));
  the hall's east walkway past the save point is blocked in game at x 111.6;
  full-level map shows the real way north is the LOWER floor under the Mausoleum (y 85.5, from the Cat2 stairs foot (117.75, -66) north, zone triggers Mau3/Mau4 at (105-107, 87.6, -37.4)) and stairs x 124-128 from z -22 (94.7) down to the east hall (85.56) where Maus_Enc05 waits;
  random battles every few seconds in Hall3 (calm does not hold them there) stopped the walk at (108.3, -71.1).
  Quest 1408 (Goblin Chieftain) still started. Savestate slot 3 = Mausoleum ring 19:13.
- 2026-11-29 20:50-21:40 (Claude, dev PCSX2, full maps): mod plans over the whole level;
  Maus_Enc05 ambush fought, east hall loaded via Mau4/Mau5 zone triggers, walker reached the Khazad-dum bridge area (quest 1401 completed, Epic Scene offered), quests 1402-1407 completed, 1408/1409 started;
  bot restarted 21:39 with fired-trigger filter.
  Savestates: 4 catwalk side 20:52, 6 east hall 21:22, 7 Khazad-dum 21:34.
- 2026-11-29 21:40-21:55 (Claude, dev PCSX2): EAST MORIA FINISHED.
  Khazad-dum: the narrow bridge x 231 z 0..33, the Balrog trigger EncTrigTest_balrog (243.5, -11.6, 40.2) starts disabled (flags 0x448;
  0x800 = active from the start);
  walking on toward (252, 58) the Balrog fight came (Gandalf in the party, 37 s with kill mode, trophy Elfstone of Fell Shadow), then the level changed to 916_...
  (E02C01) with "Quest Journal updated"; the new level's full map loaded by itself. Savestate 8 = E02C01 start.
- 2026-11-29 23:02 (Claude, player's emulator copy): new shortcut "Третья эпоха - с начала (эмулятор).lnk" (project folder and desktop) = the usual launch plus -statefile pcsx2\sstates\SLUS-21027 (EB198738).02.p2s, a copy of the dev slot 1 (Eregion forest free roam right after the healing film, party 2, hero at (-214.89, -39.62, -181.87));
  tested: game opened there, mod build 22:05:51 loaded with the Eregion full map;
  player's slot 1 (West Gate) untouched. The player's own copy has no god/kill/calm (dev commands only).
- 2026-11-30 03:15-03:30 (Claude, dev PCSX2, goalwalk): Rohan story loop. All riders done (pr08-pr11
  completed, pr06 started, pr07 not started), so the bridge to Snowbourne should be open. The bot went bridge ->
  village -> bridge every 3-4 s: PIW_Bridge (-226.6, 254.2) sits 1.5 m from Trigger_SEvillage (-225.1, 254.3, the
  teleport to PIW_MorwainB). HYPOTHESIS from the port's code 0x157578 (it compares this frame's overlaps with the
  last frame's): triggers fire on ENTER. The throws came as the walk went north / north-east of the arrival
  (up to (-225, 263), 8.7 m from the centre), so the box is larger than 7 m. collnav.cpp now keeps off the far
  side of a link the hero just came out of. That was wrong and is replaced (build 03:40, dev copy only):
  - dev "plan" from PIW_Bridge to Trigger_Bridge2 (-290, 280): 231 m round by the north-east with link avoidance,
    81 m straight west without it (Cam_To_SEvillage2 1.5 m west and Trigger_SEvillage 1.5 m east of the arrival
    shut the west way); so links within 6 m of the start are no longer kept off;
  - the throw points say Trigger_SEvillage is a thin box about 1.4 m across (x) and 9 m along (z), and PIW_Bridge
    is 3 cm outside its west face: a first step south or east fires it; the route now starts with a waypoint 2 m
    straight away from a link entry within 2.5 m;
  - still thrown at 03:42: right after the arrival the hero position jumps 3.5 m in 0.1 s and drifts east with the
    stick centred. HYPOTHESIS: the mod's hero slot flips between party members right after the teleport, or the
    game moves the hero during its arrival (scripts[353]: 623 / 624 around the 7/71 teleport). 03:43 idle test
    (bot killed, dev "state" every second): the mod's own walk resume ("WALK resume") moved the hero, the game did
    not; the first step went west and then the hero ran east with the stick meant for the west: the camera read
    (kCameraTable) is not the one steering by Cam_To_SEvillage2. Build 03:45 corrects the camera from the hero's
    own running (not yet tested: the reload cleared the pending resume and the bot was stopped).
  The bridge itself is west (Trigger_Bridge2 (-290, 280), Trigger_Bridge3 (-298, 297), Trigger_IGC_NoPass
  (-270, 239)).
- 2026-11-30 16:34-16:59 (Claude, dev PCSX2, silent): XInput wrapper PROVEN (host.log "PCSX2 reads our XInput pad
  0"; dev "stick 128 0 90" walked 15.5 m; "pad START" / "pad TRIANGLE" opened and closed the Start menu); bug mark
  (dev "key bug": BUG MARK block, 15.8 MB state in access\bugs in 1 s); Rohan bridge walktrig still thrown to
  (600, 10) and back with the 03:45 build; forest -> Elf Outpost: camFix swung +-70 degrees at the door (65 s),
  camFix off -> 16 s; then 80 s of fumbling 3 m short inside -> goal-flag / 3 m arrival -> "Пришли" (regwalk 201 s).
- 2026-11-30 17:34-18:17 (Claude, dev PCSX2, orc ambush and a 3-orc random fight): spoken "Цель: Orc Archer Rabble 2,
  здоровье 1 из 65", "Цель: Berethor ..." / "Цель: Idrial ..." on the heal, "Orc Archer Rabble 2: урон 35, повержен",
  "Berethor: урон 17, осталось 160 из 177", "Промах", "Ход врага: Orc Archer Rabble 1, цель Berethor"; fixed on the
  way: overkill read as a heal, the last enemy's fatal blow silent, the enemy's aim spoken as the player's.
- 2026-11-30 16:59 (Claude, player's emulator from the usual shortcut): mod loaded, NVDA spoke the start lines,
  PCSX2 read our XInput pad; closed by Claude after 30 s.
- 2026-11-30 21:11-21:34 (Claude, dev PCSX2): teleport by the body path in Moria (slot 3) and Rohan (slot 2);
  Rohan bridge walktrig Trigger_Bridge2 without a throw, bridge fight won; forest regwalk "Пришли" 191 s.
- 2026-12-01 02:44-03:35 (player, emulator shortcut, build 23:25:17): Eregion Elven Outpost -> Caradhras Bridge
  (Defend the Elf Caravan, all 3 Wild Men warbands, Rescue at Caradhras Pass with the warg), about 25 fights won,
  Start menu, Stats, Equip, Skills, 3 saves; no crash, no bug mark. Walks reached chests and goals but some walks
  bumped every 1-2 s (outpost door (-77, -182.5), slope (8, -140)) and the player restarted them by hand. Issues
  listed in WHERE WE STOPPED.
- 2026-12-02 23:38 - 12-03 00:43 (Claude, dev emulator, silent, slot 9 Helm's Deep Stables, god, then hdkill):
  Gamling (walktrig 11 s, text talk spoken), Gimli (Delete 22 s), Legolas (walktrig 3 min, one retry), Aragorn,
  Theoden, Return to Gamling: all walked; Gimli / Legolas / Aragorn talks are voiced films. Yes -> film -> 3 fights
  with Legolas (Berserkers, Ladder fighters, ladders) and the Gimli fight (Archers, Sappers, Shadow Chieftain,
  Greater Captain, Veterans) chained with no walking; then free walking in the night keep, Delete reached
  Blink_Nit1 / Nit2. Not reached: the gate fights and the retreat.
- 2026-11-30 02:57 (Claude, port test copy, hidden, headless, silent): emoria_start.state, 120 frames,
  TTA_2D_TRACE=2 and --dump-ram: the minimap's road strips drawn by 0x2ca3ec / 0x2ca698 (rgba 8e946c), the HUD record
  read (zoom 120). Led to the 1/32 shape unit; 23 of 45 minimaps now fit the trails.
- 2026-12-03 01:18-02:45 (Claude, dev PCSX2, build 01:17:55): Helm's Deep slot 12: guests as allies, ladders, Gamling's question + Yes OK; Osgiliath slot 10: beach fight chain, rooftop/sewers not reachable from the start (story areas), bot stuck in the commander fight; Minas Tirith slot 11: 16 Delete steps through 4 levels, "Задание выполнено" spoken for mt01, mt02.
- 2026-12-22 23:48-23:50 (Claude, scratch install on a hidden desktop, silent, build 23:47:04 1f78d9991f): setup 0.1.1 update, log collection, two game starts to the memory card check, removal: all passed (notes/release.md).
