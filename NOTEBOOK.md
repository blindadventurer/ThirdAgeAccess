# Notebook: The Lord of the Rings: The Third Age (native PC port)

## Game

- Name: The Lord of the Rings: The Third Age, played through the native PC port TLOTR_TTA_Recomp (The Bozos, MIT), built
  from the North American PS2 disc SLUS-21027 (English only). The PS2 emulator route (PCSX2 + PAL disc SLES-52801) was
  dropped 2026-11-28 by the player; its facts stay below as "PCSX2 / PAL route" (data layouts carry over, addresses not).
- Install folder (player's choice 2026-11-28): C:\Games\TheThirdAge, outside the project folder.
  - Port release: C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo (v0.1.4 zip, SHA-256
    8feb940bf2e84b59dcfc4ff7ef43c643280f2f2e3b0c4a62fbfbdb83e6799c23 = release page; zip kept in downloads\tta_recomp_0.1.4).
    Holds TTA Launcher.exe, source\ (port + BozoEngine sources), kit\ (offline compiler, Python, CMake, Ninja).
  - Disc image: C:\Games\TheThirdAge\disc\Lord of the Rings, The - The Third Age (USA).iso (4595777536 bytes, unpacked
    from the player's zip in Desktop\soft\123\other; tta_build.py --check: "OK USA disc (SLUS-21027)", ELF SHA-1 ok).
  - Game folder: C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\game: tta.exe (53.9 MB, static, no DLLs), SLUS_210.27,
    disc.iso (hard link to the image, no extra space), textures\, meshes\, "Play The Third Age.cmd".
- Build: `kit\python\python.exe -I -X utf8 source\tools\tta_build.py --disc <iso> --out <release>\build --game
  <release>\game` (the launcher's own arguments, so its "Rebuild now" keeps working). First build 2026-11-28: 767 s
  (configure 41 s, recompile 26 s, textures and meshes 267 s, compile 232 s). Log build\logs\claude_build.log.
  Generated C++ of the game: build\build\tta_gen\tta_000..036.cpp (func_0xADDR per guest function).
- Main executable: game\tta.exe. Options: --headless, --frames N, --pad-script FILE, --load-state / --save-state FILE
  (--save-state-at N), --dump-ram FILE (32 MB EE RAM), --capture-dir / --capture-frame N (PNG), --warp MAP, --encounter
  ID, --card-dir DIR. A run with --pad-script is hidden and silent (never takes the player's focus).
- Saves: %APPDATA%\TheBozos\The Third Age\cards (memory cards); settings, save states, screenshots
  %APPDATA%\TLOTR_TTA_Recomp (video.ini, input.ini, tta.ini).
- Port keys (README): move = arrows or W A S D, right stick I J K L, Cross X or Space, Circle C or Escape, Square Z,
  Triangle V, L1 Q, R1 E, L2 Left Shift, R2 Right Shift, L3 F, R3 G, Start Enter, Select Tab. F2 settings window (ImGui,
  not readable by NVDA), F3 fps, F5 / F7 save / load state, F6 / Shift+F6 slot, F8 picture sequence, F10 bug report,
  F11 / Alt+Enter full screen, F12 screenshot, ` (held) fast forward. Free for the mod: PageUp, PageDown, Home, End,
  Delete, F9, F4 (check again before binding).
- Build proven on: port v0.1.4 (commit 52e8e6d9922c, BozoEngine b7298d55f452), SLUS_210.27 SHA-1
  d88ded370592114169fa18f0ff73b9f610a94bd0. A port update rebuilds tta.exe: re-check the mod's hooks after one.
- 32 or 64 bit: 64-bit native Windows (x86-64-v3, AVX2). The game's code is the PS2 EE code recompiled to C++; its PS2
  memory (32 MB "rdram") lives inside tta.exe and keeps every PS2 address.
- Engine family: native-custom (static recompilation; was emulation). EA Redwood Shores' engine (RotK code base),
  Havok, Lua 4.0 (tolua), EA Apt UI, on BozoEngine.
- Anti-cheat or DRM: none.
- Genre: turn-based RPG with free 3D exploration between fights; chapters E01C..E03C.

## Stages

Status is one of: to do, in progress, done, blocked (with the reason).

- WHERE WE STOPPED (2026-12-03 02:10): Helm's Deep siege fixes DONE and installed (build 01:17:55 3d4cdb8506,
  md5 2ce32151, pcsx2\access and game\access; commit 7d2506a). Player's call (2026-12-03): the remaining battle
  details are small, story progress matters most; next is checking the other multi-floor maps.
  - DONE, proven on dev slot 12 (01:18-01:21): guests (type 0x0D with a guest name key: legolas, gimli, aragorn,
    gandalf, faramir, eowyn, eomer, theoden, treebeard, haldir) count as allies: "Бой. Uruk-hai Berserker 1 ... С вами
    сражается Legolas", Legolas's turn says his name, not "Ход врага"; ladders met under the cursor are followed
    ("BATTLE extra", "Uruk-hai Ladder: урон 175, разрушена"); a question with answers is always spoken, even again
    within 5 minutes, and its cursor's answer with it ("MENU popup again"); Gamling's question + "Yes" spoken.
  - DONE, built, NOT yet seen live: "Новый враг: ..." for reinforcements (a new actor in the table, or a dead one's
    place back at full health); "Бой." lists only living enemies; battle summary skips stale dead; "Задание
    выполнено: <quest>" from the quest state bytes (1 to 4 changes at once; the siege's stage change made 5 and 9
    changes at once and was taken for a load: HYPOTHESIS the siege's completions stay silent); Wild Men raw key
    (looksLikeKey takes capitals); "||||t" glyph -> "Triangle"; Delete prefers markers named for a started quest;
    Home / PageDown no longer stop a walk; gameMode "battle" while battleActive() and the walking flag is not 1.
  - Open (player: fix in live tests if needed): walker bumping in walls in places; an area attack names only the
    game's aimed target; gameMode reads "battle" for a talk in state 3 (message kind 1).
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
  Dev emulator slots: 12 = Gamling's "Deeping Wall" question, 13 = night keep after the Gimli fights. Test helpers:
  tools\hdwalk.sh NAME, hdanswer.sh, hdstep.sh, hdkill.py SECONDS (Cross held 10 frames: 6 did not leave the
  Experience Earned screen), hdfight.sh, hdgo.sh NAME (walk with kill mode, Cross through fights).
  PCSX2 turbo (player's tip 2026-12-03): Tab = ToggleTurbo, x2 (TurboScalar 2) in both copies; dev.py key tab.
- GITHUB (2026-12-03 03:40, player's choices: public repository + release, history signed with the GitHub address,
  notebook and CLAUDE.md published as in the Dragon Age projects): https://github.com/blindadventurer/ThirdAgeAccess
  (branch main; local master renamed), release v0.1.0 (pre-release) with ThirdAgeAccess-0.1.0.zip and
  ThirdAgeAccess-Setup-0.1.0.exe. Before the push: every commit re-signed blindadventurer
  <301905384+blindadventurer@users.noreply.github.com> (git filter-branch; tree checked identical; local git config
  set to it), research\guide (IGN walkthrough text, third-party copyright) removed from all history and ignored
  (kept locally only). README.md = the GitHub page (Russian, then English).
  - Shipped trails: toolsakemaps.py merges mod\maps\<level>.json with the player's and the dev copy's
    *.walked.json the way navmap.cpp load() does (nodes within 0.3 m are one, edges joined, edges > 4 m dropped):
    8 levels now (Helm's Deep, Minas Tirith, Osgiliath new; Eregion 4289 nodes with the player's walks). Proven:
    the dev game loaded the merged Minas Tirith map "388 nodes (baked, walked)". Run it before each release.
  - Next releases: make_release.ps1 -Version X (and MOD_VERSION in installer\setup.cpp), then
    gh release create vX release\ThirdAgeAccess-X.zip release\ThirdAgeAccess-Setup-X.exe.
- INSTALLER (2026-12-03 03:20, player's request: people with their own PCSX2 + BIOS + US image play the whole
  game; player's choices: a separate PCSX2 copy, installer now, the same kind as the Dragon Age projects):
  installer\setup.cpp (from DragonAgeOriginsAccess\installer\setup.cpp: one exe, every file a resource, only
  message boxes and the standard folder / file pickers), installer\make_release.ps1 -Version X (builds the mod,
  stages release\stage
oot from downloads\pcsx2-v2.8.2-windows-x64-Qt.7z without updater.exe and with only
  ru/en translations + portable.txt + pcsx2\inis\PCSX2.ini without window places, BIOS name and the Insert
  hotkey + our xinput1_3.dll, host\pcsx2_host.exe, access\ (no dev.on), mod\maps without walked trails,
  README.txt, LICENSE (MIT, as the Dragon Age projects), licences\), compiles with VS Build Tools 18 (vcvars32),
  packs release\ThirdAgeAccess-<X>.zip). 0.1.0: setup 92.8 MB, zip 35.8 MB. Never shipped: BIOS (Sony),
  disc image, memory cards, savestates. README section "ГДЕ НАЙТИ BIOS" (player's request 2026-12-03: users find
  their BIOS themselves): file look, usual folders, any region works (player plays on PAL SCPH-70004), the
  picker takes the PCSX2 folder too, own console dump as the lawful way; the no-BIOS message box says the same.
  - setup.exe: install folder (default C:\Games\ThirdAgeAccess, else a folder picker), VC++ 2015-2022 x64 check
    (PCSX2 needs MSVCP140), the player's BIOS (Documents\PCSX2ios, the installed PCSX2's folder, usual
    portable folders, else a picker; 4 MB images, USA first by ROMVER region letter 'A'; every small file of
    that folder copied), the disc image (picker; ISO 9660 SYSTEM.CNF must boot SLUS_210.27; chd / cso can only be
    taken on trust), shortcut "Третья эпоха (доступность)" in the folder and on the desktop (host --launch ...
    -batch -fastboot -- ISO), HKCU\Software\ThirdAgeAccess + an Uninstall entry, a copy of itself as
    ThirdAgeAccess-setup.exe. Run again: update (memory cards, savestates and *.walked.json kept) or remove
    (asks whether to delete the saves). No administrator rights. Test switches /auto /nodesktop /uninstall
    /root: /bios: /iso: (run them from PowerShell: Git Bash turns "/auto" into a path and real windows open).
  - PROVEN 2026-12-03 03:13-03:17 (Claude, scratch folder, /auto /nodesktop): install (230 files, scph39001.bin
    chosen over the PAL one, image checked SLUS_210.27), one start from the made shortcut (THIRDAGE_ACCESS_SILENT):
    "EEmem at ...", "access.dll loaded", start lines, the game's memory card check and "unformatted" message
    spoken (PCSX2 made new Mcd001/Mcd002); update (memory cards and a walked trail kept); removal (saves kept).
    NOT tested: the dialogs with NVDA, the pickers, the desktop shortcut and registry entries, another computer.
- 2026-11-30 23:35: LIVE TESTS from now on (player's decision 2026-11-30, see Decisions).
  - GIT since 2026-11-30 23:40 (player's request); remote GitHub origin since 2026-12-03 (see GITHUB above): code,
    tools, mod\maps, this notebook; research\guide stays local only. .gitignore leaves out the emulator copies pcsx2\ and tools\pcsx2_dev\, downloads,
    research dumps, binaries, logs, .venv, the player's *.walked.json). Commit after each working change.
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
  - 22:40 installed access.dll build 22:24:01 d6f98fc901 (md5 c2d13948): the scanner names *SavePoint objects as
    save points (Minas Tirith's Courtyard_SavePoint and 7 more were "Контейнер").
  - Seen while making them, to fix: Helm's Deep start "Точки сохранения, 0" (GameSave_Stable 18 m away is hidden
    as unreachable: the stable's floor not loaded yet); in the save menus gameMode reads "film" (state 5); at the
    Pelennor start a fight showed no "BATTLE start" (walking flag stays 1 there: battle.cpp's battleNow).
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
  - 20:57 installed access.dll build 20:55:23 0c3beeaf9b (md5 61fb209f): the Start menu's shown character spoken
    on L1 / R1 ("Idrial, здоровье 201 из 201"; actor at 0x359514, see Proven facts). Use Item (dev 20:52): the item
    list is read ("Kingsfoil, Restores some Health."); Cross on an item opens a SILENT confirm box "Use Item:
    Kingsfoil" where only Cross answered (Circle, R1, arrows did nothing); Cross applies the item to the shown
    character, so the target is chosen with L1 / R1 BEFORE Cross. Open: speak the confirm box.
  - 18:20 installed access.dll build 18:14:46 fb256193b6 (md5 92635875) with the battle reader (mod\src\battle.cpp:
    "Бой. <enemies with health>", "Цель: <name>, здоровье X из Y" for the player's choice of enemy or party member,
    "Ход врага: <enemy>, цель <names>", "<name>: урон N, осталось X из Y" / "повержен", "плюс N здоровья",
    "Промах") and the later-chapter quest filter (Delete no longer names 1401 in Eregion). Player's report
    2026-11-30 that led to it: the chosen enemy, the chosen party member for a heal or buff, and the damage were silent.
  - Player's emulator copy (installed 16:59, tested from the usual shortcut: "access.dll loaded", NVDA spoke, "PCSX2
    reads our XInput pad 0"): pcsx2\access\access.dll (now the 18:14:46 build above), pcsx2\host\
    pcsx2_host.exe (md5 dab2145d), pcsx2\xinput1_3.dll (md5 ba1b076d), PCSX2.ini with XInput on and Pad1 bound to
    XInput-0. Full maps of all 9 levels, 23 of 45 minimaps. Shortcuts: the usual one, and "Третья эпоха - с начала
    (эмулятор).lnk" (Eregion forest start). Backups: pcsx2\inis\PCSX2.ini.before-xinput,
    pcsx2\host\pcsx2_host.before-xinput.exe, pcsx2\access\access.before-xinput.dll.
  - New in that install: smooth stick and buttons through our XInput pad (no keys, no keyboard layout, no ViGEm);
    Ctrl+Delete = bug mark (log block "BUG MARK" + savestate pcsx2\access\bugs\bug_<date>_<time>.p2s); no-spoiler
    names (story triggers "Место по заданию <quest>" / "Место по сюжету", markers without internal names, F9
    without the Watcher); camFix OFF; arrival when the game drops the goal flag near the marker, or 3 m short with
    no progress for 3 s.
  - After each fix: tools\regwalk.py SLOT on the dev copy (slot 1 = forest -> Elf Outpost: 201 s with the orc
    fight, "Пришли", 16:58), then install. A player's bug state: regwalk.py 0 --file pcsx2\access\bugs\<bug>.p2s.
  - Ghidra: tools\gdec.py works (decompiled 0x11a880); the Ghidra MCP server opens the EMPTY project
    ThirdAgePs2Access (the folder was never renamed): use gdec.py.
  - Bots stopped (goalwalk, linkwatch not restarted after the PC restart). Open after live tests: (1) the player's
    bug marks; (2) the planner's one-floor-per-cell limit (keep every floor per cell: bridges, Moria, Helm's Deep);
    (3) camera-to-waypoint key (player's idea); (4) story order (trigger enabled state); (5) 22 minimaps;
    (6) speak the Use Item confirm box.

- Recon (game-recon): done for the port (2026-11-28). Verdict: GOOD, far better than PCSX2. The port is open source
  and built on the player's PC, so the mod can live inside it: BozoEngine's override registry
  (bozo::port::Registry::registerFunction(guest address, handler)) runs our C++ on the game thread at any game function,
  with full RAM access, and can call the game's own functions. Every registered address must be in
  runtime\*.cpp as a literal (tools\tta_overrides_list.py feeds the recompiler), so a new hook address needs a rebuild
  (incremental, minutes), not a new port.
- Injection (inject): done by Claude 2026-11-28, waiting for the player's launch. Route: loader built into tta.exe
  (port_mod\runtime\tta_access.cpp + tta_access_api.h, put in by port_mod\apply_patch.py, which also patches
  tta_port.cpp (installAccess after installDebug), tta_main.cpp (accessSetRam, accessWrapPad) and lists our files
  in source\release_files.txt). The loader is on only when game\access\ exists; it logs to access\loader.log, hooks
  0x216118 (main loop tick, chained before tta_debug's), 0x190a68 (string lookup) and wraps the controller input,
  and loads game\access\access.dll from a copy in access\loaded\. Proof (headless and hidden runs): loader.log
  "hooks: tick 0x216118 (chained), string lookup 0x190a68; 11148 game functions callable", "controller input
  wrapped", "access.dll loaded (load 1)"; access.log "ThirdAgeAccess build ... loaded (load 1)".
  - Hot reload PROVEN: tools\deploy.py copied a new build while the game ran; loader.log "reloading access.dll",
    "access.dll loaded (load 2)" within about a second, the dev server answered with the new code.
  - Dev server PROVEN: 127.0.0.1:27150 while access\dev.on exists; tools\tdev.py (ping, state, r32, rf, str,
    strings, log, say, pad, stick, call, reload). Commands run on the game thread.
  - Controller PROVEN: "pad START 6" opened the Start menu (its strings appeared), "pad TRIANGLE 6" closed it,
    "stick LX LY N" walked the hero (2-3 m per 1.5 s; held right or down made him circle, the camera following him).
- Speech (speech): built, waiting for the player's ears. mod\src\speech.cpp: Prism 0.18.2 (lib\prism, SHA-256
  31c02e3ef2260b4d3b11fb00132f8eb12bc147b5fb17031b580670b117ba7d23, from get-prism.ps1) loaded by full path from
  game\access\prism.dll, one speech thread, one SPEAK line per text in access.log. At start: "Третья эпоха: мод
  доступности загружен." then "Всё готово, приятной игры." (ё, й). The backend survives hot reloads (address kept
  in the process environment THIRDAGE_ACCESS_PRISM). THIRDAGE_ACCESS_SILENT=1 (Claude's test runs) logs and stays
  silent.
- Screen text (screen-text): ported, Claude PROVEN headless on a new game (run7, 2026-11-28): mod\src\menus.cpp
  spoke New Game, Berethor + Attack + "Attack a single target.", the tips Adventure Mode, Scenes, "Quest Journal
  updated", the Epic Scene question with Yes / No, the Chests tip, loot "Berethor: 3rd Age Gondorian Scouting
  Shield". Not checked on the port yet: Start menu screens, Options, save slots, battle targets (kBattleTargets is a
  HYPOTHESIS), the memory card messages.
- Navigation on the port (mod\src\nav.cpp, keys.cpp), Claude PROVEN 2026-11-28 in the test copy, waiting for the
  player's test (build of 03:38, tta.exe staged 03:39):
  - Keys: PageDown / PageUp next / previous object, Home repeat, Ctrl+PageDown / Ctrl+PageUp category (Всё 82,
    Сундуки и тайники 57, Точки сохранения 8, Задания 7, Переходы 10 at the forest start), End walk to the selected
    object (End again or any movement of the player stops), Ctrl+End teleport next to it, Ctrl+Home back. Keys are
    read with GetAsyncKeyState only while the game window has the focus.
  - Scanner: nearest first by 3D distance (opened containers last), "Сундук, 38 метров, сзади справа, 1 из 82",
    "выше"/"ниже" past 3 m; quest markers named from the string table ("Метка задания: Reclaim Elrond's Map").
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
  - SETTLED 19:20: the way to Caradhras is a STORY gate, not a routing problem. Before the caravan quest was done
    the game stopped the hero at the east bank (26.9, -109); once "Defend the Elf Caravan" completed (Rescue at
    Caradhras Pass + Hunt the Wild Men started) the planner found the whole way (179 m) and the walker reached the
    ResCah marker "Пришли" at y 24.7 (up the pass) in 109 s, a tip ("Encounter Meter") on the way. Walking to the
    three Trig_OrcWarBand triggers started no fight. So: a goal the story has not opened yet ends honestly with
    "Дальше дороги пока нет", and the player should take the quests in the story order (the walkthrough above).
  - Wall model since 18:37 (proven by the outpost and caravan walks again): a steep triangle is sampled every
    0.25 m and each cell gets only its local height range, no widening (the whole-triangle range turned
    embankments into walls; widening shut the outpost doorway); y up. Walks no longer stop for a tip: like a
    battle, the walk resumes by itself ("Пауза: сообщение, продолжу после"). Walking is refused with no loaded
    ground under the hero ("Под героем нет загруженной земли"); Ctrl+Home back only onto loaded ground.
  - Test state: research\port\states\caravan_19044.state (the caravan quest just completed, hero by the caravan).
    PS2X_STATE_SAVE_AT=<s>,... saves the hidden test copy to %APPDATA%\TLOTR_TTA_Recomp\states\slot0.state.
    Dev commands added: plan X Y Z, triggers, walktrig NAME, walls up|off|down.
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
  - West Moria names: quest places *_Blink* (MidQuest_Blink1/2, PitQuest_Blink1, BookQuest_Blink1,
    DwarfVaultBlinky), save points *_gamesave (Entrance_, Mine_, Necro_, BalPit_, Dwarrow_, MidMoria_, Throne_),
    7 DwarfRune_A1..A7 chests (quest "Find Seven Dwarf Runes"), SecretDoor_A (type 6); Spare_* parked duplicates.
    The scanner now names them ("Руна гномов", "Метка задания: Mid Quest Blink2", "Тайная дверь", save points by
    "gamesave" anywhere in the name). State research\port\states\moria_start.state.
  - The game's own current goal: the minimap (HUD 0x1e7500 -> 0x1e7450) walks the entity pool from 0x3bad18 by
    +0x70 and draws objects with flag 0x80000 in +0x98 (position +0x50), the five nearest: the orange dot. The
    scanner now says "Текущая цель, ..." for them and lists them first in "Задания" (proven: MapBlink_ElfAlt was
    flagged once "Find an Elf Healing Altar" started; none flagged during "Hunt all Warg Packs").
  - West Moria walk 23:34-00:10 (from research\port\states\moria_mine.state): "Пришли" at DwarfRune_A2, A3, A4,
    Necro_gamesave, BalPit_gamesave; the game completed a quest (23:50) and started "Find the Book of Secrets".
    Not reached: Mine_gamesave, DwarfRune_A1 ("Не могу пройти" 60 m), MidQuest_Blink2, Dwarrow_gamesave,
    PitQuest_Blink1, DwarfRune_A7 (timeouts), MidMoria_gamesave (30 m left), MidQuest_Blink1 (10 m left, next to
    SecretDoor_A at (138.7, -28.5)). Epic Scene movies play in state 4 with the flag 0: Start skips them.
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
  - Installed again 04:10 (build 24d3f33778): learned bump-blocks kept while the target stays; Delete = "where to
    go now": walks to the game's current goal (first in "Задания"), or with no goal on the map speaks the started
    quests ("Цели на карте нет. Начатые задания: ..."); "Задания" tags markers the minimap does not show
    ("сейчас не цель", listed after) and Eregion markers of completed quests ("выполнено"). Proven on the test copy
    (East Moria: "Текущая цель, Метка задания: KD Blinky ..." then the inactive ones). The no-goal speech not heard
    yet.
  - Quest states PROVEN (Ghidra on the Quests tab filler 0x1f9138 -> 0x168960 / 0x197580, live read 04:06): table
    *(0x3d48c8), 0x50-byte records, count 0x3d48c4 (87): +0 code "1401" as text, +4 s16 index, +8 name key, +0x18
    description key, +0x28 goal key, +0x4f chapter (11, 12, 14...); state byte at 0x3a6ce6 + index: 0 not started,
    1 started, 2 completed. Map markers carry no quest code (searched the slots); the minimap flag 0x80000 is the
    game's own "active" mark.
  - Zone links learned (04:45, installed for the player 04:55): a jump of more than 10 m while walking is recorded
    as a link (where the hero stepped in -> where he stood after; static list for the session, not saved) and
    the planner uses it as one step (A* edge, cost 4); unlearned Teleport triggers cost +200 per cell within 3 m
    so routes do not ping-pong through them (04:19); dev "linkavoid 0|1". Learned both ways at the drummer:
    (95.9, -154.5) -> (92.9, -169.4) and (94.7, -168.1) -> (97.6, -154.1).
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
  - gameMode on state 4 (23:15): West Moria's caves are free walking in state 4 with the walking flag 1 (F12
    picture: the hero standing in a cave, minimap road); a level load is state 4 with the flag 0 ("other").
  - gameMode on state 5: a message word != 0 is "message" (quest banners in state 5; Cross closes them), the
    walking flag 1 is "explore" (state 5 is also free walking in parts of Eregion), else "film". Results screens
    can be state 5 too (hero in the arena far below).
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
  - Game state 7 is free roam too (zones past Trig_Zone056 at (-163, -225)): the plain port walked on there (run20,
    state 7, hero 17 m further); the walking flag 0x3B26E4 reads 1 walking, 0 with the Start menu open (RAM diff
    s7_walk / s7_menu). gameMode() takes 6 and 7. Before the fix the walker stopped there and the test scripts
    looked frozen.
  - Treasure Acquired READ (test copy 22:45: "Elegost: Dunedain Layered Leather Overbraces"): iTreas P 0x3b0ba4,
    item class 0x381a78, 0x88-byte lines with the text inline at +0, icon +0x80, key +0x84; all lines spoken at
    once ("Трофеи: ...", "Party:" -> "Отряд:"). Experience Earned / Skill Points Earned (iExp P 0x3b0a74 class
    0x381b08, P 0x3b0b30 class 0x381ac0): empty in the test copy (TTA_CHEATS=win gives no experience); layout NOT
    read yet: needs a fight without the cheat.
  - Start menu tour (tools\menutour.py, 22:50): spoken: commands, party, Stats abilities with help, Equip slots
    and items, Use Item list, Skills, Quests with chapters, Options. SILENT: the Scenes tab (no list object:
    an Apt screen, strings cpp_quchoose "Choose Chapter", cpp_chapdone, btl_locked); the Use Item target choice
    after Cross (no menu object's index changes; not found yet; the battle cursor 0x3a5b40 may hold it: untested).
    Right on Stats raises a stat and Cross asks "Commit Changes?". PLAYER CHECKED 2026-11-30 in the emulator:
    the Stats screen (values of Strength, Dexterity...) and saving the game are read fine; Use Item not tried yet.
- PCSX2 route RE-OPENED 2026-11-29 (player: "в эмуляторе игра работает надежнее", same US image as the port):
  the PAL image is gone, the dev copy tools\pcsx2_dev now boots the US ISO C:\Games\TheThirdAge\disc (dev.py
  ISO). tools\pcsx2_boot.py replays the port's pad_explore.txt by real-time key posts and saved PCSX2 slot 1 =
  forest free roam (05:4x). PROVEN in that RAM (tools\snap.py us_forest): the US PCSX2 RAM has the port's
  addresses: state 0x3a5294 = 6, walking flag 0x3B26E4 = 1, party 0x3a6e50 (2, hero actor 0x00cd11e0 at
  -214.89 -39.62 -181.87), entity pool 0x3bad18, names *(0x3dff84), quest table *(0x3d48c8) with 87, the same 7
  collision subparts. So every port fact (nav, goals, quests, menus) holds in PCSX2 with no address changes.
  Plan: one shared C++ core (mod\src nav / collnav / menus / speech) built twice: in the port DLL and in a PCSX2
  companion exe that mirrors the 32 MB EE RAM each frame (EEmem export + ReadProcessMemory; writes through
  WriteProcessMemory). Open: the analog stick in PCSX2 (key posts give 8 directions; ViGEmBus virtual pad needs a
  driver install, to ask), game calls (teleport by memory writes as on PAL; StartEncounter not needed if the
  Watcher fight works in PCSX2: to check), the string-lookup hook (no hook outside the port: poll DRAW_TEXT).
- PCSX2 HOST PROVEN 2026-11-29 05:44-05:52 (Claude, dev PCSX2 + US disc): tools\pcsx2_host\pcsx2_host.exe runs
  the SAME access.dll as the port: finds pcsx2-qt.exe by path, reads its EEmem export, mirrors the 32 MB EE RAM
  ~30 times a second, calls access_frame, and plays the mod's AccessPad on a ViGEm virtual Xbox 360 pad
  (ViGEmBus 1.22.0 installed 05:41 with the player's OK, signed by Nefarius Software Solutions; ViGEmClient.dll
  from the vgamepad package next to the exe), which PCSX2's Pad1 SDL-0 bindings already take (both copies have
  them). Hot reload as in the port (copies in access\loaded\). Not offered: request_call (F9 story fight), the
  string-lookup hook. Memory writes: AccessHost.write_mem (added 2026-11-29, tta_access_api.h; the port loader
  does not set it yet) does WriteProcessMemory into EEmem and the mirror; nav.cpp teleportTo writes hero x,y,z
  floats to 0x4d8260 when request_call is missing (canTeleport() in common.h). PROVEN 05:53-05:54: dev "tp" moved
  the hero 3 m and the game dropped him on the floor (y -26.23); Ctrl+End to EregionChest_018 logged
  "TELEPORT settled" and "Телепорт: Сундук рядом".
- PLAYER'S EMULATOR SHORTCUT 2026-11-29 06:2x: "Играть Третья эпоха (эмулятор).lnk" in the project folder starts
  pcsx2\host\pcsx2_host.exe --launch "<project>\pcsx2\pcsx2-qt.exe" "<project>\pcsx2\access" -batch -fastboot --
  "<US ISO>". The host (now window-less, -mwindows) starts the player's PCSX2, loads the mod from pcsx2\access\
  (access.dll of 06:17, prism.dll, third-party, dev.on = dev server 27150, maps copied from game\access\maps), and
  quits when PCSX2 closes (-batch: PCSX2 closes when the game is stopped). One host per access folder (mutex).
  Proven on the dev copy 06:14-06:15: "started PCSX2", "access.dll loaded", "PCSX2 closed: host stops". Not yet
  run by the player. A copy of the shortcut is on the player's desktop (player's OK). F9 was PCSX2's
  ToggleSoftwareRendering: unbound in pcsx2\inis\PCSX2.ini with the player's OK (old file PCSX2.ini.before-f9);
  the mod's F9 story fight is not offered in the emulator anyway ("Сейчас недоступно"). The port's saves folder
  (%APPDATA%\TheBozos\The Third Age\cards) holds no save, so nothing to carry over. Folder tools\pcsx2_dev\access\ (dev server 27152, host.log, access.log).
  Proof: "access.dll loaded (load 1)", scanner names, the walk to the Elf Outpost marker over real ground with two
  real battles on the way (Cross pressed by Claude), "Трофеи: Отряд: Lembas. Отряд: Kingsfoil. Отряд:
  Kingsfoil", then "Пришли" at (-78.0, -174.5). Virtual pad test before: stick up walked the hero 10 m.
  PCSX2 slot 1 of the dev copy = forest free roam (US). Mod change for it: keys.cpp focused() follows
  host->game_window's process.
- PCSX2 route (retired 2026-11-28): recon, injection, speech done; menus, tips, battle, scanner, map of walked places,
  autowalk by posted keys and teleport by memory writes were proven on SLES-52801 (details in the facts below).
  Player tests then: menus "все озвучивается отлично"; navigation "ужасна" (play-4), which led to the port.

## Resources

Community, tools, dumps and documentation found for this game, one link each with
what it gives.

Native PC port (found 2026-11-26, built and run by Claude 2026-11-28):
- TheBozos/TLOTR_TTA_Recomp https://github.com/TheBozos/TLOTR_TTA_Recomp , MIT, on BozoEngine (MIT). Releases daily
  (v0.1.0 2026-11-23 .. v0.1.4 2026-11-26). Its docs\RECOMP_NOTES.md (178 KB) and runtime\*.cpp name game functions
  and data (US addresses); copies read in this session: runtime\tta_debug.cpp (warps, battles, Lua functions),
  tta_2d.cpp (2D and Apt drawing, UI traces), tta_port.cpp (overrides).
- Port debug traces (environment variables, print to stdout): TTA_STR_TRACE=1 every localised string lookup
  0x190a68(key) with its text; TTA_APT_TRACE=1 C-to-ActionScript calls 0x2d5970; TTA_BIND_TRACE=1 bound UI variable
  reads 0x2d2190; TTA_TEXT_TRACE=1 text layout 0x1bbea0; TTA_2D_TRACE=N 2D draws; TTA_RES_TRACE=1 resource loads.
- Its pad scripts source\tools\pads\*.txt ("frame:BUTTON/frames"); pad_explore.txt takes a new game to free roam in
  the Eregion forest by frame 14900.
- Ghidra: extension chaoticgd/ghidra-emotionengine-reloaded v2.1.39 for Ghidra 12.2 installed 2026-11-28 into
  C:\tools\ghidra\ghidra_12.2_PUBLIC\Ghidra\Extensions (GitHub release asset; gives the R5900 language, MMI
  instructions; the default MIPS loader decoded this code as garbage). Ghidra project
  C:\tools\ghidra-projects\ThirdAgeAccess.gpr (named for the folder after its rename) holds SLUS_210.27 analysed as
  r5900:LE:32:default
  (headless, log ThirdAgeAccess_import.log). tools\gdec.py reads it while the session's MCP server holds another
  project: dec / xref / str / rename.

Host emulator of the retired PCSX2 route (checked 2026-10-30):
- PCSX2 https://github.com/PCSX2/pcsx2 , GPL-3.0. Latest stable v2.8.2 (2026-09-04); nightly v2.9.148 (2026-10-28).
- PINE IPC in v2.8.2 (pcsx2/PINE.cpp, default slot 28011, enabled in settings): Read8/16/32/64, Write8/16/32/64, Version, SaveState, LoadState, Title, ID, UUID, GameVersion, Status. No breakpoints, no button input (unlike PPSSPP's debugger). Master has the same 16 commands.
- v2.8.2 exports the host address of PS2 main RAM as the symbol `EEmem` (pcsx2/Memory.cpp:81 `_declspec(dllexport) uptr EEmem, IOPmem, VUmem;`): an outside program can read the whole 32 MB with ReadProcessMemory, much faster than PINE for large scans.
- PCSX2 GameIndex (pcsx2\resources\GameIndex.yaml:21480): SLES-52801 "The Lord of the Rings - The Third Age", region PAL-M5, gsHWFixes halfPixelOffset 5, nativeScaling 4 (graphics only; no gameplay fixes needed). Other releases: SLES-52802 (FR), 52803 (DE), 52804 (IT), 52805 (ES), SLAJ-25051, a Korean SLKA entry; the USA release is a different disc (addresses from US cheats need checking).

Accessibility search, all on 2026-10-30, result: no blind-accessibility mod exists for this game or for PCSX2 in general.
- Molitvan/blind-accessible-games-list README (api.github.com raw, 47381 bytes): no "Lord of the Rings", "Third Age", "PS2", "PlayStation 2" or "PCSX2" entry.
- Accessible Gaming Wiki BlindAccessibleGames (curl with a browser agent): no match for Third Age, Lord of the Rings or PS2 in the page text (the page may have refused the fetch: absence not proven).
- GitHub search API (gh not logged in): "third age accessibility", "third age blind", "pcsx2 screen reader", "pcsx2 nvda", "lord of the rings accessibility", "lord of the rings blind", "third age ps2": nothing for this game. "pcsx2 accessibility": only docker and server projects. "ps2 blind accessible": one hit, see the sibling mod below.
- Web search in English, site:forum.audiogames.net, Russian, Spanish, Chinese: nothing about accessibility for this game.
- Nexus Mods: not searched (no PS2 game domain for this title).

Sibling PS2 accessibility mod (methods only, no code copied):
- EdgarLozano185519/DBZ-BT2-Accessibility-Mod https://github.com/EdgarLozano185519/DBZ-BT2-Accessibility-Mod : Dragon Ball Z Budokai Tenkaichi 2 (PS2, SLUS-21441) on PCSX2 2.9.32.
  No licence (GitHub reports none): read for methods, never copy.
  Created 2026-09-08, last push 2026-09-11, 4 releases (v2026.09.08-r1 .. v2026.09.10-r1).
  Python companion reading game memory over PINE (pine_client.py, pcsx2.py turns PINE on in PCSX2.ini after a backup), NVDA via nvdaControllerClient with SAPI fallback, menus read from the game's drawn text, cutscene dialogue spoken, map navigation with stereo tones and teleport, F12 = read the screen's text.
  Its docs/memory-map.md (146 KB) and project_status.md show the method on a PS2 game.

Game data and RAM leads (checked 2026-10-30):
- RetroAchievements set "The Lord of the Rings: The Third Age" (PS2), 67 achievements, by SnowPin, 2023-06-08 (e.g. https://retroachievements.org/achievement/325859): its code notes name RAM addresses (quests, scenes, party). Reading them needs an RA account or API key; which disc hash (US or PAL) they target: UNKNOWN.
- CodeBreaker codes per character (almarsguides.com/retro/walkthroughs/PS2/Games/LordOfTheRingsTheThirdAge/CodeBreaker/...): encrypted CodeBreaker format, probably for the US disc. A lead, not a fact.
- StrategyWiki https://strategywiki.org/wiki/The_Lord_of_the_Rings:_The_Third_Age : walkthrough, characters, chapters (for names and story order).
- PCSX2 wiki page https://wiki.pcsx2.net/The_Lord_of_the_Rings:_The_Third_Age (compatibility notes).
- No tool known for the game's .SAS/.SCP containers (web search 2026-10-30); a fanedit.org thread notes the .PS2 movies resist the usual PSS tools.

## Decisions

Each decision with its reason, so it is not reopened by accident.

- 2026-10-30: goal is blind play with NVDA; player's level (non-coder), language (Russian) and screen reader (NVDA) taken from the player's earlier projects (ForceUnleashedPspAccess, ReturnOfTheKingGbaAccess). Project folder in Documents (player's choice).
- 2026-10-30, player's choice: start recon right away ("начинай исследование").
- 2026-10-30, player approved: the emulator they supplied is NOT used.
  It is PCSX2 1.6.0 (pcsx2.exe PE timestamp 2020-05-06 18:11:42, i386 32-bit, old plugin system: GSdx32, LilyPad, SPU2-X, wxWidgets UI).
  It has no PINE IPC, no exported EEmem, no savestate control from outside.
  Replaced by PCSX2 v2.8.2 (64-bit, Qt UI, PINE, EEmem export) in the project folder.
  The old copy in Desktop\soft\123\other\Playstation 2 is left untouched.
- 2026-10-30, recon verdict: HARD but doable. Reasons: offline game with no protection;
  PCSX2 2.8.2's PINE (memory read and write, savestates, game ID) and exported EEmem give an outside program full memory access;
  a PS2 sibling mod (DBZ BT2) proves the route; turn-based battles need no reflexes and the UI elements have names.
  Costs: stripped MIPS code, no RAM map for SLES-52801, no remote breakpoints in PCSX2 (unlike PPSSPP's debugger), game data packed in unknown "LRTC" containers, free 3D exploration needs a scanner and autowalk.
- 2026-10-30, planned route: PCSX2 2.8.2 portable in pcsx2\ with PINE on (slot 28011);
  a Python 3.12 companion (prismatoid for NVDA, as in the PSP and GBA projects) that is also the launcher: it starts PCSX2 with the ISO, checks the game ID SLES-52801 over PINE, reads RAM (PINE for small reads, ReadProcessMemory at EEmem for big scans), and presses buttons by sending keys to the PCSX2 window.
  Text capture first by polling RAM (Apt text fields and menu items);
  fallback: a PCSX2 patch (pnach) that adds a small MIPS hook writing text pointers to a buffer the companion reads (the PS2 equivalent of PPSSPP's log-only breakpoints).
- Top risk and settling test: whether the menu items, the focused item and dialogue text can be found in RAM without breakpoints. The inject stage proves the route with a companion log line holding the game ID and a word read from RAM; screen-text then searches RAM for a visible menu word.
- 2026-10-30: BIOS files copied from the supplied emulator's bios folder into pcsx2\bios (PAL BIOS for a PAL disc: SCPH-70004_BIOS_V12_PAL_200.BIN, SHA-1 434bc0b4eb4827da0773ec0795aadc5162569a07; also 30004R V6 PAL, scph10000, scph39001).
- 2026-11-28, player: the PS2 emulator is dropped; the mod targets the native PC port TLOTR_TTA_Recomp with the US
  disc. The "PS2" mark goes: notebook and CLAUDE.md titles now, the folder ThirdAgePs2Access -> ThirdAgeAccess at the
  end of the session (Windows will not rename the folder a session runs in). Port installed in C:\Games\TheThirdAge
  (player's choice), outside the project, so the rename cannot break its build.
- 2026-11-30, player: stop driving the work with the bot; LIVE TESTS by the player in the emulator, Claude fixes
  from the log, the dev server and the bug savestates (Ctrl+Delete). Reasons: the bot played with god/kill/calm and
  teleports, and lost hours on its own problems (Scenes viewer, Steam pad, keyboard layout, the Rohan loop); the
  player's own way of playing and the wording show only in a live test. The bot stays as a short self-check
  (tools\regwalk.py). Emulator over the port for play: the port closed itself 3 times at the Witch-king and never
  starts the Watcher fight; the same access.dll runs in both.
- 2026-11-30 21:50, player: no long bot runs at all, not even as a scout ahead. For the later chapters (Helm's Deep,
  Osgiliath, Minas Tirith, Pelennor): first memory-card saves of the US disc at each chapter (downloads need the
  player's OK per file), then the planner keeping every floor per cell. Short self-checks (regwalk.py) from those
  saves replace the scout.
- 2026-11-30, player's idea ("как в Тенях и Войне на Севере"): the mod's stick through XInput inside PCSX2. PCSX2
  2.8.2 loads xinput1_3.dll from its own folder first (pcsx2/Input/XInputSource.cpp, "commonly used by wrappers"),
  so our wrapper there needs no injection and no other program sees the pad (the ViGEm pad reached Steam).
- 2026-11-28 (Claude's proposal, to be confirmed by the player): the mod is built INTO the port (an extra runtime
  source file registering overrides, loading a hot-reload DLL), not an outside companion reading memory. Reason: game
  thread, exact moments (every string lookup, every menu call), the game's own functions callable, analog stick
  settable; the external route would rebuild PCSX2's polling and key posting with no gain.

## Proven facts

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
- Scanner "Пока недоступно" (player's design 2026-11-29 23:10: hide what the game does not let him reach yet):
  a sixth category; the other categories show only places available now. Reasons: "открыт" (chest +0x174 == 0),
  "выполнено" / "сейчас не цель" (quest places without the game's goal flag 0x80000), "пути пока нет" (collReach:
  one flood from the hero over RAM + level-file ground within 200 m + teleport links, planner rules; 59 places in
  97 ms in Rohan, refreshed every 5 s / 10 m / mesh change). Places past 200 m say "путь не проверен". Learned
  zone links are appended to access\maps\<level>.links ("learned" lines, collLearnLink). Eregion links: 7 (paired
  doors Trig_Teleport_A_to_B -> B_to_A, IGC02b -> PIW_Outpost; tools\levellinks.py over research\port\ram_15000.bin);
  Eregion from the player start on foot + those links: 131 of 193 places (the Trig_*OutTeleport doors' far ends are
  not in the files: learned in play). Deployed to pcsx2\access 23:22 (build 23:21:21).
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
- Scanner "Сюжет" order (00:18): steps whose trigger name shares a 4+ letter word with a started quest's name
  (quest table + gameText("qst_<code>_nm")) come first, spoken "Сюжет, по заданию <quest name>: <step>"; the bot
  (goalwalk quest_words) ranks story triggers the same way. Deployed to pcsx2\access (build 00:18:31).
- Scanner "Сюжет" (player 2026-11-30): category after "Задания": the level's one-shot triggers not fired yet
  (flags bit 0 and bit 2 clear), cameras / films / sound / fog / zones / teleports / debug left out, spoken as
  "Сюжет: <name without Trigger_, underscores as spaces>" (Rohan: "Сюжет: Sacked", "Bridge2", 20 of them).
  Unreachable ones go to "Пока недоступно" like the rest. Rohan lessons (23:53): RohanB1_CamTrig1..4 are teleports
  named Cam (camera regions) whose arrival points sit by the other end's trigger, so a route out re-entered them
  and the hero bounced (-254, 226) <-> (112, 92); routes now keep 6 m off every level-file link trigger unless the
  goal is there. Links from unplaced triggers (0, 0, 0) are dropped. Doors learned in play go to
  access\maps\<level>.learned (the .links file is replaced by tools\levellinks.py copies). Deployed to pcsx2\access
  2026-11-30 00:11 (build 00:10:08).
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
- THE GAME'S MINIMAPS (2026-11-30 01:00-02:45). HUD (Apt "AdventureHud") object 0x3b26a8: current map record
  at +0x70 + idx*0x48 (idx +0xb8), filled by 0x1e6640 from the area movie's Apt variables iAHUD.mh.l / t / r / b
  (world rectangle), w / h (picture size), n, a; 0x1e7500 maps the hero into it linearly. The pictures are per area
  Apt movies in the level pack ('apxf' titled <pack>_<area>, e.g. e02c03_24-27d, e01c04_mausoleum02): 'cons' (Apt
  constant file: entries {1, name offset}{7 int | 6 float}), 'ibur' geometry: colour groups {u32 2, RGBA alpha
  0x7f, 32 zero bytes} then polygons (int16 vertex count, sign varies, then (x, y) int16 vertices; fanned), first
  group the dark background, then the light walkable fill, dark fills over it (pillars, walls). Placement: shape
  units are 1/16 or 1/32 picture pixel: the first polygon's int16 tag after the background colour is -2 for 1/16
  (Rohan, Eregion, Pelennor) and +2 for 1/32 (East Moria, Helm's Deep, Osgiliath, Minas Tirith); some maps also go
  through a movie matrix in 'apti' (mausoleum02 0.3455 + (24.55, 11.4)). The picture spans l..r x t..b, no rotation.
  PROVEN in the port's code 2026-11-30 03:00 (build\build\tta_gen\tta_012.cpp):
  - 0x1e7500 puts the hero at w'*(x-l)/(r-l), h'*(z-t)/(b-t);
  - it sets iAHUD.m.iMap._width / _height = w', h', iMap._x / _y, iAHUD.m._rotation (180 - camera yaw) and
    iAHUD.p._x / _y / _rotation;
  - w', h' are the record's w, h times the HUD zoom at 0x36de7c (0x1e6bc8: the zoom is smoothed toward 100 %,
    the shorter side at least 100, at most 1500);
  - record fields: +0x24 r, +0x28 l, +0x2c b, +0x30 t, +0x34 w, +0x38 h, +0x3c n, +0x40 a.
  Where the Apt shape's declared bounds (apti: u32 1, 0x09876543, left, top, right, bottom) differ from w, h, the
  bounds can be the size instead (hall2: 100 %).
  tools\minimask.py tries three placements per map: 16 w h (+ matrix), unit w h, unit bounds. It keeps the best
  one when a trail fits it 60 %+. Trails come from the dev PCSX2 bot's walked maps and from the port test copy's
  game_test\access\maps\*.walked.json (Helm's Deep, Osgiliath, Minas Tirith, Pelennor were walked there); the best
  fit over the sources counts, because the port's Eregion trail has teleport hops off the road.
  Result 03:02: 23 of 45 maps kept (5 before):
  - Eregion zone8-9 97 %, zone12-27 91 %;
  - East Moria hall1 93 %, hall2 100 %, hall2start 80 %, hall2middle 84 %, mausoleum01 89 %, khazaddum 89 %;
  - Rohan 20-23d 100 %, 24-27d 97 %, 48-51d 94 %, 70-75d 99 %, 80-84d 94 %;
  - Helm's Deep mainkeep 99 %; Osgiliath plaza 71 %;
  - Minas Tirith alleywaysandouterwall 96 %, berethorhome 74 %, fourthgate 99 %, secondgate 100 %, thirdgate 97 %;
  - Pelennor 1-5 94 %, 6-10 65 %, 11-15 100 %.
  Tools: tools\minimaps.py (parse, draw), tools\minicheck.py, tools\minibbox.py (model test per map),
  tools\minimask.py (-> mod\maps\<level>.mini, 0.5 m walkable cells grown 1 m). tools\linkwatch.sh reruns it every
  3 minutes and copies the .mini files to both emulator copies. The mod loads <level>.mini ("COLL n minimaps"), and
  a cell dark on the minimaps costs 3x in collPlan. 45 area minimaps exist in 8 of 9 levels (none in E02C01).
  Copied to pcsx2\access and the dev copy 03:02.
- Trigger objects (Ghidra 0x1b6498, the fire; 0x26bfd0 runs the level script's scripts[n](self)): handle
  signature 0x00020AF0 at +0x24, +4 name id, +0x10 the scripts[] index run on entry, +0x18 a second script
  (direction), +0x1c the placement blob (position at blob+0x70), +0x20 flags: bit 0 = has fired (one-shot), bit 2 =
  fires every time (zone, camera, sound triggers). tools\triggers.py prints "script N fired|ready|repeat"; goalwalk
  skips fired ones (it went 350 m back for a film long played, 21:37).
- Level script messages: SendMsg(self, 900, 0, 1, {zones}) sets the zones kept loaded; (7, 0, 71, ID) teleports the
  hero to entity ID (a *_PIW placement: Cat2_TeleportTrig -> Mau_PIW (104.66, 97.23, -40.57), seen in game);
  (1500, ID, 502, 1|0) turns trigger ID on/off; (3301, ID, 200|201) random-encounter zones on/off.
- Zone triggers must be crossed at floor height: the hero standing in the void (0.5 m under the unloaded floor)
  walked through Mau4_ZoneTrig2 / Mau5_ZoneTrig without firing them; lifted to the floor (y 87.2) he fired them and
  the east hall's 1213 triangles loaded (21:20). The walker now counts *ZoneTrig* names as zone triggers.
- Hero position in Moria: writing x at 0x51a2d0 moved the hero (PCSX2 19:12; copies at 0x3d2040, 0x4ab2c0,
  0xc34a30 follow). A hero put on a part whose collision is not loaded stands in the void and triggers there do not
  fire (teleport to (118, 89.4, 5.3): floor really at 85.56, coll_195 not loaded): teleport is no route past
  unloaded zones.
- gameState 5 also means "a prompt is offered" (the save point's X): the state stays 5 while the hero walks near a
  save point or in the Mausoleum west room. A battle can run in state 6 (Hall3, 20:30): battle = Menu0 built
  (0x3b1064 - 0xc == 1), not the state.
- A dev hot reload of access.dll resets godMode / killMode / calmMode: re-send god 1, kill 1, calm 1 after every
  reload (the party lost a 12-minute fight at 19:35 because of this, the game went to the title screen).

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
- Minimap (capture research\port\caps\frame_014925.png and TTA_2D_TRACE=2): a round map at the top right, green disc
  (Apt fill 0x31492b), the walkable road drawn as a pale strip (rgba 0x8fbc71, triangle strips of 30 and 22 vertices
  from the Apt shape renderer 0x2ca3ec / 0x2ca698), the yellow hero arrow, a red marker and the "N" letter. The road
  is a vector shape the HUD movie draws from the level's data, so the designers' own map of walkable roads exists for
  every region. HYPOTHESIS: its shape data and the world-to-map matrix can be read at the Apt shape call 0x2c9a08.
- US menu objects (ram_15000.bin, then run6/run7 logs): the 24 menu objects sit at PAL address + 0xC00 (iTitle
  UpdateStartItem 0x3b4f64, iAMenu UpdateMenu0Item 0x3b1064, iPopup 0x3b4c88, iMain 0x3b29a0, iNavm 0x3b2a28,
  iOptions 0x3b35f8, iCard 0x3b5598...), named by P+4 / P+8 as on PAL. Base class words: 0x381b98 = arrays at
  P+0x24/0x28, scratch item at P+0x30 (PAL 0x3810D8); 0x381b70 = arrays at P+0x8C/0x90, item at P+0x98 (PAL
  0x3810B0). Item class words = PAL + 0xAC0 (title 0x381018, popup 0x3811e0, action 0x3813e0, status 0x381428,
  options 0x381688, command 0x381958, language 0x380f88), same entry layouts.
- US messages (ram_13560_tip.bin with the Chests tip on screen): MESSAGE_KIND 0x3B3788 = 1, box pointer 0x3B3794 ->
  0x3b4244, text after the class words 0x38D9A8 0x38D9B8 (PAL notice marks + 0xA50; question marks taken as
  0x38DA18 0x38DA28, proven by the Epic Scene question read in run7); DRAW_TEXT (UTF-16) at 0x4179D0 (PAL + 0xC00).
- The US release has no language select at boot (English only); the title menu comes first.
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
- Havok world (2026-11-28, Frida on game_test: tools\fcount.py, fdump.py, subparts.py, triggers.py; dumps
  research\port\live_east.bin): hkWorld object 0x4a5070; collidables {shape, -1, transform, 0} follow the world
  word, 314 of them: 293 + 8 phantoms/spheres (shape vtables 0x382c00, 0x382e98 with the radius at +0xC), 6
  characters (0x382c88), 6 BvTree meshes (0x382e20, mesh +0xC with 1 subpart each) = the 7 subparts the planner
  reads (5 forest pieces x -235..-56, z -244..-65, the battle arena, a 2-triangle stub). The same 7 subparts in
  every dump (forest start, x -69, north, save point 7 at (-22.6, 27.8), after walking east): nothing streams.
  No height field object; the height-field agents 0x33f380, 0x29d1d0, 0x29cdd0, 0x29d6e0 never ran (also off the
  meshes). On the meshes only the BvTree agent 0x293d50 runs (972 calls in 4 s).
- The controlled hero is the party member the camera looks at, NOT always slot 0 (2026-11-29 06:16, test copy,
  dump research\port\rohan_village.bin): party 0x3a6e50, count +8 = 5, actors at +0xba4 + k*0x20; slot 0
  (0xcce6c0) stood parked at (-169, 403, 2) on a 10-triangle stub while the camera look-at (514.4, 2.56, -85.0)
  sat 1.4 m over slot 4 (0xcd11e0, 514.4, 1.14, -85.0). game.cpp heroActor() now picks the slot nearest the
  look-at (within 5 m), keeping the last one otherwise; the planner then found a 23-waypoint route there.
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
- PCSX2 quests (dev copy 07:58): the minimap goal flag stayed 0 on every MapBlink marker while 1111 Collect Elf
  Artifacts, 1112 Hunt all Warg Packs, 1115 Hunt the Wild Men were open; the main quests after Rescue at Caradhras
  (1103) wait for those fights. Chapter 1 codes (string table): 1101 Journey to the Elf Outpost, 1102 Defend the
  Elf Caravan, 1103 Rescue at Caradhras Pass, 1104 Find an Elf Healing Altar, 1105 Help Idrial to Lothlorien,
  1106 Reclaim Elrond's Map, 1107 Find Hadhod the Dwarf, 1108 Find Moria's West Gate, 1109 Enter Into Moria,
  1110 Help Hunt Orc Warbands, 1111-1115 as above plus 1113 Defend Elf Healing Altars, 1114 Follow Fellowship.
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

Game menus (2026-10-30, Claude on the dev copy: RAM snapshots after each key press, tools\ndiff.py and cdiff.py over 6 to 9 snapshots, screenshots to confirm each move; then companion\menus.py log lines matching every move):
- Every menu is a C++ object in .bss 0x003AF000-0x003B5000 at a fixed address. Call P the address of its base class word, 0x003810B0 or 0x003810D8 (13 objects of each kind seen).
- P+0x18 = selected index, P+0x14 = selected item id (equal to the index in most menus; memory card: Retry 0, Continue 3); -1 = never opened or reset after leaving the scene.
- P-0x0C = 1 once the menu was activated; 0 while only prepared (title object holds index 0 while the language select is on screen, self-test 02:52:15). A closed menu keeps 1 and its index until its scene resets it, so the reader speaks on changes only.
- Item array pointer and count: P+0x24 / P+0x28 for class 0x003810D8, P+0x8C / P+0x90 for class 0x003810B0. The word right after (P+0x30 or P+0x98) is a scratch item whose first word is the item class, which gives the entry layout. The scratch item is NOT the selected item (title menu held "More" while "New Game" was selected).
- Entry layouts by item class: 0x003804C8 language (size 0x18: id, key "titl_ENG", ?, text pointer at +0x10, style);
  0x00380558 title menu and its sub-menus (size 0x10: id, text pointer, style, 0);
  0x00380720 memory card dialog (size 0x48: id, inline text at +4, style at +0x44);
  0x00380920 battle actions (size 0x28: code "Aspr"/"BTnt"/"Skip", name pointer, style, hint pointer at +0x0C);
  0x00380968 battle "whose turn" (name pointer at +8, e.g. "Berethor"; size HYPOTHESIS).
- Style word 0x0038B218 marks the highlighted entry, 0x00388B08 or 0x003847C0 a normal one (seen, not used yet).
- P+0x04 and P+0x08 point to the menu's Apt clip name and update function name.
  All 24 objects (st_0 snapshot): 003AFE74 iExp.UpdateExpItem, 003AFF30 iExp.UpdateSkillItem,
  003AFFA4 iTreas.UpdateTreasItem, 003B00D0 iSwap.UpdateSwapItem,
  003B0174 iCStatus.UpdateStatusItem (battle turn owner), 003B0464 iAMenu.UpdateMenu0Item (battle actions),
  003B0538 iAMenu.UpdateMenu1Item, 003B1DA0 iMain.UpdateMainItem (Start menu commands),
  003B1E28 iNavm.UpdateMainItem (Start menu tabs), 003B1F28 iMain.UpdatePartyItem (party list),
  003B1FA4 iStat.UpdateAbilityItem, 003B2004 iSkill.UpdateCatItem, 003B20C8 iSkill.UpdateSklItem,
  003B225C iItems.UpdateItemItem, 003B2348 iInv.UpdateCatItem, 003B2414 iInv.UpdateWeaItem,
  003B2748 iQuest.UpdateQuestItem, 003B280C iQuest.UpdateChapterItem, 003B29F8 iOptions.UpdateOptionsItem,
  003B4088 iPopup.UpdateMenuItem (all yes/no and memory card pop-ups),
  003B4364 iTitle.UpdateStartItem (title menu and More), 003B43B8 iTitle.UpdateCreditsItem,
  003B4470 iPalMenu.UpdatePalItem (language), 003B4998 iCard.UpdateSlotItem.
- More entry layouts: 0x00380BC8 Options (size 0x24: id, has-two-values flag, value index, name ptr, style, value 0 ptr, value 1 ptr, help ptr, fixed text ptr used when the flag is 0, e.g.
  Difficulty "Medium"); 0x00380E98 Start menu commands and tabs (size 0x44, name ptr at +4);
  0x00380E50 party list (size 0x38: index, name ptr, style, HP text "177/177" inline at +0x0C, AP text "65/65" inline at +0x1C);
  0x00380E08 Stats abilities (size 0x18: index, name ptr "Strength:", description ptr, style, value, base value).
- Pop-up message on screen: the word at 0x003B2B94 points to the message box (0 when none, st_0 and tm_0);
  the text follows the class words 0x0038CFC8 0x0038CFD8 inside the box (box 003B2EA0 memory card text, box 003B33B8 "You received an Epic Scene...");
  "_" stands for a non-breaking space.
  Tutorial pop-ups do NOT follow this: during "Adventure Mode: ..." the pointer stays 003B2EA0 whose text is already the next tip "Scenes: Gandalf...", and the shown text sits at 003B2C2C after other class words (0x0038CF58 0x0038CF68);
  0x003B2B88 is 3 then, 1 during the yes/no question, 0 with none (HYPOTHESIS: message kind).
- Start skips cutscenes; Cross closes tutorial tips and the "Quest Journal updated" notice (Start does nothing while it is up). L1/R1 switch the character on the Stats screen; L2/R2 switch Start menu tabs.
- Memory cards (state before 2026-10-30 21:57, see Game folder changes): pcsx2\memcards\Mcd001.ps2 and Mcd002.ps2 were 8 MB and blank (every byte 0xFF;
  emulog "McdSlot 0 [File]: Mcd001.ps2 [8 MB, UNFORMATTED]"), so the game says "The memory card (PS2) in MEMORY CARD slot 1 is unformatted." at every start.
  The game formats it itself: its string table holds GDS_formatprompt / GDS_newunformatted "...is unformatted.
  Format memory card (PS2)?", GDS_formatting, GDS_formaterror, GDS_formatdeclined (snapshot mm_0 at 0x00513b54-0x005140e3).
  HYPOTHESIS: the format question comes at the first save; answer Yes. No emulator setting needed.
- Texts are UTF-8 ("Português" = bytes 50 6F 72 74 75 67 75 C3 AA 73) in the game's string table (0x00BA0000 area after language select, in the chosen language). The title submenu, battle names and hints all come from it.
- Battle action list: Attack / Taunt Foe / Skip with hints "Attack a single target.", "Exclusively draw an enemy into combat.", "Skip this turn in the battle queue." (menutest 875-882).
- Battle text lives as ActionScript strings (EA Apt) in a heap that moves between snapshots: diffs with only 2 snapshots per index gave hundreds of false hits there. Use the static C++ menu objects instead.
- Controls (player 2026-10-30 and dev test): d-pad moves the menus; in battle, after Cross on Attack the d-pad (and the left stick) moves the target; Circle backs out of menus and cancels the target choice; Triangle closes the global menus such as the one opened with Start (Triangle does nothing in the target choice). The first scripted battle ends after one attack.
- Game shape (player, from memory, 2026-10-30): no puzzles and no jumping (jump does not exist). The game is battles, collecting loot and items (including unlockable movie scenes), and walking from point A to point B. So the needs are menus, battle, scanner and autowalk; no platforming aid.

World and positions (2026-10-30, Claude on the dev copy, savestate 8 = first free-roam spot of chapter 1 after the tips; tools\posfind.py walked the hero with W and S and kept the floats that stand still while standing and move with each walk, snapshots research\snaps\pos_0..pos_5):
- Hero position = 3 floats x, height, z. Static copies in .bss at 0x003D0AB0 and 0x00402E50 (both equal the hero's transform exactly over 4 positions: -214.887,-39.622,-181.869 then -220.032, -224.963, -221.371 on x). HYPOTHESIS: they stay valid after an area change (not tested yet).
- Unit = metres: the hero's collision box (0x0052EA90 min, 0x0052EAA0 max) is 1.0 wide and 1.73 high; one 1.2 s walk moved about 6.5.
- Height is the second float (y, about -40 here, the ground); x and z are the ground plane.
- The hero's transform node (heap, 0x00CD05E0 in that run): parent pointer at +0, 4x4 matrix at +0x10 (rows: right, up, forward), position at +0x40. Forward row (+0x30) = facing: (-0.786, 0, -0.618) before, (0.346, 0, 0.938) after walking back (the hero turns round). The .bss record 0x003A6EB0 holds the same matrix (rows at +0, +0x10, +0x20, position at +0x30).
- Scene-node table (not used by the mod): the word at 0x0035AC0C points to the world root W; W+0x120 = array of node pointers, W+0x124 = count (307). Nodes of class 0x00383B78 hold a 4x4 matrix at +0x80 (position +0xB0); they mix triggers, sounds and models and carry no name.
- Entity pool (what the scanner uses; snapshots pos_1, chest_post;
  live reads 16:07): the word at 0x003BA118 (.bss) points to the first slot;
  slots are 0x290 bytes; +0x00 next slot (0 ends), 4x4 matrix at +0x10 (rows right, up, forward), position x, y, z at +0x40, +0x80 runtime index, +0x84 name id, +0x88 type;
  empty slots have name id 0 (14 at the end of the chain). Chapter 1 start: 120 slots, 106 used.
  HYPOTHESIS: the same address serves other chapters.
- Names: the level file in RAM holds a "Cnam" chunk (bytes "manC", size, ?, count, then entries id u32 + name[28]); in chapter 1 at 0x0087B580, 1675 names, ids from 0x03E8 (Eregion_PlayerStart, Trig_Zone01, EregionChest_01 = 0x0699...). A small global Cnam (31 names, 0x00739E80) also exists; the level one is the largest.
- Entity types (pool +0x88): 0x22 containers: EregionChest_NN (60 in the name table), Container_Invisible_NN, gamesave01..08, and *_Buffer_N parked at height -200;
  0x00 map markers MapBlink_RecMap, EquipOtpst, DefCarav, FindHad, ElfAlt, ResCah, WesMoria (all flags equal;
  meaning HYPOTHESIS: quest places); 0x06 PenGate_Blocker01/02; 0x19 sound sources AA_*, Audio_Actor_*.
  No hero, party member or enemy in the pool.
- Container state: +0x174 / +0x178 = 2 / 4 when far and closed, 2 / 1 when the hero is near (Chest_054 at about 5 m), 0 / 2 once opened, still 0 / 2 at 16 m. Open = +0x174 is 0. After loading a memory-card save: UNTESTED.
- In-game check: Chest_054 at (-227.9, -40.8, -201.1) was on screen where the pool said; its tutorial tip "Chests: ..." came at 4.4 m; Cross opened it: "Berethor:  3rd Age Gondorian Scouting Shield".
- Trigger handles (signature +0x24 = 0x00020AF0, name id at +4, placement blob at +0x1C with position at blob+0x70; tools\handles.py): 228 in chapter 1, mostly Trig_Zone*, AT_* sound zones, Trig_*Teleport* zone links, Trig_OrcAmbush01, Trig_OrcWarBand05_01/02 (scripted fights), Trig_Tutorial_Chest. Not in the scanner yet.
- Battles: no enemy is placed in the level; fights start from trigger zones (Trig_OrcAmbush01, Trig_OrcWarBand*) and random encounters ("Encounter" strings next to the hero object, EncounterLibrary.cpp in the ELF). The player remembers the same.
- Game mode (snapshots of every screen, table in this session): 0x0035AFAC is not 0 only in battle (9 scripted Nazgul fight, 6 orc fight);
  0x003B1AE4 = 1 while walking (also with a tip or question up), 0 with the Start menu open, in battle, on the title screen;
  after-battle screens have 0x003A3DE0 = 1 and 0x003A3E18 = 1 (title and Options have 0x003A3E18 = 0).
  battle.mode(): battle / explore / message (walking with 0x003B2B88 != 0) / results / other.
- Battle participants: entries of 0x18 bytes from 0x003A4980, slot pointer at +8 (party slots and enemy slots;
  the table is reordered by the turn queue, and keeps the last battle afterwards).
  Character slots (party 0x00CD05E0 Berethor, 0x00CD1440 Idrial in that run;
  enemies in the 0x003BA11C pool): type +0x88 (0x0D enemy, 0x00630008 party, 4 = defeated/removed), runtime number +0x80, HP +0x9C, max HP +0xD98, max AP +0xD9C, AP u16 at +0xA5E, +0xAA0 -> NPC record (class key "isej_sold_1h_sh", then 16-byte keys npc_isejsold_nm / _sn / _hn / npc_orcj_rc).
  Proven: orc HP 102 -> 67 -> 28 -> 0 after hits, Berethor 177 -> 141.
- Names: key -> text from the chosen language's string table, found above 0x00A00000 ("npc_isejsold_nm" -> "Orc Sword Warrior", "npc_berethor_sn" -> "Berethor", "npc_wraith1_nm" -> "Ringwraith Shadow Captain"); Dutch, Swedish, Portuguese and Polish tables also sit lower in RAM (0x0056..., 0x005F..., 0x0064...). HYPOTHESIS: the chosen language is always the one above 0x00A00000.
- Targeting: 0x003A4EE4 = number of characters an action is aimed at, slots from 0x003A4EE8 (the player's choice: 1, the enemy; "Orc Slash": 2, Berethor and Idrial). 0x003A4F40 / 0x003A4F44 hold only the first and missed the second target.
- DRAW_TEXT 0x00416DD0 (UTF-16): copy of the last text the UI set, at every screen: menu labels, tips, target name and "102/102", enemy skill names ("Fell Slash", "Wraith Thrust", "Orc Slash"), damage "36 HP", "Missed!", then "Experience Earned", names, "+52 EXP" counting up to "+528 EXP", "Continue", "Treasure Acquired", "Party:  Lembas".
- Battle action entries (class 0x00380920, 0x28 bytes): AP cost at +0x24 (Taunt Foe 5, Guardian Strike 20, -1 for a category). Battle status panel iCStatus (class 0x00380968, 0x24 bytes): slot, id, name ptr, style, HP, HP, AP, AP, ?; its index is the highlighted party member (whose turn, or the one aimed at).
- Save point: walking onto gamesave01 shows a tip and "Do you want to save your game?" (Yes / No);
  on a blank card "...unformatted.
  Format memory card (PS2)?", Yes formats, then the slot list (iCard, items class 0x0037E610, 0x80 bytes: slot number +4, place name ptr +0x0C, play time inline at +0x19) and "Save complete." (dev copy, 17:2x).
  The memory card question is answered by the game itself: no PCSX2 setting needed.
- Start menu screens (snapshots eq_0, eq_1, ui_0, sk_1, qu_0, stat_0;
  dev copy savestate 12 = the save loaded at the outpost): tab bar iNavm 0x003B1E28 index 0 Menu, 1 Stats, 2 Equip, 3 Use Item, 4 Skills, 5 Quests, 6 Scenes, 7 Options.
  Equip slots class 0x00380CE8 (0x20 bytes: label ptr +8 "Helm: None equipped", slot name +0x0C, help +0x10);
  item lists class 0x00380D30 (0x3C bytes: code "Pot1", name +8, "lEquip"/"lUnequip" +0x10, description +0x14, icon key +0x18; +0x1C is 2 for every item, not the count);
  Skills categories 0x00380DC0 (0x18: skill being learned +4, category +8) and skills 0x00380D78 (0x4C: name +0x10, description +0x14, state ptr +0x1C "lLearned"/"lLearning"/"lLocked", done +0x24, needed +0x28);
  Quests chapters 0x00380C58 (0x20: name +4, description +0x10, "  0%" inline +0x14) and quests 0x00380CA0 (size unknown, one seen: code "1101", name +4, description +0x0C, objective +0x10, status +0x14).
  The Use Item list (iItems) keeps its activated word P-0x0C at 0 while on screen.
- Quest markers -> quests (chapter 1): the level's name table lists QstMsg_EquipOtpst, DefCarav, ResCah, ElfAlt,
  IdtoLoth, RecMap, FindHad, WesMoria,
  EntMoria in the order and meaning of quests qst_1101..1109_nm (Journey to the Elf Outpost, Defend the Elf Caravan,
  Rescue at Caradhras Pass, Find an Elf Healing Altar, Help Idrial to Lothlorien, Reclaim Elrond's Map,
  Find Hadhod the Dwarf, Find Moria's West Gate, Enter Into Moria): MapBlink_<same short name> is that quest's place.
  Other chapters: not mapped yet.
- String table lookups must skip copies of a key followed by nothing or by another key (quest keys also sit in key lists above 0x00A00000).
- Trig_LROutTeleport sits 12 m above the outpost floor on a rock: the walker could not reach it from below; whether "Переход" entries help is for the player's test.
- Camera (snapshots pos_0..5): forward vector x, y, z at 0x003B5370 ((-0.786, -0.021, -0.618) behind a hero facing the same way; turned to (-0.334, -0.139, -0.932) after the walk back), camera position at 0x003B5380 and copies at 0x003B53C0.. (about 4 m behind and 1.5 m above the hero). The stick's up walks along the forward vector's x, z.
- Radar (research 2026-10-30, not solved): the HUD is an Apt movie ("ahud", "Radar Map - extern.ahud_ac = 1";
  UI names iMapInfo, iMapPanel in the ELF).
  Not found so far: no radar picture among PCSX2's dumped textures (DumpReplaceableTextures on the dev copy, 58 textures: only the N letter and the red dot icon), no 2D float polylines in level coordinates, the level file's SPTH chunks are effect paths (GonTree, Photon...).
  A single-frame GS dump (Shift+F8, tools\gsparse.py) draws everything through PATH3 to one frame buffer;
  in the radar area: the black disc (tristrips, 30+27 vertices), the yellow player arrow (7 vertices, centre 2232.6,1874.3 in GS units) and untextured strips of colour (50,46,27,61) that reach far outside the disc (not the roads: no fit to the walked graph).
  Terrain mesh vertices sit in RAM as xyz floats on a 5 m / 2.5 m grid (0x0112EF6C.. in rad_0).
  Next leads: the radar fill may be drawn with a texture in VRAM produced another way, or by VU code;
  find the drawing code from the ELF (strings ahud_ac at 0x00538B08) with a disassembler.
- PCSX2 dev-copy settings for this research are back to normal (DumpReplaceableTextures = false, GSDumpCompression = 2).
- Teleport (dev copy 2026-10-30, savestate 8, tools\tele.py and livetest): the hero position has ten copies (0x003A4020, 0x003A6EE0, 0x003D0AB0, 0x00402E50, 0x004AA6C0, 0x004AA8C0, 0x004C0D00, 0x00C33E30, transform node +0x40 and +0x50 at 0x00CD0620/30).
  Writing 0x004C0D00 moved seven copies on the next frame and the hero stayed;
  writing any other copy alone was undone.
  After the write: the chest tip fired, W/S walked from the new place, Cross opened Chest_054 once he faced it (the Cross prompt appeared after a stick push toward it).
  Teleport to the quest marker MapBlink_RecMap (114 m, "выше") put him on the ground at -32.0 and the scripted battle "Murder of Crows" started at once: story zones fire on teleport too.
- Camera zones (dev copy 2026-10-30, hero at -211, -174.8 near Chest_033): the camera forward at 0x003B5370 jumped from -123 to 23 degrees (and back) when the hero crossed an invisible line, while W stayed held the hero kept walking the same way (the game latches the stick direction until it changes). Steering that re-read the camera at once walked him back and forth over the line.
- Message boxes: slots of 0x28C bytes from 0x003B2C24 (Adventure tip, Scenes tip, Quest Journal notice, Epic question, Chests tip, loot...), each with a slot number at mark-0x10 and a word at mark-4 that turns 1 once the box was shown (HYPOTHESIS: the Scenes tip kept 0).
  0x003B2B88 = 1 while a question or notice is on screen (0x003B2B94 then points to it), 0 after it closes (the pointer may stay), 3 while tutorial tips are queued (the pointer then holds the next tip).

Injection self-test (2026-10-30, companion.log, build inject-2):
- `PINE connected: PCSX2 v2.8.2` 1 s after start.
- `PROBE loaded: python 64-bit, exe=...\pcsx2\pcsx2-qt.exe, game id=SLES-52801 version=1.01 title=The Lord of the Rings - The Third Age uuid=614f4cf4, entry 00110008 = 3c02003a 3c030045, known=True, stamp=56cdf8cca3e9`. PINE ID = disc serial, GameVersion = SYSTEM.CNF VER, UUID = game CRC 614F4CF4 (emulog "ELF Loading: cdrom0:\SLES_528.01;1, Game CRC = 614F4CF4, EntryPoint = 0x00110008").
- `EEmem at 000001c480000000: entry 3c02003a 3c030045, match=True; 32 MB snapshot in 17 ms` (17-29 ms over 4 runs): the whole PS2 RAM can be copied about 30 times a second, so RAM searches and diffs are cheap.
- The host address of EEmem changes every run (0x13faa940000, 0x26e00000000, 0x1c480000000...): always read it from the export.
- Game patches file SLES-52801_614F4CF4.pnach exists in PCSX2's patch database (emulog "Found 2 game patches"; not enabled, contents not read).

- 2026-10-30, ISO 9660 parse (scratchpad isols.py): system id "PLAYSTATION", 2244272 sectors.
  /SYSTEM.CNF (BOOT2 = cdrom0:\SLES_528.01;1, VER = 1.01, VMODE = PAL);
  /SLES_528.01 (2762380 bytes, the game's main program);
  /MODULES/*.IRX (IOP modules AUDIOPF, DBCMAN, DS2U_D, LIBSD, MCMAN, MCSERV, SIO2D, SIO2MAN, IOPRP280.IMG);
  /DATA/LOADONCE.SCP;
  /DATA/MOVIES/<chapter>/*.PS2 cutscene videos (folders E3C3F, E3C2F, E3C1F, E2C5F...: episode and chapter numbering).
  Full listing 161 entries: besides movies, /DATA/LOADONCE.SCP (64 KB), /DATA/GAME/GLOBSCEN.SAS (756514816 bytes) and GLOBSCEN.SCP, and per-chapter pairs /DATA/GAME/E01C/E01C01.SAS + .SCP ...
  E03C, E98C. No loose text, font or language files.
- 2026-10-30, ELF SLES_528.01 (scratchpad elfinfo.py): ELF32 MIPS, entry 0x00110008, 47 sections, .text 0x00110000 (2327088 bytes), .data 0x00358a00, .rodata 0x00384480, .bss 0x003a0b80 (685608 bytes);
  no .symtab (stripped).
  Leftover source paths in strings name modules: Subtitle/Subtitle.c, SPECIF/UFont.c, LL/LLFont.c, DTB/QuestDTB.c, NpcDTB.c, StoryCardDTB.c, ChapterDTB.c, ExperienceDTB.c, WeaponDTB.c, Kernel/EntityManager.c, RegionManager.c, TriggerManager.c, CreditsManager.c, Encounters/EncounterLibrary.cpp, Combat/NegotiateCombat.c, Camera/CamTools.c, Stream/ZoneManager2.c, ScriptObjects/ScriptObjects.c;
  "Animation/ChrCntl_AnimLib/app_rotk" (RotK code base); "Lua 4.0" and Lua error texts; "Havok - Build";
  UI names iAMenu, UpdateMenuItem(s), ActivateMenu0/1/2, UpdateHelpText, ShowTitleMenu, ShowStartMenu, ShowPalMenu, iPopup.iPopup.parts.txt.iText, iInv, iItems, iQuest, iSkill, iStory, iTreas, iMap, navigationmenu, createTextField, textColor, AptSlotBig, AptTrace.
- 2026-10-30: LOADONCE.SCP and GLOBSCEN.SCP both start with "LRTC" 0x18; the words Berethor, Gandalf, New Game, Load Game, Options are not in them as ASCII or UTF-16 (text is elsewhere or compressed).

## Pitfalls

- 2026-11-30 21:19-21:28: the collision planner (collPlanFine) keeps ONE floor height per grid cell, the one the
  cheapest path brought. Any cost change (link squares, boxes) can give a bridge deck's cells the bank's height
  under it, and the deck becomes unreachable: Rohan's Trigger_Bridge2 read "to the loaded edge, 212 m" (via the
  village teleport) with link avoidance, "to the goal, 78 m" without. Worked round by retrying a failed plan with
  the boxes only; the real fix is a state per (cell, floor).
- 2026-11-30 21:15: a bump while a scripted fight's enemies stood on a narrow bridge was learned as a wall and kept
  for the next walk to the same goal (blocks live while the target stays).

- 2026-11-28 22:5x: Frida hooks on the Apt functions 0x2d5970 and 0x2d51f8 (three sessions ended with os._exit)
  killed the test copy silently a minute later. Frida probes stay on rarely called functions, one session at a
  time; prefer the dev server's dumpram and the F5 picture (tools\f5save.py: slot0.png is the screen).
- 2026-11-28: a build deployed straight into the player's running game (hot reload) froze it on their first
  PageDown. Rule since: tools\deploy.py --test first (Claude's copy game_test\, dev port 27151), the player's game
  only after the test copy proved the change.

- Port build (2026-11-28): tta_build.py deletes every file under source\ that release_files.txt does not list
  (remove_stale_sources): our tta_access.cpp vanished and the link failed until apply_patch.py listed it there.
- Port kit compiler: g++ from kit\ucrt64 links only with GCC_EXEC_PREFIX and LIBRARY_PATH set as tta_build.py's
  configure_gcc_paths does (else "undefined reference to __mingw_fe_dfl_env"); access.dll is built without -static
  (only -static-libgcc -static-libstdc++ and static winpthread) and imports Windows' own DLLs only.
- A std::thread object still joinable when the game exits ends the process with "terminate called without an
  active exception" (exit 127): the DLL keeps its threads behind pointers it never destroys at exit.
- Port keys differ from PCSX2's (see Game): the mod's old F12 is the port's screenshot key.
- A key action that takes seconds blocks every key after it (one worker thread): long work (autowalk, teleport) runs in a thread of its own (play-4: camera turn held the queue 12 s).
- Insert and Caps Lock are NVDA's modifier keys: a low-level hook that swallows Insert breaks every NVDA+key command while PCSX2 has the focus. The mod takes PageDown, PageUp, Home, End, Delete, F12 only.
- Testing keys with keybd_event after an Alt tap (to bring the window forward): the hook still sees Alt down for the next key and ignores it; and stealing the focus from PCSX2 opened its pause menu, where a Cross/Enter toggled the frame limiter (turbo 200 % on the dev copy). Dev-harness artefacts, not mod behaviour.
- PCSX2 dev copy speed shows 200 % since that pause-menu accident (dev copy only).

What went wrong and how to avoid it.

- Keyboard layout: PCSX2 binds letter keys by the character they type (Qt key). With the Russian layout (0x0419) the K, L, I, J keys never pressed Cross, Circle, Triangle, Square while arrows worked (dev test 2026-10-30, GetKeyboardLayout 04190419). WM_INPUTLANGCHANGEREQUEST with layout 00000409 to the PCSX2 windows fixed it at once; the companion sends it at start, tools\dev.py before every key.
- Lost key presses also happen when keys are sent during a menu's fade-in (title menu at 100 % speed): check each research step with a screenshot (tools\look.py).
- dev.py's key presses need the dev window to exist; after `dev.py stop` the pid file is gone.

- Fast boot: PINE reports the disc ID and "running" before the game's program is in RAM; the entry point read 0 once (01:48:36, build inject-1 said "not the right game"). The probe now waits up to 60 s for the boot code.
- Ending PCSX2 with terminate (self-tests) gives exit code 1 and writes nothing back to PCSX2.ini; a normal close saves the ini (PINE and other settings stay, PCSX2 keeps unknown values).
- A first PCSX2 run without PCSX2.ini writes defaults with SetupWizardIncomplete = true and opens the setup wizard: never delete PCSX2.ini; PCSX2.ini.default is the untouched default copy.
- The supplied emulator folder's "Read Me Instructions.txt" points to third-party ROM download sites; ignore it, it is not project documentation.
- Stopping a background bot: TaskStop ends the shell, NOT the python child (2026-11-29 07:10: six goalwalk.py ran at
  once, two per game, fighting over the walker). Stop bots by PID (Get-CimInstance Win32_Process, CommandLine
  *goalwalk*) and check that only the wanted ones remain.
- PCSX2 battles are real (no TTA_CHEATS): the emulator bot lost the Elf Caravan fight 07:02 and the game restarted
  the chapter from its start (party 1). Test-only dev command "god 1" (game.cpp godMode) keeps every party member's
  health +0x9C at max +0xD98 and AP u16 +0xA5E at max +0xD9C through guestWrite (host write_mem in PCSX2);
  goalwalk sends it every round when GOALWALK_GOD=1. Never on in the player's builds (dev server only).
- PCSX2 fight froze for good (dev copy 08:32-08:42, picture research\pcsx2_now.png): the bot had pressed Cross into
  Sword Craft -> Guardian Strike (greyed, empty hint) and from then on no button answered, neither the ViGEm pad nor
  keys posted to the window, though frames and pad reads went on. god mode then wrote AP every frame: AP writes
  removed (HYPOTHESIS that they caused it). goalwalk in battle menus now: Menu1 (skill list) -> Triangle, Menu0 not
  on index 0 -> Up, else Cross (plain Attack only). GOALWALK_PINE=28012: PCSX2 savestate 2 every 8 minutes of free
  walking, loaded after 6 minutes without free walking. The run restarted from slot 1 (forest) at 08:43; it had
  reached: Outpost, Caravan, Caradhras (Elegost), Hunt Warg Packs done, the Elf Healing Altar goal.
- dev.py shot needs tools\dev.pid; for a PCSX2 started by pcsx2_host --launch call dev.shot(path, pid).
- "Experience Earned" results screen reads as free walking (test copy 08:58-09:06, picture
  research\port\states\snow_cave.state): state 5, walking flag 1, gameMode "explore"; the stick did nothing, the
  walker sat at "loaded edge" with 0 m moved. Cross x3 closed it. goalwalk: two results in a row at the same spot ->
  Cross x3. PROVEN 09:29 (dumps research\port\exp_on.bin / exp_off.bin): the iExp menu object 0x3b0a74 holds its
  line array at +0x24 (0x583d40) and the line count at +0x2c (6) only while the screen shows, 0 after Cross.
  nav.cpp gameMode: state 5 with +0x24 != 0 -> "message" (the walker pauses, the bot presses Cross).
- Rohan progress (test copy 08:55): pr03, pr05, pr07, pr08, pr09, pr10, pr11 done; pr06 Morwen's Family open
  (cave, Sharku). Snowbourne triggers: Trigger_Trapped (-685.8, 63.5, 266.9) by the Great Hall, Trigger_Exit*,
  Trigger_Wargs (-760.9, 51.6, 101.9), Trigger_Travel_Helms (-761.8, 49.2, 20.6).
- Two bots, one dump file (found 10:44): goalwalk.py wrote its RAM dump to %TEMP%\tta_goalwalk.bin for both games,
  so each bot now and then read the other game's goals (the PCSX2 bot walked at Helm's Deep markers). Since then
  tta_goalwalk_<devport>.bin. Earlier odd goal picks of both bots (07:00-10:44) may come from this.
- Helm's Deep (chapter code 25, level 1041_..._Trig_Water; test copy 09:29-10:46): state 3 with the walking flag
  1 is free walking there (nav.cpp gameMode). Minimap goals Blink_The/Gam/Gim/Leg/Ara/Arm1-2/Bak1-2/Wal1-2/Nit1-2
  stay flagged after arrival; the talks are triggers Trig_Theoden_e2c5v3 (206.8, 31.2, 142.7), Trig_Gimli_e2c5v6
  (250.9, 32.0, 134.7), Trig_Aragorn_e2c5v5 (224.0, 18.6, 156.5), Trig_Legolas_e2c5v4 / Trig_Gamling_e2c5v8 (at
  the origin until active); quest messengers Quest_Find<Name>_Start/_Finish. Quests hd05, hd07 done; hd01, hd09
  open at 10:45. goalwalk now walks to NPC-named triggers first.
- Chapter 1 in PCSX2 (dev copy, 08:43-10:45 from the forest state, god mode): Outpost, Caravan, Caradhras, Wild
  Men, Warg Packs, Healing Altar (last metres by dev tp as in the port), IGC07, altar fights, Elrond's Map, Hadhod,
  West Gate reached 10:44 (IGC11_Trigger). The PCSX2 bot reaches the same story as the port with real battles.
- The Watcher fight STARTS BY ITSELF in PCSX2 (dev copy 10:47 and again 10:52 after loading savestate 2 of 10:45):
  walking into Trig_EndLevel_Travel (88.9, 14.4, 74.9) by the West Gate after "Find Moria's West Gate" (1108 state 2)
  gave a film, then the battle arena with the Watcher (picture research\pcsx2_now.png). So the F9 story fight is
  needed only in the port. BOTH times the fight froze at once in Idrial's skill list (iAMenu Menu1 "Fluid Strike",
  greyed, empty hint; the action menu opened on Sword Craft by itself): no pad button, no posted key changed
  anything (DOWN, CIRCLE, SQUARE, L1, R1, TRIANGLE, UP), frames and pictures went on. The 08:32 freeze looked the
  same (Guardian Strike). HYPOTHESIS: a melee skill with no valid target (the guide: the Watcher cannot be hit by
  melee) soft-locks the menu; god mode wrote only health then. Open: how the bot (and a blind player) fights the
  Watcher safely: ranged Attack with Elegost, Spirit with Hadhod/Idrial, skip the melee ones. Emulator bot
  stopped 10:55 with PCSX2 frozen in that fight (savestate 2 = by the gate before it).
  Clue 10:57: the Menu1 object 0x3b1138 already had its line array +0x24 = 0 (closed) while the picture still
  showed "Fluid Strike"; the stick and Start changed nothing either. The game waits on something else (target?).
  Retry 11:20-11:28 from savestate 2: walking to MapBlink_WesMoria + Cross, Trig_EndLevel_Travel and
  Quest_WGMoria_Trigger did NOT start the fight this time (the two fights began 5-90 s after such steps; the
  condition is unknown). The PCSX2 Start menu closes with START, not Triangle (goalwalk menu rule now Triangle /
  Start / Cross by turns).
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
- Deployed to the player 2026-11-29 12:04 (game\access and pcsx2\access, build daac3e482d): hero slot by camera and
  by the parked members, lift from under the ground, straight walk over open ground, start-pocket push, duplicate
  mesh descriptors, stable mesh key, results screen as a message, Helm's Deep state 3 walking, goal on its own
  floor, PCSX2 teleport (write_mem), test-only god mode (dev command). Not yet tested by the player.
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
- Start menu flag (test copy, Pelennor 13:40-13:45, pictures research\port\states\pel_start.state): the iMain object
  0x3b29a0 holds its list array at +0x24 (0x54b3a0) and count +0x2c (8) while the Start menu is open, on every tab
  (the Scenes viewer too); 0 when closed. The game state then reads 3 or 2 with the walking flag 0, so gameMode
  said "battle"/"other" and the bot's Cross replayed Scenes movies ("The Six Thousand", 100/109). The two Minas
  Tirith "hangs" (state 2, iMain "Stats" rebuilt on every press) were most likely this. nav.cpp gameMode: iMain
  open and walking flag not 1 -> "menu"; goalwalk closes it with Start / Triangle only. The Pelennor Fields walk
  in state 3 with the walking flag 1, as Helm's Deep.
  Pelennor 13:42-13:55: goal Blinkie_Theoden reached (357 m walk); then state 2 with the walking flag 1, no
  message, no Start menu, at (-352.3, 88.5, 117.1) by the next goal Blinkie_Endgame (60 m): the stick, Cross and
  Start moved nothing for 10 minutes (state research\port\states\pel_theoden.state). Open: what state 2 waits
  for there (the README reaches the last battle through the debug warp and cheats).
- Battle menus (PCSX2 Watcher fight, 13:55-14:42, proven by reads and pictures): action list iAMenu Menu0 0x3b1064 and
  skill list Menu1 0x3b1138 (class 0x381b70): entries of 0x28 bytes from the array at P+0x8C: +0 code (ASCII,
  'Aswd' Attack, 'ESwd' Sword Craft, 'ESld' Spirit Powers, 'Itme' Item, 'Aaxe'/'DAxe' for Hadhod, 'Aspr' for
  Berethor), +4 name, +0x0C hint, +0x18 order, +0x20 = 1 when GREYED (Attack, Fluid Strike, Dwarven Cleave vs the
  Watcher), +0x24 AP cost. Selected index P+0x18. Menu1 count = word at P-4 (stale entries of an earlier list follow
  it). P-0x0C = 1 while a list is built (both stay 1); Menu0's word P-0x14 = 1 while its skill list has the focus,
  0 on the action list (lags the screen by a moment). Circle backs out of a skill list; Triangle does nothing in
  battle. The skill list is two columns (Right/Left, then Up/Down). Cross on a greyed skill freezes the fight for
  good (no button answers). Against the Watcher Attack and the weapon crafts are greyed; Spirit Powers work
  (Idrial Loudwater Fury, Hadhod Flaming Fury), Berethor has Leadership (Company Might). The mod now says
  "недоступно" for greyed entries (menus.cpp readAction). goalwalk's battle rule: first usable action, the crafts of
  a greyed Attack's weapon skipped, an attacking skill first (hint "to attack"), Circle out of a list with nothing
  usable. god mode keeps AP full again (the AP write was not the cause of the freezes).
- The Watcher fight began three more times in PCSX2 (13:55, 14:02, 14:14, 14:17, 14:28, 14:32) from savestate 2 with
  the bot at MapBlink_WesMoria plus walktrig Trig_EndLevel_Travel; once (14:20) a hand-made try did not start it.
- Port test copy: TTA_CHEATS=win HYPOTHESIS breaks scripted story battles: Minas Tirith hung in state 2 right after
  "Aid Gandalf vs. Witch-king" started (14:30, third time at that spot). Relaunched 14:36 with TTA_CHEATS=hp,ap,kill
  (real battles, one-hit kills); the run then showed a new goal BlockingTroll.
- Player's emulator (2026-11-29 14:37, on the player's request to play the Watcher fight with sound): pcsx2\sstates\
  SLUS-21027 (EB198738).01.p2s = the dev savestate by the West Gate (party of 4, before the fight); F3 loads it.
- PITFALL (2026-11-29 15:20, player's report): the virtual ViGEm pad of the dev emulator reaches the player's whole
  computer. Steam has run since 2026-11-28 16:35 (steam.exe, steamwebhelper) and Steam Input's desktop layout turns
  any Xbox pad into mouse/keys outside games; the player's own PCSX2 also takes SDL-0 from the same pad. Dev host
  stopped at 15:20 (pad gone); emulator bot off until the player decides (close Steam / turn off Steam Input for
  Xbox pads during bot runs, or another input route for the dev copy). Player: Steam must stay (their tests); the
  extra presses stopped once the pad was gone (player confirmed). FIX 15:29: pcsx2_host now posts KEYS to the
  PCSX2 display window by default (largest visible child of its main window; US layout requested; bindings arrows,
  I/L/K/J, Return, Backspace, Q/E, 1/3, 2/4, W/A/S/D for the stick in 8 directions); the virtual pad only with
  PCSX2_HOST_INPUT=vigem. Proven: Down moved the battle cursor (Attack -> Sword Craft). Installed for the player
  (pcsx2\host\pcsx2_host.exe).
  16:05-16:10: posted keys stopped arriving (the window back on the Russian layout: K/L/I unknown to PCSX2; a quest
  banner held 4 minutes); the host now requests the US layout before every new press (proven: keys worked again).
- Start menu shown character (Use Item, Stats, Equip; L1 / R1 "Character"): actor pointer at 0x359514 (RAM diff of
  research\snaps\ui_rt, ui_idr, ui_ber2 2026-11-30: Berethor, Idrial, Berethor; the only word that followed).
- Battle target and turn (US, PCSX2 2026-11-30 17:34-18:17, RAM diffs research\snaps\cur_a/b/c, pt2/et and
  screenshots): 0x3a5b40 = how many characters the current action is aimed at, their actors from 0x3a5b44 (three orcs:
  the highlighted one each time; Idrial's heal: Berethor, then Idrial as highlighted; Company Might: 2, both).
  0x3a5ae4 (PAL TARGET_COUNT + 0xC00) is the CANDIDATE list (it turns with the cursor and lagged it): not the cursor.
  0x3a5bc0 = the one acting (Berethor while the player chose, the orc while it aimed at Berethor). Actor +0xAA0 =
  NPC record: class key at +0 ("isej_grunt_bow"), name key +0x10 ("npc_isejgrnt_nm"), short name key +0x20. In a
  battle the game state is 6 and the walking flag 0. An overkill dips health below 0 for a moment (1 -> -50 -> 0).
  "Missed!" shows in DRAW_TEXT 0x4179D0. Quest 1401 has index 0 and the state byte 0x3a6ce6 + 0 reads 1 in Eregion.
- Battle participants (US, proven 15:45 in the port and in PCSX2): table 0x3a5580, entries of 0x18 bytes, actor at +8
  (party and enemies mixed, the last fight stays after it); enemy type 0x0D at actor +0x88 (party 0x00630008),
  health +0x9C, max +0xD98. Test-only dev "kill 1" (game.cpp killMode) holds enemies at 1 health as the port's
  TTA_CHEATS=kill; goalwalk turns it on with GOALWALK_GOD=1. PCSX2: all five enemies read 1 at once.
- Random battles (port notes RECOMP_NOTES "random battles" + live PCSX2 2026-11-29 15:50): encounter manager 0x3a4f98;
  its zone list at +0x118 holds the active danger zone at list +0x18 (0x3a50c8 -> e.g. 0x996500, type 0x177a at +0x10,
  id +0x0C); the zone's countdown float +0x50 falls between +0x58/+0x5c (20 / 30 s) and draws a random battle at 0.
  Test-only dev "calm 1" (game.cpp calmMode) holds it at 999 (proven: 999 read in Moria while walking); both bots
  send it every round. Story fights come from their own triggers. HYPOTHESIS: a level can have more than one zone
  active at once (only the list's first is held). PROVEN 16:16: Moria holds 9 zone objects (ids 0x57d..0x5a5, limits
  20/30); a warg fight came with only the first held. calmTick now rescans RAM every 120 frames for every object with
  type 0x177a at +0x10 and limits 1..600 and holds each countdown at 999 (all nine read 999).
- Stat points (player 2026-11-29 16:30: levels raise nothing by themselves; points go into the Stats screen): Start,
  Cross on "Stats" (first command) opens it; rows Strength 0, Spirit 1, Const 2, Speed 3, Dexterity 4 (Dexterity:
  "% chance of striking"); Right adds a point, Cross asks "Commit Changes?", Cross = Yes; R1/L1 next/previous
  character; Start closes. PCSX2 party at level 18-19 had 40 points each unspent (Berethor Str 34 Dex 25). Spent
  16:33-16:36 by tools\statspend.py (Berethor Str 53 Speed 42 Dex 29, Idrial Spirit 60 Dex 39, Hadhod Dex 50).
  goalwalk now spends points every 20 minutes of free walking (Dexterity, Spirit, Strength, 20 presses each).
- Ending a fight: enemy health +0x9C set to 0 (dev test command "w32 ADDR VALUE", hex) ended a 25-minute Minas Tirith
  fight at once with its trophies, and the story went on (port test copy 17:19; two Morgul enemies held at 1 by the
  port's kill cheat had never been hit). goalwalk: a fight longer than 5 minutes gets its enemies set to 0.
  The port test copy closed by itself at 17:40 (no crash record, the log ends on a walk paused for a fight near
  the Witch-king marker); relaunched from research\port\states\mt_long2.state (17:18) at 17:43. It closed again at
  18:03:19 the same way (walk paused for a fight on the way to blinky_teleport2witch). Both closings came after the
  bots began sending "calm 1"; relaunched 18:10 with GOALWALK_CALM=0: it closed a third time at 18:34:30 the
  same way (walk paused at (-46.1, 159.0) on the way to the Witch-king), so calm is NOT the cause. HYPOTHESIS: the
  port exits on the story step that starts the Witch-king fight (a film or level part the recomp cannot run).
  Port bot left stopped (the emulator is the main target).
- East Moria quest codes (string table, PCSX2 17:58): 1402 Find Balin's War Axe, 1403 Kill the Nine Trolls of Moria,
  1404 Find the Dwarf Lord Statue, 1405 Find Dwarven Dragon Armor, 1406 Slay Goblin Spirit Wielder, 1407 Stop the
  Goblin Drummer, 1408 Kill the Goblin Chieftain, 1410 Find Lorien's Golden Helm, 1411 Reach the Bridge of
  Khazad-dum. PCSX2 at 17:58: 1402/1404/1406/1407 done; 1403, 1405, 1408 open; level 1043_..._E1C4. At the catwalk's
  north end (91.8, 85.6, -140.5) the hero could not move in any heading tried (north, NW, NE, west): the stop is
  real in the game too. West Moria 1203 Find Seven Dwarf Runes left open (side quest).

## Open questions
- Minimaps that do not fit yet (22 of 45):
  - West Moria mapmoria2-4 (best 50 %);
  - Eregion outpost, zone3, zone11, zone19-22;
  - East Moria catwalks, mausoleum02 (59 %);
  - Rohan's two-floor cave 55-58 (shapes down to y -24166: a nested sprite placement not read);
  - Helm's Deep hallwayarmory, nightkeep;
  - Osgiliath alleyways, beachhead, rooftop, sewers;
  - Minas Tirith throneroom, witchking; Pelennor 16-21, 21-26 (no trail inside yet).
  tools\minifit.py (free scale and offset search) overfits: do not use it. Next route: the port's 2D trace
  (TTA_2D_TRACE=2 prints each drawn strip's first and last screen point; the light road is rgba 8e946c in Moria,
  8fbc71 in Eregion) plus the hero position from --dump-ram gives the true shape-to-screen placement. The port test
  copy runs hidden from any state in research\port\states (one run from emoria_start: 120 frames, 1 s).
- East Moria: is the Mausoleum hall's NE passage (x 112-115, z -20.8..-22.9, north of the diagonal wall) walkable
  in game? The full-map flood does not pass it and the bot reached the east hall only through the Maus_Enc05 fight.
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
- Explorer bot tools\explore_port.py (test copy): stalled after a battle ("could not get back to free walking",
  2026-11-28 04:05): the result screens need another key or the mode test misreads them. Paused in favour of the
  collision meshes.
- Navmesh: the program has no navigation or path-finding names (strings searched 2026-10-30: only HideNavMenu, ShowNavMenu, iNavm, navigationmenu); enemies are not placed and battles are turn based, so HYPOTHESIS: the game has none.

- How the radar draws the walkable area: PARTLY SETTLED on the port (2026-11-28, see the Minimap fact): the road is
  an Apt vector shape. Open: where its full shape data sits, the world-to-map matrix, and whether the shape covers the
  whole region or only pieces near the hero. Settling test: a native hook on 0x2c9a08 / 0x218fb8 logging the road's
  vertices and the clip matrix while a pad script walks; fit them to the hero's world position.
- Navigation routes on the port, to weigh with the player (2026-11-28):
  - minimap road shapes -> a walk graph for every region without exploring (strongest if the shapes are complete);
  - Havok castRay from a hook on the game thread: walls and line of sight around the hero, an autowalk that sees
    obstacles (capture the game's own call first: camera or physics);
  - native analog stick through the port's pad input (exact direction, no key posting, no keyboard layout issue);
  - the game's TeleportActor 0x11a880 as the fallback, called on the game thread;
  - the PCSX2 route's map of walked places, baked by a headless bot (headless runs are faster than real time).

- Teleporting far ahead of the story (e.g. to the Moria gate marker 401 m away) may skip scripted events or break the story order: UNTESTED. Advice to the player until then: teleport to chests, save points and the current quest only.
- Map-baking bot: explore every chapter on the dev copy, using teleport to jump to frontier nodes and real walking for edges, battles handled (tools\travel.py). Not written yet.
- Whether Trig_*Teleport* places are usable exits, and where real area exits and doors are: the player's test of "Переход" entries will tell.
- Party outside battle before the first battle with Idrial: Delete says "Отряд не найден" until a battle filled the participant table.

- Where dialogue subtitles live (cutscenes are voiced; the Subtitles option exists): UNKNOWN. Tutorial tips are solved through DRAW_TEXT, the battle hint line and the target name live: UNKNOWN. Settling test: same snapshot-diff method; the hint line text is also an ASCII string in the Apt heap.
- Format of the "LRTC" .SCP/.SAS containers and where the text tables sit: UNKNOWN. Settling test: search the 756 MB GLOBSCEN.SAS for menu words; otherwise dump RAM once text is on screen.
- RetroAchievements code notes for this game: which disc they target and what they name. Settling test: the player (or an RA API key) opens the set's code notes.
- PINE has no button input. PROVEN for research: PostMessage WM_KEYDOWN/WM_KEYUP to PCSX2's render child window presses pad buttons through the keyboard bindings (tools\dev.py), with the US layout for letter keys.
- How to catch text without PPSSPP-style log-only breakpoints: polling RAM through EEmem, PCSX2 patches (pnach) that insert our own MIPS hook writing to a buffer, or the PCSX2 debugger for research only. To be settled in inject.

## Test log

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

## Research tools (Claude only)

- Test copy C:\Games\TheThirdAge\TLOTR_TTA_Recomp_Bozo\game_test: its own access\ (logs, dev.on), tta.exe copied
  (re-copy after each loader rebuild), SLUS_210.27 and disc.iso hard links, textures and meshes junctions. Run it with
  THIRDAGE_ACCESS_SILENT=1 THIRDAGE_ACCESS_DEVPORT=27151 (tdev.py reads the same variable), --pad-script pad_none.txt
  (hidden window, real-time pace), --load-state research\port\states\forest_14900.state, TTA_CHEATS=win (random
  battles end at once). Stop it by its path (game_test), never every tta.exe: the player's game may be running.
  port_mod\apply_patch.py --no-stage builds tta.exe without touching the game folder.

- Frida tools (test copy only): tools\fhook.py PID FUNC SECS (one guest function's arguments), fcount.py (call
  counts of several), fdump.py PID OUT (32 MB guest RAM in ~10 s), fwatch.py (not working), subparts.py (collision
  meshes in a dump), triggers.py (Trig_* handles), trace_walk.py (walk to a quest marker, sample the hero).
  Start the test copy with --frames 0 (else a pad-script run ends by itself near game frame 20000).
  Screenshots of the hidden test window: PS2X_SCREENSHOT_DIR=<folder> PS2X_SCREENSHOT_AT=<s>,<s>,... (seconds
  after start; F12's picture of the game only). storywalk.py NAME... walks quest markers in order like a player
  (Cross for battles, messages and results screens, Start for films, Triangle for a Start menu opened by mistake).
- Port route: tools\deploy.py (build access.dll with the port kit's g++, copy to game\access, --dev / --nodev),
  tools\tdev.py (dev server client), tools\gdec.py (Ghidra ThirdAgeAccess project), port_mod\apply_patch.py (loader
  into the port, rebuild). Test runs: game\tta.exe --headless (or a --pad-script run: hidden window) with
  THIRDAGE_ACCESS_SILENT=1, --load-state research\port\states\forest_14900.state, --card-dir research\port\cards*.
- tools\pcsx2_host\build.py builds pcsx2_host.exe and xinput1_3.dll (padshare.h = the shared pad, named
  Local\ThirdAgeAccessPad_<PCSX2 pid>); --dev / --player copy them (stop that emulator's host first, else copy by
  hand). Dev copy: python -I tools\dev.py start, dev.py load N, then tools\pcsx2_host\pcsx2_host.exe <dev
  pcsx2-qt.exe> <dev access> with THIRDAGE_ACCESS_SILENT=1 THIRDAGE_ACCESS_DEVPORT=27152. tools\regwalk.py SLOT
  [SECONDS] [--file STATE]: Delete-walk self-check answering Cross/Start (dev kill/god on); run with -X utf8.
- The PCSX2 tools below belong to the retired route.

- tools\pcsx2_dev: second PCSX2 2.8.2 copy, muted, own memory cards (unformatted), PINE slot 28012.
  Savestates: 1 language select (Português selected), 2 memory card dialog, 3 battle target choice, 4 battle action list, 5 title menu, 6 adventure mode with the first tutorial tip, 7 Start menu open in adventure mode, 8 free roam at the first spot of chapter 1 with the tips and the Epic Scene question closed.
- Savestates added on the dev copy: 9 orc ambush spot (free roam, party of two), 10 orc battle start (action list), 11 first save point gamesave01 at the Eregion outpost, 12 the memory-card save loaded at the outpost.
  The dev memory card now holds that save in slot 1.
  tools\itemdump.py SNAP P (menu object entries), walktest.py (scanner + autowalk + recorder, battles fought), explore.py MINUTES (bakes the map of walked places by walking to every point of interest).
  tools\textlog.py (logs DRAW_TEXT, target and message words while pressing keys), livetest.py (menu + battle readers + scanner + autowalk + the launcher's on_key against the dev copy), travel.py (goto with battles handled), keywalk.py, tipwalk.py.
- tools\posfind.py (walk and find moving floats), matscan.py (4x4 matrices near a point), ptrs.py (words pointing into a range), ents.py (entity pool from a snapshot), handles.py (trigger handles), goto.py (steer the dev hero to x z), scantest.py (the companion's Scanner against the dev copy).
- PINE serves one client: while the launcher runs on the dev copy, dev.py load/save time out; load slots with PCSX2's F2 (next slot) and F3 (load) instead.
- tools\goalwalk.py now also: story-trigger fallback (no live goal for a minute -> nearest untried door / quest / rider / warp / encounter trigger from the dev "triggers" list), skips a whole goal group within 150 m when a teleport is refused, GOALWALK_GOD=1 for PCSX2.
  tools\trigwalk.py NAME X Z walks to one trigger with retries.
  tools\guidefetch.py saved the 9 IGN walkthrough chapters to research\guide\*.txt.
- tools\dev.py (start, stop, key, shot, save, load), snap.py (32 MB RAM snapshot to research\snaps), walk.py (keys + snapshots), ndiff.py / cdiff.py (cells that follow an index), findstr.py, hexd.py, look.py, strip.py, menutest.py (MenuReader against the dev copy), dev_settings.json (launcher on the dev copy).
- research\snaps holds about 1.9 GB of snapshots; they can be deleted at any time.

## Game folder changes

- 2026-11-28 (port, C:\Games\TheThirdAge, outside the project): source\runtime\tta_access.cpp and
  tta_access_api.h added; tta_port.cpp and tta_main.cpp patched (lines marked "// ThirdAgeAccess");
  source\release_files.txt lists the two new files; game\tta.exe rebuilt with them (port_mod\apply_patch.py).
  game\access\ added: access.dll, prism.dll, third-party\prism\ (MPL-2.0), dev.on, loader.log, access.log,
  loaded\ (copies). Back to the plain port: delete game\access\ (the loader then does nothing); for a clean
  tta.exe, unzip the release over the folder and rebuild with the launcher.
- 2026-11-29 (player approved): pcsx2\inis\PCSX2.ini lost the line "ToggleSoftwareRendering = Keyboard/F9"
  (backup PCSX2.ini.before-f9); pcsx2\host\ (pcsx2_host.exe, ViGEmClient.dll) and pcsx2\access\ added; shortcut
  "Играть Третья эпоха (эмулятор).lnk" in the project folder and on the desktop.
- 2026-11-30 (player approved "всё одной пачкой"): pcsx2\xinput1_3.dll added (our XInput wrapper,
  tools\pcsx2_host\xinput_wrap.cpp); pcsx2\inis\PCSX2.ini: [InputSources] XInput = true and one XInput-0 line per
  Pad1 button and stick direction (tools\pcsx2_xinput_ini.py; backup PCSX2.ini.before-xinput); pcsx2\host\
  pcsx2_host.exe replaced (backup pcsx2_host.before-xinput.exe). Undo: delete pcsx2\xinput1_3.dll and run
  python -I tools\pcsx2_xinput_ini.py pcsx2\inis\PCSX2.ini --undo. Same change in the dev copy tools\pcsx2_dev.
- 2026-11-28: the project shortcut "Играть Третья эпоха.lnk" now starts the port (game\tta.exe --elf SLUS_210.27
  --iso disc.iso, working folder game\) instead of the PCSX2 companion.

- 2026-10-30 21:57 (player approved): pcsx2\memcards\Mcd001.ps2 replaced by the dev copy's card (formatted, slot 1 = save at gamesave01, "Eregion Elven Outpost, 0:11:31"); the blank card kept in research\blank_memcard\Mcd001.ps2. pcsx2\sstates\SLES-52801 (614F4CF4).01.p2s = dev savestate 8 (forest start, free roam after the Nazgul battle and the tips), loaded with F3.
- The ISO is only read. PCSX2 keeps settings, memory cards and savestates in pcsx2\ inside the project folder. Deleting the project folder removes everything the mod added; the supplied emulator in Desktop\soft\123\other\Playstation 2 was never changed.
