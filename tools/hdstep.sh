#!/bin/sh
# hdstep.sh: one "Delete" step on the dev emulator (27152): walk to the game's goal, answer messages, print the walk.
export THIRDAGE_ACCESS_DEVPORT=27152
L=tools/pcsx2_dev/access/access.log
n0=$(wc -l < $L)
python -I tools/tdev.py "key goal" >/dev/null
for i in $(seq 1 ${1:-30}); do
  sleep 4
  m=$(python -I tools/tdev.py mode)
  [ "$m" = "message" ] && python -I tools/tdev.py "pad CROSS 6" >/dev/null
  [ "$m" = "film" ] && python -I tools/tdev.py "pad CROSS 6" >/dev/null
  last=$(grep "WALK end\|Цели на карте нет\|Игра сейчас не показывает" $L | tail -1)
  if [ -n "$(tail -n +$((n0+1)) $L | grep 'WALK end')" ]; then last=$(tail -n +$((n0+1)) $L | grep "WALK end" | tail -1); case "$last" in *ауза*|*прервана*) ;; *) break;; esac; fi
done
tail -n +$((n0+1)) $L | grep "SPEAK\|WALK\|TELE" | grep -v "WALK at\|ran .* degrees" | cut -c1-230 | tail -${2:-16}
python -I tools/tdev.py state | cut -c40-100
