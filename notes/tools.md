# Research tools and bots (Claude only)

Moved word for word from NOTEBOOK.md when it was split (2026-12-16). The summary and the index of notes are in NOTEBOOK.md.

  Dev emulator slots: 12 = Gamling's "Deeping Wall" question, 13 = night keep after the Gimli fights. Test helpers:
  tools\hdwalk.sh NAME, hdanswer.sh, hdstep.sh, hdkill.py SECONDS (Cross held 10 frames: 6 did not leave the
  Experience Earned screen), hdfight.sh, hdgo.sh NAME (walk with kill mode, Cross through fights).
  PCSX2 turbo (player's tip 2026-12-03): Tab = ToggleTurbo, x2 (TurboScalar 2) in both copies; dev.py key tab.
- A dev hot reload of access.dll resets godMode / killMode / calmMode: re-send god 1, kill 1, calm 1 after every
  reload (the party lost a 12-minute fight at 19:35 because of this, the game went to the title screen).
- Stopping a background bot: TaskStop ends the shell, NOT the python child (2026-11-29 07:10: six goalwalk.py ran at
  once, two per game, fighting over the walker). Stop bots by PID (Get-CimInstance Win32_Process, CommandLine
  *goalwalk*) and check that only the wanted ones remain.
- PCSX2 battles are real (no TTA_CHEATS): the emulator bot lost the Elf Caravan fight 07:02 and the game restarted
  the chapter from its start (party 1). Test-only dev command "god 1" (game.cpp godMode) keeps every party member's
  health +0x9C at max +0xD98 and AP u16 +0xA5E at max +0xD9C through guestWrite (host write_mem in PCSX2);
  goalwalk sends it every round when GOALWALK_GOD=1. Never on in the player's builds (dev server only).
- Two bots, one dump file (found 10:44): goalwalk.py wrote its RAM dump to %TEMP%\tta_goalwalk.bin for both games,
  so each bot now and then read the other game's goals (the PCSX2 bot walked at Helm's Deep markers). Since then
  tta_goalwalk_<devport>.bin. Earlier odd goal picks of both bots (07:00-10:44) may come from this.
- Port test copy: TTA_CHEATS=win HYPOTHESIS breaks scripted story battles: Minas Tirith hung in state 2 right after
  "Aid Gandalf vs. Witch-king" started (14:30, third time at that spot). Relaunched 14:36 with TTA_CHEATS=hp,ap,kill
  (real battles, one-hit kills); the run then showed a new goal BlockingTroll.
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
- Explorer bot tools\explore_port.py (test copy): stalled after a battle ("could not get back to free walking",
  2026-11-28 04:05): the result screens need another key or the mode test misreads them. Paused in favour of the
  collision meshes.
- Map-baking bot: explore every chapter on the dev copy, using teleport to jump to frontier nodes and real walking for edges, battles handled (tools\travel.py). Not written yet.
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
