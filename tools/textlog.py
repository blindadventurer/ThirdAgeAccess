"""textlog.py KEY|waitN ...: press keys on the dev copy while logging every change of the draw-text
buffer (0x00416DD0, UTF-16), the battle target pointer and the message kind."""
import snap, dev, time, threading, sys
ee = snap.ee(); last = None; t0 = time.time(); log = []
def poll(stop):
    global last
    while not stop[0]:
        raw = ee.read(0x00416DD0, 0x200)
        end = next((i for i in range(0, len(raw) - 1, 2) if raw[i:i + 2] == b"\0\0"), len(raw))
        s = raw[:end].decode("utf-16-le", "replace")
        k = (s, ee.read32(0x003A4F40), ee.read32(0x003A4F44), ee.read32(0x003B2B88))
        if k != last:
            last = k; log.append("%5.2f flag=%d tgt=%08x kind=%d %r" % ((time.time() - t0,) + k[1:] + (s[:70],)))
        time.sleep(0.005)
stop = [False]; th = threading.Thread(target=poll, args=(stop,)); th.start()
for k in sys.argv[1:]:
    if k.startswith("wait"): time.sleep(float(k[4:]))
    else: dev.key(k)
stop[0] = True; th.join()
print("\n".join(log))
