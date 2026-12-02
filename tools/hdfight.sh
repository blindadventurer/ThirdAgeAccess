#!/bin/sh
# hdfight.sh [SECONDS]: test only, dev emulator (27152). Ends the current fight with hdkill.py and stops as soon as
# the hero walks freely again; prints the fight's lines.
export THIRDAGE_ACCESS_DEVPORT=27152
L=tools/pcsx2_dev/access/access.log
n0=$(wc -l < $L)
end=$(( $(date +%s) + ${1:-240} ))
while [ $(date +%s) -lt $end ]; do
  [ "$(python -I tools/tdev.py mode)" = "explore" ] && break
  python -I tools/hdkill.py 20 >/dev/null
done
tail -n +$((n0+1)) $L | grep "BATTLE start\|BATTLE new\|MESSAGE \|QUEST" | cut -c1-200 | tail -12
python -I tools/tdev.py mode state | cut -c1-100
