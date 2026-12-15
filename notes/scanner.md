# Scanner, quests and the game's current goal

Moved word for word from NOTEBOOK.md when it was split (2026-12-16). The summary and the index of notes are in NOTEBOOK.md.

  - 22:40 installed access.dll build 22:24:01 d6f98fc901 (md5 c2d13948): the scanner names *SavePoint objects as
    save points (Minas Tirith's Courtyard_SavePoint and 7 more were "Контейнер").
  - Scanner: nearest first by 3D distance (opened containers last), "Сундук, 38 метров, сзади справа, 1 из 82",
    "выше"/"ниже" past 3 m; quest markers named from the string table ("Метка задания: Reclaim Elrond's Map").
  - West Moria names: quest places *_Blink* (MidQuest_Blink1/2, PitQuest_Blink1, BookQuest_Blink1,
    DwarfVaultBlinky), save points *_gamesave (Entrance_, Mine_, Necro_, BalPit_, Dwarrow_, MidMoria_, Throne_),
    7 DwarfRune_A1..A7 chests (quest "Find Seven Dwarf Runes"), SecretDoor_A (type 6); Spare_* parked duplicates.
    The scanner now names them ("Руна гномов", "Метка задания: Mid Quest Blink2", "Тайная дверь", save points by
    "gamesave" anywhere in the name). State research\port\states\moria_start.state.
  - The game's own current goal: the minimap (HUD 0x1e7500 -> 0x1e7450) walks the entity pool from 0x3bad18 by
    +0x70 and draws objects with flag 0x80000 in +0x98 (position +0x50), the five nearest: the orange dot. The
    scanner now says "Текущая цель, ..." for them and lists them first in "Задания" (proven: MapBlink_ElfAlt was
    flagged once "Find an Elf Healing Altar" started; none flagged during "Hunt all Warg Packs").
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
- Scanner "Пока недоступно" (player's design 2026-11-29 23:10: hide what the game does not let him reach yet):
  a sixth category; the other categories show only places available now. Reasons: "открыт" (chest +0x174 == 0),
  "выполнено" / "сейчас не цель" (quest places without the game's goal flag 0x80000), "пути пока нет" (collReach:
  one flood from the hero over RAM + level-file ground within 200 m + teleport links, planner rules; 59 places in
  97 ms in Rohan, refreshed every 5 s / 10 m / mesh change). Places past 200 m say "путь не проверен". Learned
  zone links are appended to access\maps\<level>.links ("learned" lines, collLearnLink). Eregion links: 7 (paired
  doors Trig_Teleport_A_to_B -> B_to_A, IGC02b -> PIW_Outpost; tools\levellinks.py over research\port\ram_15000.bin);
  Eregion from the player start on foot + those links: 131 of 193 places (the Trig_*OutTeleport doors' far ends are
  not in the files: learned in play). Deployed to pcsx2\access 23:22 (build 23:21:21).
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
