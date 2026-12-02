#!/bin/sh
# hdgo.sh NAME|goal [SECONDS] [LINES]: test only, dev emulator (27152). Dev "walktrig NAME" (or Delete with "goal");
# fights are ended by hdzero.py, messages and films by Cross (the walk goes on by itself after each), until the walk
# ends; prints the walk's lines.
export THIRDAGE_ACCESS_DEVPORT=27152
L=tools/pcsx2_dev/access/access.log
n0=$(wc -l < $L)
python -I tools/tdev.py "calm 1" "god 1" >/dev/null
if [ "$1" = "goal" ]; then python -I tools/tdev.py "key goal"; else python -I tools/tdev.py "walktrig $1"; fi
end=$(( $(date +%s) + ${2:-600} ))
while [ $(date +%s) -lt $end ]; do
  sleep 3
  m=$(python -I tools/tdev.py mode 2>/dev/null)
  if [ "$m" = "explore" ]; then
    last=$(tail -n +$((n0+1)) $L | grep "WALK end\|Цели на карте нет\|Сейчас недоступно" | tail -1)
    case "$last" in ""|*ауза*|*прервана*) ;; *) break;; esac
    continue
  fi
  if [ "$m" = "battle" ]; then python -I tools/hdzero.py 40 >/dev/null; elif [ "$m" = "menu" ]; then python -I tools/tdev.py "pad TRIANGLE 10" >/dev/null 2>&1; else python -I tools/tdev.py "pad CROSS 10" >/dev/null 2>&1; fi
done
tail -n +$((n0+1)) $L | grep "SPEAK\|WALK\|TELE\|BATTLE start" | grep -v "WALK at\|ran .* degrees\|урон\|Цель:\|Ход врага\|MENU\|interrupt=0 result=Not initialized text=[A-Z][a-z]*$" | cut -c1-200 | tail -${3:-20}
python -I tools/tdev.py mode state | cut -c1-110
