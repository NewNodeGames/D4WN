/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
#pragma once
#include <tracktion_engine/tracktion_engine.h>
#include <juce_opengl/juce_opengl.h>

using namespace juce;
using namespace std::literals;
namespace te = tracktion;

/* the transport keys reach D4WN even while a plugin window is in front (set by MainView) */
inline std::function<bool (const juce::KeyPress&)>& hostKeys() { static std::function<bool (const juce::KeyPress&)> f; return f; }

/* D4WN's own folder: settings, autosaves, samples, the default place for songs.
   Mac: in Music - Documents is a protected folder there, and every access would ask the user again and again.
   Android: the app-private folder - the shared Documents/Music need storage permissions an app
   never gets on modern Android (scoped storage), and losing autosaves to that would be worse. */
inline juce::File d4wnHome()
{
   #if JUCE_MAC
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("D4WN");
   #elif JUCE_ANDROID
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("D4WN");
   #else
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("D4WN");
   #endif
}

/* Pump the message queue for a moment - the desktop's tests and dialogs wait for the app to catch up.
   Android has no nested dispatch loop (JUCE's runDispatchLoopUntil is desktop-only): the app lives on
   the system's own loop, so waiting is a no-op there. Only the desktop self-tests (--shot/--export/...)
   use this; they never run on a phone. */
inline bool d4wnPump (int millisecondsToRunFor)
{
   #if JUCE_ANDROID
    ignoreUnused (millisecondsToRunFor);
    return true;
   #else
    return juce::MessageManager::getInstance()->runDispatchLoopUntil (millisecondsToRunFor);
   #endif
}

/* the song that is open: the engine asks for it to send played keys to the armed track (live notes while REC runs) */
inline tracktion::engine::Edit*& focusedEdit() { static tracktion::engine::Edit* e = nullptr; return e; }
