# GitHub repository, release and installer

Moved word for word from NOTEBOOK.md when it was split (2026-12-16). The summary and the index of notes are in NOTEBOOK.md.

- GITHUB (2026-12-03 03:40, player's choices: public repository + release, history signed with the GitHub address,
  notebook and CLAUDE.md published as in the Dragon Age projects): https://github.com/blindadventurer/ThirdAgeAccess
  (branch main; local master renamed), release v0.1.0 (pre-release) with ThirdAgeAccess-0.1.0.zip and
  ThirdAgeAccess-Setup-0.1.0.exe. Before the push: every commit re-signed blindadventurer
  <301905384+blindadventurer@users.noreply.github.com> (git filter-branch; tree checked identical; local git config
  set to it), research\guide (IGN walkthrough text, third-party copyright) removed from all history and ignored
  (kept locally only). README.md = the GitHub page (Russian, then English).
  - Shipped trails: tools\bakemaps.py merges mod\maps\<level>.json with the player's and the dev copy's
    *.walked.json the way navmap.cpp load() does (nodes within 0.3 m are one, edges joined, edges > 4 m dropped):
    8 levels now (Helm's Deep, Minas Tirith, Osgiliath new; Eregion 4289 nodes with the player's walks). Proven:
    the dev game loaded the merged Minas Tirith map "388 nodes (baked, walked)". Run it before each release.
  - Next releases: make_release.ps1 -Version X (and MOD_VERSION in installer\setup.cpp), then
    gh release create vX release\ThirdAgeAccess-X.zip release\ThirdAgeAccess-Setup-X.exe.
- LOG COLLECTION, release 0.1.1 (2026-12-22, player's request "добавь в установщик возможность сбора логов"):
  - setup.cpp CollectLogs: menu "already installed" -> No -> Yes, or the shortcut "Собрать журналы мода" in the install
    folder (ThirdAgeAccess-setup.exe /logs). Writes ThirdAgeAccess-logs-<date>_<time>.zip to the desktop (else the
    install folder): access\*.log, pcsx2\logs\*.txt, pcsx2\*crash*.txt, PCSX2.ini without [Achievements] and
    without lines holding token / password / username / secret / login, setup.log, info.txt (versions, Windows, screen
    reader, disc check, BIOS regions, file list). Own zip writer, no compression; a log over 8 MB keeps its first 1 MB
    and last 7 MB. Bug savestates (Ctrl+Delete, 16 MB each) only when the player answers Yes, the newest 2.
    HideUser: what follows \Users\ and any folder named as the user becomes USER. Works while the game runs.
  - access.dll keeps the logs of the last four starts: access.log, access.1.log (latest before) .. access.3.log.
  - ThirdAgeAccess-setup.log is appended (cut to 256 KB), so a later run does not wipe the install record. Removal
    from the menu now asks for confirmation. New switches: /logs, /out:<folder>.
  - PROVEN 2026-12-22 (Claude, scratch folder, programs started on a hidden Windows desktop with CreateDesktopW and
    lpDesktop, message boxes answered with WM_COMMAND; nothing reaches the player's screen or NVDA; a box with only OK
    answers to id 2, not 1): 0.1.0 -> 0.1.1 update with a memory card kept; logs before the first play, with a log open
    for writing, with savestates Yes / No / Cancel; zip valid, no user name, no planted tokens; two silent PCSX2 starts
    of 12 s (game reached the memory card check, access.1.log = the first start's log); logs while the game runs;
    removal: game running, refused, done with the saves kept. PCSX2 draws and runs on a hidden desktop: usable for
    other background tests.
  - NOT tested: by ear with NVDA, the pickers, the real desktop shortcut and registry entries, another computer.
- INSTALLER (2026-12-03 03:20, player's request: people with their own PCSX2 + BIOS + US image play the whole
  game; player's choices: a separate PCSX2 copy, installer now, the same kind as the Dragon Age projects):
  installer\setup.cpp (from DragonAgeOriginsAccess\installer\setup.cpp: one exe, every file a resource, only
  message boxes and the standard folder / file pickers), installer\make_release.ps1 -Version X (builds the mod,
  stages release\stage\root from downloads\pcsx2-v2.8.2-windows-x64-Qt.7z without updater.exe and with only
  ru/en translations + portable.txt + pcsx2\inis\PCSX2.ini without window places, BIOS name and the Insert
  hotkey + our xinput1_3.dll, host\pcsx2_host.exe, access\ (no dev.on), mod\maps without walked trails,
  README.txt, LICENSE (MIT, as the Dragon Age projects), licences\), compiles with VS Build Tools 18 (vcvars32),
  packs release\ThirdAgeAccess-<X>.zip). 0.1.0: setup 92.8 MB, zip 35.8 MB. Never shipped: BIOS (Sony),
  disc image, memory cards, savestates. README section "ГДЕ НАЙТИ BIOS" (player's request 2026-12-03: users find
  their BIOS themselves): file look, usual folders, any region works (player plays on PAL SCPH-70004), the
  picker takes the PCSX2 folder too, own console dump as the lawful way; the no-BIOS message box says the same.
  - setup.exe: install folder (default C:\Games\ThirdAgeAccess, else a folder picker), VC++ 2015-2022 x64 check
    (PCSX2 needs MSVCP140), the player's BIOS (Documents\PCSX2\bios, the installed PCSX2's folder, usual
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
