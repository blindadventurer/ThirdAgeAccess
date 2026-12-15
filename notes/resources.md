# Resources

Moved word for word from NOTEBOOK.md when it was split (2026-12-16). The summary and the index of notes are in NOTEBOOK.md.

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
- RetroAchievements code notes for this game: which disc they target and what they name. Settling test: the player (or an RA API key) opens the set's code notes.
