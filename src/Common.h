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
