#!/bin/sh
# linkwatch.sh: every 3 minutes, the teleport links of the level the dev bot is in (tools/levellinks.py over the bot's
# RAM dump) into mod/maps and both emulator copies' access/maps (the mod reads them at the next level change).
cd /c/Users/igory/Documents/ThirdAgePs2Access || exit 1
D=$(python -I -c "import tempfile,os;print(os.path.join(tempfile.gettempdir(),'tta_goalwalk_27152.bin'))")
while true; do
  sleep 180
  [ -f "$D" ] || continue
  python -I tools/levellinks.py "$D" 2>/dev/null | head -n 1
  cp mod/maps/*.links tools/pcsx2_dev/access/maps/ 2>/dev/null
  cp mod/maps/*.links pcsx2/access/maps/ 2>/dev/null
  # the minimap masks, checked against the bot's walked trails (tools/minimask.py keeps a map only when they fit)
  python -I tools/minimask.py > research/port/minimask.out 2>&1
  cp mod/maps/*.mini tools/pcsx2_dev/access/maps/ 2>/dev/null
  cp mod/maps/*.mini pcsx2/access/maps/ 2>/dev/null
done
