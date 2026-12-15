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
- Game shape (player, from memory, 2026-10-30): no puzzles and no jumping (jump does not exist). The game is battles, collecting loot and items (including unlockable movie scenes), and walking from point A to point B. So the needs are menus, battle, scanner and autowalk; no platforming aid.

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
- Release and installer: GitHub repository with release v0.1.0 (pre-release) and setup.exe, 2026-12-03
  (Claude's install test passed; the dialogs with NVDA and another computer not tested yet): notes/release.md.

- 2026-11-30 23:35: LIVE TESTS from now on (player's decision 2026-11-30, see Decisions).
  - GIT since 2026-11-30 23:40 (player's request); remote GitHub origin since 2026-12-03 (see GITHUB above): code,
    tools, mod\maps, this notebook; research\guide stays local only. .gitignore leaves out the emulator copies pcsx2\ and tools\pcsx2_dev\, downloads,
    research dumps, binaries, logs, .venv, the player's *.walked.json). Commit after each working change.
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
- Scanner, quest goals and Delete "where to go now": in the player's live tests; notes/scanner.md.
- Autowalk and the collision planner (floors, full level maps, teleport links, long routes): in the player's live
  tests; notes/walk.md, minimaps notes/minimap.md.
- Battle reader: in the player's live tests; notes/battle.md. Menus and the Start menu: notes/menus.md.
- Story progress per chapter (Claude's runs, chapter-start saves, quest codes): notes/chapters.md.
- PCSX2 route (the player plays in the emulator since 2026-11-30: host, XInput pad, shortcut): notes/pcsx2.md.

## Notes files

Read the notes file of a feature before working on it; search all of notes/ before calling something unknown.

- notes/engine.md: the port's engine and game memory: game states and gameMode, party and hero slot, camera, string
  table and lookup, triggers and level script messages, level pack files (coll, Cnam, Cact, LuaS), port build
  pitfalls, Frida on the port, calling game functions safely (request_call).
- notes/walk.md: autowalk and the collision planner: walker history, wall model, floors per cell, zones and zone
  links, full level maps, teleport links, long routes, step limit, walked-trail fallback, teleport and lift, the
  Havok world, open navigation questions.
- notes/minimap.md: the game's minimaps (HUD record, Apt shapes, placement, which maps fit) and the radar research.
- notes/scanner.md: scanner categories and names, "Пока недоступно" and "Сюжет", quest table and states, the
  game's current goal flag, Delete "where to go now".
- notes/chapters.md: story progress chapter by chapter (Eregion, Moria, Rohan, Helm's Deep, Osgiliath, Minas
  Tirith, Pelennor), walkthrough orders, chapter-start saves, quest codes, story gates.
- notes/battle.md: the battle reader, participants, targets and turns, battle menus and greyed skills, the Watcher
  fight, random battles.
- notes/menus.md: menu objects of the US build, messages, Treasure and Experience screens, the Start menu (tour,
  shown character, open flag), stat points.
- notes/pcsx2.md: the PCSX2 route: host, virtual pad and XInput wrapper, the player's emulator copy and shortcut,
  keyboard layout and key-posting pitfalls, the ViGEm pad that reached Steam.
- notes/pal-route.md: facts of the first PCSX2 route on the PAL disc (menus, world and positions, injection
  self-test, ISO and ELF) and its open questions.
- notes/release.md: the GitHub repository, releases and the installer (setup.exe), how to make the next release.
- notes/resources.md: the port, PCSX2, accessibility search, the sibling PS2 mod, game data leads.
- notes/tools.md: Claude's research tools and bots: test copy, Frida tools, deploy, dev copies and savestates,
  goalwalk / regwalk and their pitfalls, dev god / kill / calm.
- notes/test-log.md: one line per in-game test.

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

## Pitfalls

What went wrong and how to avoid it.

- 2026-11-28 22:5x: Frida hooks on the Apt functions 0x2d5970 and 0x2d51f8 (three sessions ended with os._exit)
  killed the test copy silently a minute later. Frida probes stay on rarely called functions, one session at a
  time; prefer the dev server's dumpram and the F5 picture (tools\f5save.py: slot0.png is the screen).
- 2026-11-28: a build deployed straight into the player's running game (hot reload) froze it on their first
  PageDown. Rule since: tools\deploy.py --test first (Claude's copy game_test\, dev port 27151), the player's game
  only after the test copy proved the change.

- Port keys differ from PCSX2's (see Game): the mod's old F12 is the port's screenshot key.
- A key action that takes seconds blocks every key after it (one worker thread): long work (autowalk, teleport) runs in a thread of its own (play-4: camera turn held the queue 12 s).
- Insert and Caps Lock are NVDA's modifier keys: a low-level hook that swallows Insert breaks every NVDA+key command while PCSX2 has the focus. The mod takes PageDown, PageUp, Home, End, Delete, F12 only.

## Open questions
- Teleporting far ahead of the story (e.g. to the Moria gate marker 401 m away) may skip scripted events or break the story order: UNTESTED. Advice to the player until then: teleport to chests, save points and the current quest only.
- Where dialogue subtitles live (cutscenes are voiced; the Subtitles option exists): UNKNOWN. Tutorial tips are solved through DRAW_TEXT, the battle hint line and the target name live: UNKNOWN. Settling test: same snapshot-diff method; the hint line text is also an ASCII string in the Apt heap.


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
