#!/usr/bin/env bash
# Starts the game like the player's shortcut, with the port's audio statistics (TTA_AUDIO_STATS=1: one [audio] line
# a second with the queue level and the underruns, the gaps that sound as crackles) written to research\port\audio_*.log.
# Usage: tools/play_audio_diag.sh NAME [LATENCY_MS]   (LATENCY_MS sets TTA_AUDIO_LATENCY_MS, the port's default is 64)
cd /c/Games/TheThirdAge/TLOTR_TTA_Recomp_Bozo/game || exit 1
out="/c/Users/igory/Documents/ThirdAgePs2Access/research/port/audio_$1.log"
export TTA_AUDIO_STATS=1
if [ -n "$2" ]; then
  export TTA_AUDIO_LATENCY_MS="$2"
  export TTA_AUDIO_MAX_QUEUE_MS=$(( $2 * 5 / 2 ))
fi
./tta.exe --elf SLUS_210.27 --iso disc.iso > "$out" 2>&1
echo "EXIT $? log $out"
