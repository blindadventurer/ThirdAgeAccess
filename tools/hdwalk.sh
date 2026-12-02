#!/bin/sh
# hdwalk.sh NAME [STEPS] [LINES]: dev "walktrig NAME" on the dev emulator (27152), answer messages and films with
# Cross, print the walk's lines. Like hdstep.sh, which walks to the game's own goal (Delete).
export THIRDAGE_ACCESS_DEVPORT=27152
L=tools/pcsx2_dev/access/access.log
n0=$(wc -l < $L)
python -I tools/tdev.py "walktrig $1"
for i in $(seq 1 ${2:-30}); do
  sleep 4
  m=$(python -I tools/tdev.py mode)
  [ "$m" = "message" ] && python -I tools/tdev.py "pad CROSS 6" >/dev/null
  [ "$m" = "film" ] && python -I tools/tdev.py "pad CROSS 6" >/dev/null
  last=$(grep "WALK end" $L | tail -1)
  if [ -n "$(tail -n +$((n0+1)) $L | grep 'WALK end')" ]; then last=$(tail -n +$((n0+1)) $L | grep "WALK end" | tail -1); case "$last" in *ауза*|*прервана*) ;; *) break;; esac; fi
done
tail -n +$((n0+1)) $L | grep "SPEAK\|WALK\|TELE\|MESSAGE\|MENU" | grep -v "WALK at\|WALK blocked\|ran .* degrees" | cut -c1-200 | tail -${3:-16}
python -I tools/tdev.py mode state | cut -c1-110
