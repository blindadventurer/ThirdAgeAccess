# Menus, messages, results screens and the Start menu

Moved word for word from NOTEBOOK.md when it was split (2026-12-16). The summary and the index of notes are in NOTEBOOK.md.

  - 20:57 installed access.dll build 20:55:23 0c3beeaf9b (md5 61fb209f): the Start menu's shown character spoken
    on L1 / R1 ("Idrial, здоровье 201 из 201"; actor at 0x359514, see Proven facts). Use Item (dev 20:52): the item
    list is read ("Kingsfoil, Restores some Health."); Cross on an item opens a SILENT confirm box "Use Item:
    Kingsfoil" where only Cross answered (Circle, R1, arrows did nothing); Cross applies the item to the shown
    character, so the target is chosen with L1 / R1 BEFORE Cross. Open: speak the confirm box.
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
- "Experience Earned" results screen reads as free walking (test copy 08:58-09:06, picture
  research\port\states\snow_cave.state): state 5, walking flag 1, gameMode "explore"; the stick did nothing, the
  walker sat at "loaded edge" with 0 m moved. Cross x3 closed it. goalwalk: two results in a row at the same spot ->
  Cross x3. PROVEN 09:29 (dumps research\port\exp_on.bin / exp_off.bin): the iExp menu object 0x3b0a74 holds its
  line array at +0x24 (0x583d40) and the line count at +0x2c (6) only while the screen shows, 0 after Cross.
  nav.cpp gameMode: state 5 with +0x24 != 0 -> "message" (the walker pauses, the bot presses Cross).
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
- Start menu shown character (Use Item, Stats, Equip; L1 / R1 "Character"): actor pointer at 0x359514 (RAM diff of
  research\snaps\ui_rt, ui_idr, ui_ber2 2026-11-30: Berethor, Idrial, Berethor; the only word that followed).
- Stat points (player 2026-11-29 16:30: levels raise nothing by themselves; points go into the Stats screen): Start,
  Cross on "Stats" (first command) opens it; rows Strength 0, Spirit 1, Const 2, Speed 3, Dexterity 4 (Dexterity:
  "% chance of striking"); Right adds a point, Cross asks "Commit Changes?", Cross = Yes; R1/L1 next/previous
  character; Start closes. PCSX2 party at level 18-19 had 40 points each unspent (Berethor Str 34 Dex 25). Spent
  16:33-16:36 by tools\statspend.py (Berethor Str 53 Speed 42 Dex 29, Idrial Spirit 60 Dex 39, Hadhod Dex 50).
  goalwalk now spends points every 20 minutes of free walking (Dexterity, Spirit, Strength, 20 presses each).
