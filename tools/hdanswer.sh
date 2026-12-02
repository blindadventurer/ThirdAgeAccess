#!/bin/sh
# hdanswer.sh [N]: press Cross while the dev game (27152) is not in free walking, up to N times; print what was said.
export THIRDAGE_ACCESS_DEVPORT=27152
L=tools/pcsx2_dev/access/access.log
n0=$(wc -l < $L)
for i in $(seq 1 ${1:-12}); do
  m=$(python -I tools/tdev.py mode)
  [ "$m" = "explore" ] && break
  if [ "$m" = "menu" ]; then python -I tools/tdev.py "pad START 6" >/dev/null; else python -I tools/tdev.py "pad CROSS 6" >/dev/null; fi
  sleep 3
done
tail -n +$((n0+1)) $L | grep "SPEAK" | cut -c1-230 | sed 's/SPEAK interrupt=. result=[A-Za-z ]* text=//'
python -I tools/tdev.py mode
