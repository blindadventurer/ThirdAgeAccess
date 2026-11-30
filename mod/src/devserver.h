// The dev server: 127.0.0.1:27150, one text command per line, one reply line per command (tools\tdev.py).
// The socket thread only queues; commands run on the game thread (devRunQueued from access_frame). On only while
// access\dev.on exists.
#pragma once

namespace acc
{
    void devStart();
    void devStop();
    void devRunQueued();
}
