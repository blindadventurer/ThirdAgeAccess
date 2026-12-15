# The PCSX2 route (the player's emulator: host, XInput pad, shortcut, keys)

Moved word for word from NOTEBOOK.md when it was split (2026-12-16). The summary and the index of notes are in NOTEBOOK.md.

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
- Keyboard layout: PCSX2 binds letter keys by the character they type (Qt key). With the Russian layout (0x0419) the K, L, I, J keys never pressed Cross, Circle, Triangle, Square while arrows worked (dev test 2026-10-30, GetKeyboardLayout 04190419). WM_INPUTLANGCHANGEREQUEST with layout 00000409 to the PCSX2 windows fixed it at once; the companion sends it at start, tools\dev.py before every key.
- Lost key presses also happen when keys are sent during a menu's fade-in (title menu at 100 % speed): check each research step with a screenshot (tools\look.py).
- dev.py's key presses need the dev window to exist; after `dev.py stop` the pid file is gone.

- Fast boot: PINE reports the disc ID and "running" before the game's program is in RAM; the entry point read 0 once (01:48:36, build inject-1 said "not the right game"). The probe now waits up to 60 s for the boot code.
- Ending PCSX2 with terminate (self-tests) gives exit code 1 and writes nothing back to PCSX2.ini; a normal close saves the ini (PINE and other settings stay, PCSX2 keeps unknown values).
- A first PCSX2 run without PCSX2.ini writes defaults with SetupWizardIncomplete = true and opens the setup wizard: never delete PCSX2.ini; PCSX2.ini.default is the untouched default copy.
- The supplied emulator folder's "Read Me Instructions.txt" points to third-party ROM download sites; ignore it, it is not project documentation.
- dev.py shot needs tools\dev.pid; for a PCSX2 started by pcsx2_host --launch call dev.shot(path, pid).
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
