// The one speech service: every spoken line goes through speak(); only speech.cpp calls Prism.
#pragma once

#include <string>

namespace acc
{
    bool speechStart();   // loads prism.dll from the access folder, starts the speech thread
    void speechStop();    // stops the thread (Prism itself stays loaded: see speech.cpp)
    // UTF-8 text. interrupt: true when it replaces what is being said (a move to another item), false when it follows.
    void speak(const std::string &text, bool interrupt = true);
}
