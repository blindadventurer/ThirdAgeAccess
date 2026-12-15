# Facts of the first PCSX2 route on the PAL disc SLES-52801 (2026-10-30; data layouts carry over, addresses not)

Moved word for word from NOTEBOOK.md when it was split (2026-12-16). The summary and the index of notes are in NOTEBOOK.md.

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
- Testing keys with keybd_event after an Alt tap (to bring the window forward): the hook still sees Alt down for the next key and ignores it; and stealing the focus from PCSX2 opened its pause menu, where a Cross/Enter toggled the frame limiter (turbo 200 % on the dev copy). Dev-harness artefacts, not mod behaviour.
- PCSX2 dev copy speed shows 200 % since that pause-menu accident (dev copy only).
- Format of the "LRTC" .SCP/.SAS containers and where the text tables sit: UNKNOWN. Settling test: search the 756 MB GLOBSCEN.SAS for menu words; otherwise dump RAM once text is on screen.
- PINE has no button input. PROVEN for research: PostMessage WM_KEYDOWN/WM_KEYUP to PCSX2's render child window presses pad buttons through the keyboard bindings (tools\dev.py), with the US layout for letter keys.
- How to catch text without PPSSPP-style log-only breakpoints: polling RAM through EEmem, PCSX2 patches (pnach) that insert our own MIPS hook writing to a buffer, or the PCSX2 debugger for research only. To be settled in inject.
