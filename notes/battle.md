# Battle reader and battle facts

Moved word for word from NOTEBOOK.md when it was split (2026-12-16). The summary and the index of notes are in NOTEBOOK.md.

  - 18:20 installed access.dll build 18:14:46 fb256193b6 (md5 92635875) with the battle reader (mod\src\battle.cpp:
    "Бой. <enemies with health>", "Цель: <name>, здоровье X из Y" for the player's choice of enemy or party member,
    "Ход врага: <enemy>, цель <names>", "<name>: урон N, осталось X из Y" / "повержен", "плюс N здоровья",
    "Промах") and the later-chapter quest filter (Delete no longer names 1401 in Eregion). Player's report
    2026-11-30 that led to it: the chosen enemy, the chosen party member for a heal or buff, and the damage were silent.
- PCSX2 fight froze for good (dev copy 08:32-08:42, picture research\pcsx2_now.png): the bot had pressed Cross into
  Sword Craft -> Guardian Strike (greyed, empty hint) and from then on no button answered, neither the ViGEm pad nor
  keys posted to the window, though frames and pad reads went on. god mode then wrote AP every frame: AP writes
  removed (HYPOTHESIS that they caused it). goalwalk in battle menus now: Menu1 (skill list) -> Triangle, Menu0 not
  on index 0 -> Up, else Cross (plain Attack only). GOALWALK_PINE=28012: PCSX2 savestate 2 every 8 minutes of free
  walking, loaded after 6 minutes without free walking. The run restarted from slot 1 (forest) at 08:43; it had
  reached: Outpost, Caravan, Caradhras (Elegost), Hunt Warg Packs done, the Elf Healing Altar goal.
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
- Party outside battle before the first battle with Idrial: Delete says "Отряд не найден" until a battle filled the participant table.

- Helm's Deep siege (2026-12-03, moved from WHERE WE STOPPED): DONE, proven on dev slot 12 (01:18-01:21): guests (type 0x0D with a guest name key: legolas, gimli, aragorn,
  gandalf, faramir, eowyn, eomer, theoden, treebeard, haldir) count as allies: "Бой. Uruk-hai Berserker 1 ... С вами
  сражается Legolas", Legolas's turn says his name, not "Ход врага"; ladders met under the cursor are followed
  ("BATTLE extra", "Uruk-hai Ladder: урон 175, разрушена"); a question with answers is always spoken, even again
  within 5 minutes, and its cursor's answer with it ("MENU popup again"); Gamling's question + "Yes" spoken.
