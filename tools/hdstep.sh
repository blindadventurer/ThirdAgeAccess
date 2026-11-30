#!/bin/sh
# hdstep.sh: one "Delete" step on the dev emulator (27152): walk to the game's goal, answer messages, print the walk.
export THIRDAGE_ACCESS_DEVPORT=27152
L=tools/pcsx2_dev/access/access.log
start=$(date +%H:%M:%S)
python -I tools/tdev.py "key goal" >/dev/null
for i in $(seq 1 ${1:-30}); do
  sleep 4
  m=$(python -I tools/tdev.py mode)
  [ "$m" = "message" ] && python -I tools/tdev.py "pad CROSS 6" >/dev/null
  [ "$m" = "film" ] && python -I tools/tdev.py "pad CROSS 6" >/dev/null
  last=$(grep "WALK end\|Цели на карте нет\|Игра сейчас не показывает" $L | tail -1)
  t=$(echo "$last" | cut -c1-8)
  if [ "$t" \> "$start" ]; then case "$last" in *ауза*|*прервана*) ;; *) break;; esac; fi
done
awk -v s="$start" 'substr($0,1,8) >= s' $L | grep "SPEAK\|WALK\|TELE" | grep -v "WALK at\|ran .* degrees" | cut -c1-230 | tail -${2:-16}
python -I tools/tdev.py state | cut -c40-100
