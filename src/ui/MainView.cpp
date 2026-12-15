#include <map>
/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
#include "Views.h"
#include "CommandPalette.h"
#include "BugReport.h"

/* the start: a few terminal lines on black, then the room fades in while its neon strikes - under two seconds,
   a click skips it. No sound. */
namespace
{
struct BootCurtain : Component, Timer
{
    BootCurtain (StringArray l, std::function<void()> done) : lines (std::move (l)), onDone (std::move (done))
    {
        setInterceptsMouseClicks (true, false);
        startTimerHz (40);
        start = Time::getMillisecondCounterHiRes();
    }
    void timerCallback() override
    {
        const double t = Time::getMillisecondCounterHiRes() - start;
        /* the tubes strike while the curtain lifts: off, a few stutters, then steady */
        if (t > 1000.0) theme::ignite() = t > 1700.0 ? 1.0f : (Random::getSystemRandom().nextFloat() < 0.35f ? 0.05f : (float) jlimit (0.2, 1.0, (t - 1000.0) / 700.0));
        else theme::ignite() = 0.05f;
        if (auto* p = getParentComponent()) p->repaint();
        if (t > 1750.0) finish();
    }
    void finish() { stopTimer(); theme::ignite() = 1.0f; if (auto* p = getParentComponent()) p->repaint(); if (onDone) MessageManager::callAsync (onDone); }
    void mouseDown (const MouseEvent&) override { finish(); }
    void paint (Graphics& g) override
    {
        const double t = Time::getMillisecondCounterHiRes() - start;
        const float fade = (float) jlimit (0.0, 1.0, 1.0 - (t - 1000.0) / 650.0);
        g.fillAll (Colour (0xff030405).withAlpha (fade));
        if (fade <= 0.0f) return;
        auto r = getLocalBounds().toFloat().withSizeKeepingCentre (560.0f, 240.0f);
        g.setFont (theme::mono (17.0f));
        const int shown = jmin (lines.size(), (int) (t / 140.0) + 1);
        for (int i = 0; i < shown; ++i)
        {
            const bool last = i == shown - 1 && shown < lines.size();
            String s = lines[i];
            if (last) s = s.substring (0, jmax (1, (int) (std::fmod (t, 140.0) / 140.0 * s.length())));
            g.setColour ((i == 0 ? theme::TEXT : theme::GLOW.withAlpha (0.8f)).withMultipliedAlpha (fade));
            g.drawText (s, r.removeFromTop (27.0f), Justification::centredLeft);
        }
        /* a cursor */
        if (std::fmod (t, 300.0) < 170.0) { g.setColour (theme::GLOW.withAlpha (0.8f * fade)); g.fillRect (r.getX(), r.getY() + 5.0f, 10.0f, 17.0f); }
        /* scanlines */
        g.setColour (Colour (0x10000000));
        for (int y = 0; y < getHeight(); y += 3) g.drawHorizontalLine (y, 0, (float) getWidth());
    }
    StringArray lines;
    std::function<void()> onDone;
    double start = 0;
};
}

/* RAIN ON THE GLASS: a pane in front of everything with a few drops on it. Most just sit there; now and then one
   lets go and runs down, leaving a wet streak that dries. On the beat they catch the light. Only the drops that
   move are redrawn, so it costs next to nothing; clicks go straight through. SETUP > Rain on the glass. */
namespace
{
struct RainGlass : Component, Timer
{
    struct Drop { float x, y, r, stretch, a; bool running = false; float vy = 0, trailTop = 0, trailA = 0, trailX = 0; float trailW = 0; };
    std::vector<Drop> drops;
    Random rnd;
    double nextRun = 0;
    float shimmer = 0, lastBreath = 0;
    RainGlass() { setInterceptsMouseClicks (false, false); setOpaque (false); startTimerHz (15); }
    void scatter()
    {
        drops.clear();
        const int n = jlimit (14, 46, getWidth() * getHeight() / 48000);
        for (int i = 0; i < n; ++i) drops.push_back (newDrop (rnd.nextFloat() * (float) getWidth(), rnd.nextFloat() * (float) getHeight()));
    }
    Drop newDrop (float x, float y)
    {
        Drop d { x, y, 2.0f + rnd.nextFloat() * rnd.nextFloat() * 5.0f, 1.0f + rnd.nextFloat() * 0.45f, 0.6f + 0.4f * rnd.nextFloat() };
        return d;
    }
    void resized() override { scatter(); }
    static Rectangle<int> area (const Drop& d) { return Rectangle<float> (d.x - d.r - 3, d.y - d.r * d.stretch - 3, d.r * 2 + 6, d.r * 2 * d.stretch + 6).getSmallestIntegerContainer(); }
    static Rectangle<int> trail (const Drop& d) { return Rectangle<float> (d.trailX - d.trailW, d.trailTop, d.trailW * 2, d.y - d.trailTop + 2).getSmallestIntegerContainer(); }
    void timerCallback() override
    {
        if (! isShowing() || drops.empty()) return;
        const double now = Time::getMillisecondCounterHiRes();
        if (nextRun == 0) nextRun = now + 4000.0;
        /* one lets go */
        if (now > nextRun)
        {
            auto& d = drops[(size_t) rnd.nextInt ((int) drops.size())];
            if (! d.running && d.r > 2.0f) { d.running = true; d.vy = 0.5f; d.trailTop = d.y; d.trailX = d.x; d.trailW = d.r * 0.7f; d.trailA = 1.0f; }
            nextRun = now + 3500.0 + rnd.nextFloat() * 9000.0;
        }
        /* on the beat the drops catch the light for a moment */
        const float b = theme::breath();
        const bool hit = b > 0.9f && lastBreath < 0.7f;
        lastBreath = b;
        if (hit) shimmer = 1.0f;
        const bool shimmering = shimmer > 0.02f;
        for (auto& d : drops)
        {
            if (shimmering) repaint (area (d));
            if (d.running)
            {
                repaint (area (d));
                d.vy = jmin (9.0f, d.vy * 1.12f + 0.12f);
                d.y += d.vy;
                d.x += (rnd.nextFloat() - 0.5f) * 0.6f;
                d.r = jmax (1.2f, d.r - 0.012f);
                repaint (area (d));
                repaint (trail (d));
                if (d.y > (float) getHeight() + 10 || d.y - d.trailTop > 260.0f + d.r * 60.0f) d.running = false;   /* it stops, or leaves the pane */
            }
            else if (d.trailA > 0.0f)
            {
                repaint (trail (d));
                d.trailA -= 0.012f;   /* the streak dries */
                if (d.trailA <= 0.0f) { d.trailA = 0; if (d.y > (float) getHeight()) d = newDrop (rnd.nextFloat() * (float) getWidth(), rnd.nextFloat() * (float) getHeight() * 0.3f); }
            }
        }
        shimmer *= 0.6f;
    }
    void paint (Graphics& g) override
    {
        for (auto& d : drops)
        {
            if (d.trailA > 0.0f)
            {
                g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.0f), d.trailX, d.trailTop, Colours::white.withAlpha (0.06f * d.trailA), d.trailX, d.y, false));
                g.fillRoundedRectangle (trail (d).toFloat().reduced (1.0f, 0), d.trailW);
            }
            const float h = d.r * d.stretch, a = d.a * (1.0f + 0.8f * shimmer);
            auto e = Rectangle<float> (d.x - d.r, d.y - h, d.r * 2, h * 2);
            /* a drop bends the light: it darkens what is behind it, a dark rim on top, a bright crescent
               below where the light comes through, a small sharp highlight, a soft shadow on the glass */
            g.setColour (Colours::black.withAlpha (0.16f * a));
            g.fillEllipse (e.translated (0.6f, 1.2f));
            g.setColour (Colour (0xff0a1418).withAlpha (0.35f * a));
            g.fillEllipse (e);
            g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.0f), d.x, d.y - h, Colour (0xffcfefff).withAlpha (0.32f * a), d.x, d.y + h, false));
            g.fillEllipse (e.reduced (d.r * 0.12f, h * 0.06f));
            g.setColour (Colours::black.withAlpha (0.3f * a));
            g.drawEllipse (e, 0.7f);
            g.setColour (Colours::white.withAlpha (0.65f * a));
            g.fillEllipse (d.x - d.r * 0.5f, d.y - h * 0.6f, d.r * 0.42f, d.r * 0.36f);
        }
    }
};
}

MainView::MainView (te::Engine& e) : session (e), engine (e), top (session), beat (session, *this), track (session, *this), mix (session, *this), rig (session), live (session)
{
    addAndMakeVisible (top);
    addAndMakeVisible (help);
    addChildComponent (chordBar);
    addAndMakeVisible (inspector);
    addAndMakeVisible (devices);
    inspector.view = [this] { return top.view; };
    inspector.setView = [this] (int v) { setView (v); };
    inspector.openSlicer = [this] (const File& f) { SliceDialog::open (session, f); };
    auto addFx = [this] {
        auto* t = devices.track ? devices.track() : session.selectedTrack();
        if (t == nullptr) return;
        showEffectMenu ([this, t] (const PluginDescription& d) { session.addEffect (*t, d); });
    };
    inspector.onAddEffect = addFx;
    devices.onAddEffect = addFx;
    devices.onEditKit = [this] { setView (0); };
    /* plugins dock: the beat's instrument in BEAT's plugin view, every other one in TRACK's lower zone */
    installPluginSpaceHook ([this] { session.togglePlay(); top.repaint(); });
    session.beforeSongChange.push_back ([this] { track.closePlugin(); beat.setPluginMode (false); inspector.forget(); devices.forget(); });
    pluginDock() = [this] (te::Plugin& p) {
        if (top.view == 2) return false;   /* in the MIX room a plugin opens in its own window: the room stays */
        if (! track.showPlugin (p)) return false;
        setView (1);
        return true;
    };
    devices.track = [this] { return track.lowerTab() == TrackView::drumsT && session.beatTrack() != nullptr ? session.beatTrack() : session.selectedTrack(); };
    addChildComponent (track);
    beat.embed();
    track.adopt (beat, mix);
    addChildComponent (mixRoom);
    addChildComponent (rig);
    addChildComponent (live);
    top.onView = [this] (int v) { setView (v); };
    neon.tick = [this] {
        if (! isShowing()) return;
        const double now = Time::getMillisecondCounterHiRes();
        /* on the beat while playing (a soft throb that fades over the beat), slow breathing at rest */
        float b;
        if (session.edit->getTransport().isPlaying())
        {
            const double ph = session.beatsNow() - std::floor (session.beatsNow());
            b = (float) std::exp (-ph * 4.0);
        }
        else b = 0.5f + 0.5f * (float) std::sin (now * 0.001 * MathConstants<double>::twoPi / 4.5);
        const float old = theme::breath();
        theme::breath() = b;
        /* now and then one lit tube flickers for a moment, like an old neon sign */
        if (nextFlicker == 0) nextFlicker = now + 15000.0;
        if (now >= nextFlicker && theme::flickerSeed() == 0)
        {
            Array<CapButton*> lit;
            for (auto* c : CapButton::all()) if (c->lit() && c->isShowing()) lit.add (c);
            if (! lit.isEmpty()) { theme::flickerSeed() = lit[Random::getSystemRandom().nextInt (lit.size())]->seed(); flickerEnd = now + 450.0; }
            nextFlicker = now + 20000.0 + Random::getSystemRandom().nextFloat() * 40000.0;
        }
        if (theme::flickerSeed() != 0)
        {
            if (now > flickerEnd) { theme::flickerSeed() = 0; theme::flickerLevel() = 1.0f; }
            else theme::flickerLevel() = Random::getSystemRandom().nextFloat() < 0.45f ? 0.35f + 0.2f * Random::getSystemRandom().nextFloat() : 1.0f;
        }
        if (std::abs (b - old) < 0.004f && theme::flickerSeed() == 0) return;
        for (auto* c : CapButton::all()) if (c->lit() && c->isShowing()) c->repaint();
        top.repaint (0, 0, 220, top.getHeight());
        top.repaint (0, top.getHeight() - 20, top.getWidth(), 20);
    };
    neon.startTimerHz (20);
    rain = std::make_unique<RainGlass>();
    addChildComponent (*rain);
    rain->setVisible (theme::lookSettings().getBoolValue ("rain", true));
    top.onLook = [this] { rain->setVisible (theme::lookSettings().getBoolValue ("rain", true)); resized(); };
    if (bootOnOpen())
    {
        auto* dev = engine.getDeviceManager().deviceManager.getCurrentAudioDevice();
        StringArray lines { "D4WN SYSTEMS  " + String (DAW_VERSION),
                            "AUDIO ENGINE .......... " + String (dev != nullptr ? "ONLINE" : "NO DEVICE"),
                            "SAMPLE RATE ........... " + String (dev != nullptr ? String ((int) dev->getCurrentSampleRate()) : String ("--")),
                            "SWTD INSTRUMENTS ...... " + String (session.swtdInstruments().size()) + " FOUND",
                            "MIDI .................. " + String ((int) engine.getDeviceManager().getMidiInDevices().size()) + " INPUTS",
                            "NEON .................. STRIKING" };
        theme::ignite() = 0.05f;
        boot = std::make_unique<BootCurtain> (lines, [this] { boot.reset(); });
        addAndMakeVisible (*boot);
    }
    top.lit = [this] (int v) {
        if (v == 0) return top.view == 1 && track.lowerTab() == TrackView::drumsT;
        if (v == 2) return top.view == 2;
        if (v == 1) return top.view == 1 && track.lowerTab() != TrackView::drumsT;
        return top.view == v; };
    top.onPlugins = [this] { scanPlugins(); };
    top.onSettings = [this] { audioSettings(); };
    top.onBug = [this] { reportBug(); };
    top.onChords = [this] { toggleChords(); };
    top.chordsShown = [this] { return top.view == 1 && track.lowerTab() == TrackView::chordsT; };
    top.onSave = [this] { saveSong (false); };
    top.onSaveAs = [this] { saveSong (true); };
    top.onExport = [this] (bool stems) { exportDialog (stems); };
    top.onRestore = [this] (const File& v) { whenSaved ([this, v] { session.restoreVersion (v); }); };
    top.onOpen = [this] { whenSaved ([this] {
        chooser = std::make_unique<FileChooser> ("Open a song", Session::songsFolder(), "*.d4wn");
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this] (const FileChooser& f) {
            if (f.getResult().existsAsFile()) session.load (f.getResult());
        });
    }); };
    top.onMode = [this] { session.setMode (session.pro() ? Session::Mode::beginner : Session::Mode::pro); applyMode(); };
    top.onNew = [this] { whenSaved ([this] { session.newSong(); askMode(); }); };
    autosaver = std::make_unique<Autosave> (session);
    hostKeys() = [this] (const KeyPress& k) { return keyPressed (k); };
    surfaceTimer = std::make_unique<SurfaceTimer> (session);
    setWantsKeyboardFocus (true);
    setView (1);   /* the song first: TRACK */
    applyMode();
    swtdScan = std::make_unique<SwtdScan> (engine);
    swtdScan->onDone = [this] (int n) { session.ensureMastering(); session.changed(); Logger::writeToLog ("SWTD plugins found: " + String (n)); };
}

static FileSearchPath swtdFolders()
{
    FileSearchPath p;
   #if JUCE_WINDOWS
    p.add (File::getSpecialLocation (File::globalApplicationsDirectory).getChildFile ("Common Files/VST3/SWTDR34MZ"));
    p.add (File::getSpecialLocation (File::windowsLocalAppData).getChildFile ("Programs/Common/VST3/SWTDR34MZ"));
   #elif JUCE_MAC
    p.add (File ("~/Library/Audio/Plug-Ins/VST3/SWTDR34MZ"));
    p.add (File ("/Library/Audio/Plug-Ins/VST3/SWTDR34MZ"));
   #else
    p.add (File ("~/.vst3/SWTDR34MZ"));
   #endif
    p.removeNonExistentPaths();
    return p;
}

/* the SWTD plugins, by file name: so they are found wherever in the VST3 folder they were put (no other plugin is touched) */
static bool looksSwtd (const File& f)
{
    static const char* names[] = { "HERZRASEN", "DRUMFRUIT", "HEXENKESSEL", "T000R", "FRANZB", "COLLAPSE", "HD-0815", "PILSNER", "DAMPF", "DAUERWELLE",
        "PROBLEM", "TREEGONE", "SUPERLOVA", "PIPAPO", "PEEK", "HERRIN", "ULIS", "SUEDPOL", "SÜDPOL", "HOLZWEG", "U-BOOT", "SAUNA", "JEIN", "JD-NEIN",
        "DR34MLESS", "SCHULTZ", "KIRRE", "MATRATZE", "SUPER-GEMEIN", "SUPER GEMEIN", "YR-1998", "UNFASSBAR", "OASE", "OBERB", "KONSEQUENT", "DURST",
        "SCH1T", "HARTERMIST", "CRUISE", "HOLYMOLY", "SOLARIUM", "REEVES", "FIKH", "F1VE", "FAKE5", "FR4NKY", "DROHNE", "DOPPELKOPF", "BA-55", "TIMEZONE",
        "SCHALL", "STR34M1X", "PUMP3", "V0LN4", "V0LT", "CL0N3", "M1CR0", "R3PL1C4", "T0X1C", "DRECKSCHLEUDER", "MIKROWELLE", "H4ND", "SWTD" };
    const auto n = f.getFileNameWithoutExtension().toUpperCase();
    for (auto* w : names) if (n.contains (w)) return true;
    return false;
}

static Array<File> looseSwtdPlugins()
{
    Array<File> roots;
   #if JUCE_WINDOWS
    roots.add (File::getSpecialLocation (File::globalApplicationsDirectory).getChildFile ("Common Files/VST3"));
    roots.add (File::getSpecialLocation (File::windowsLocalAppData).getChildFile ("Programs/Common/VST3"));
   #elif JUCE_MAC
    roots.add (File ("~/Library/Audio/Plug-Ins/VST3"));
    roots.add (File ("/Library/Audio/Plug-Ins/VST3"));
   #else
    roots.add (File ("~/.vst3"));
    roots.add (File ("/usr/lib/vst3"));
    roots.add (File ("/usr/local/lib/vst3"));
   #endif
    Array<File> out;
    for (auto& r : roots)
        if (r.isDirectory())
        {
            /* only the plugins themselves: in the folder, or one folder down (SWTDR34MZ, a maker's folder) - never the file inside a .vst3 bundle */
            Array<File> cand = r.findChildFiles (File::findFilesAndDirectories, false, "*.vst3");
            for (auto& sub : r.findChildFiles (File::findDirectories, false))
                if (! sub.hasFileExtension ("vst3")) cand.addArray (sub.findChildFiles (File::findFilesAndDirectories, false, "*.vst3"));
            for (auto& f : cand)
                if (looksSwtd (f) || f.getParentDirectory().getFileName().toUpperCase().contains ("SWTD")) out.addIfNotAlreadyThere (f);
        }
    return out;
}

MainView::SwtdScan::SwtdScan (te::Engine& e) : engine (e)
{
    {
        auto& kl = engine.getPluginManager().knownPluginList;
        for (auto& d : kl.getTypes())
        {
            const auto p = d.fileOrIdentifier.replaceCharacter ('\\', '/').toLowerCase();
            const int i = p.indexOf (".vst3/");
            if (i >= 0 && i + 6 < p.length()) kl.removeType (d);   /* the file inside a bundle: the bundle itself is the plugin */
        }
    }
    /* the loose ones first, file by file; the SWTDR34MZ folders after them */
    StringArray known;
    for (auto& d : engine.getPluginManager().knownPluginList.getTypes()) known.add (d.fileOrIdentifier);
    for (auto& f : looseSwtdPlugins())
        if (! known.contains (f.getFullPathName())) files.add (f);
    auto folders = swtdFolders();
    auto& pm = engine.getPluginManager();
    for (auto* f : pm.pluginFormatManager.getFormats())
        if (f->getName() == "VST3" && folders.getNumPaths() > 0)
            scanner = std::make_unique<PluginDirectoryScanner> (pm.knownPluginList, *f, folders, true,
                                                                Session::songsFolder().getChildFile ("plugin-scan.crash"), false);
    if (scanner != nullptr || ! files.isEmpty()) startTimer (1500);
}

void MainView::SwtdScan::timerCallback()
{
    startTimer (40);
    if (! files.isEmpty())
    {
        auto& pm = engine.getPluginManager();
        const auto f = files.removeAndReturn (0);
        OwnedArray<PluginDescription> got;
        for (auto* fmt : pm.pluginFormatManager.getFormats())
            if (fmt->getName() == "VST3") pm.knownPluginList.scanAndAddFile (f.getFullPathName(), true, got, *fmt);
        found += got.size();
        return;
    }
    String name;
    if (scanner != nullptr && scanner->scanNextFile (true, name)) { ++found; return; }
    stopTimer();
    int n = 0;
    for (auto& d : engine.getPluginManager().knownPluginList.getTypes()) if (Session::isSwtd (d)) ++n;
    if (onDone) onDone (n);
}

/* a new song starts with one screen, like GarageBand: what do you want to make, and how much do you want to see.
   D4WN builds the tracks for it and shows only the workspaces that belong to it. */
class StartCard : public Component
{
    static constexpr int kTiles = 4;   /* HARDWARE (DAWless) comes back with the RIG workspace */
public:
    explicit StartCard (MainView& m) : main (m)
    {
        addAndMakeVisible (start);
        start.textHeight = 16.0f;
        start.isOn = [this] { return chosen != 0; };
        start.onClick = [this] { go(); };
    }

    void paint (Graphics& g) override
    {
        using namespace theme;
        g.fillAll (Colour (0xe8040506));
        auto c = cardArea().toFloat();
        g.setColour (COAT);
        g.fillPath (chamfer (c, 16));
        dawnLine (g, c.withHeight (2).withTrimmedRight (16));
        g.setColour (LINE_HI);
        g.strokePath (chamfer (c.reduced (0.5f), 16), PathStrokeType (1.0f));

        auto head = c.reduced (36, 26).removeFromTop (70);
        g.setColour (TEXT);
        auto f = mono (30.0f); f.setExtraKerningFactor (0.06f);
        g.setFont (f);
        g.drawText ("WHAT DO YOU WANT TO MAKE?", head.removeFromTop (40), Justification::centredLeft);
        print (g, "Pick one or more. D4WN sets up the tracks and shows only what you need. You can add the rest any time.",
               head, Justification::centredLeft, 13.5f, DIM);

        for (int i = 0; i < kTiles; ++i) tile (g, i);

        auto lv = levelRow().toFloat();
        print (g, "HOW MUCH DO YOU WANT TO SEE?", lv.withWidth (260), Justification::centredLeft, 12.0f, DIM);
        for (int i = 0; i < 2; ++i)
        {
            auto r = levelBtn (i).toFloat();
            const bool on = (i == 1) == pro;
            cap (g, r, on ? 0.85f : 0.0f, (uint32) (520 + i));
            print (g, i == 0 ? "BEGINNER  -  just the essentials" : "PRO  -  everything", r.reduced (10, 0), Justification::centred, 13.0f, on ? Colour (0xff050607) : TEXT);
        }
    }

    void resized() override
    {
        auto c = cardArea().reduced (36, 26);
        start.setBounds (c.removeFromBottom (48).removeFromRight (200));
    }

    void mouseDown (const MouseEvent& e) override
    {
        for (int i = 0; i < kTiles; ++i)
            if (tileArea (i).contains (e.getPosition())) { chosen ^= flagOf (i); repaint(); start.repaint(); return; }
        for (int i = 0; i < 2; ++i)
            if (levelBtn (i).contains (e.getPosition())) { pro = i == 1; repaint(); return; }
    }

private:
    MainView& main;
    CapButton start { "START", 510 };
    int chosen = 0;
    bool pro = false;

    static int flagOf (int i) { const int f[] = { Session::beats, Session::synths, Session::voice, Session::guitar, Session::hardware }; return f[i]; }
    Rectangle<int> cardArea() const { return getLocalBounds().withSizeKeepingCentre (jmin (1020, getWidth() - 40), jmin (540, getHeight() - 40)); }
    Rectangle<int> tileArea (int i) const
    {
        auto c = cardArea().reduced (36, 26).withTrimmedTop (96).withHeight (250);
        const int w = (c.getWidth() - (kTiles - 1) * 14) / kTiles;
        return { c.getX() + i * (w + 14), c.getY(), w, c.getHeight() };
    }
    Rectangle<int> levelRow() const { return cardArea().reduced (36, 26).withTrimmedTop (96 + 250 + 26).withHeight (40); }
    Rectangle<int> levelBtn (int i) const { auto r = levelRow().withTrimmedLeft (270); const int w = jmin (280, r.getWidth() / 2 - 6); return { r.getX() + i * (w + 12), r.getY(), w, r.getHeight() }; }

    void tile (Graphics& g, int i)
    {
        using namespace theme;
        static const char* titles[] = { "BEATS", "SYNTHS", "VOICE", "GUITAR / BASS", "HARDWARE" };
        static const char* subs[] = { "Step sequencer and drum sounds, FL style",
                                      "Play instruments: every SWTD synth is built in",
                                      "Sing or rap into a mic: track ready, compressor on",
                                      "Plug in and record, compressor on",
                                      "DAWless: your synths and drum machines as tracks" };
        auto r = tileArea (i).toFloat();
        const bool on = (chosen & flagOf (i)) != 0;
        const Colour col = trackColour (i == 0 ? 1 : i == 1 ? 0 : i + 1);
        g.setColour (on ? col.withAlpha (0.14f) : Colour (0xff0b0c0f));
        g.fillPath (chamfer (r, 12));
        g.setColour (on ? col : LINE_HI);
        g.strokePath (chamfer (r.reduced (0.5f), 12), PathStrokeType (on ? 2.0f : 1.0f));
        auto icon = r.withHeight (120).reduced (r.getWidth() * 0.28f, 30);
        glyph (g, i, icon, on ? col : DIM);
        print (g, titles[i], r.withTop (r.getY() + 128).withHeight (26).reduced (12, 0), Justification::centred, 15.0f, on ? TEXT : TEXT.withAlpha (0.8f));
        print (g, subs[i], r.withTop (r.getY() + 156).withHeight (60).reduced (14, 0), Justification::centredTop, 12.0f, DIM, 3);
        if (on) { g.setColour (col); g.fillRect (r.getX() + 14, r.getBottom() - 14, 18.0f, 3.0f); }
    }

    static void glyph (Graphics& g, int i, Rectangle<float> r, Colour c)
    {
        g.setColour (c);
        const float cx = r.getCentreX(), cy = r.getCentreY(), s = jmin (r.getWidth(), r.getHeight()) * 0.5f;
        switch (i)
        {
            case 0: /* a step grid */
                for (int y = 0; y < 3; ++y)
                    for (int x = 0; x < 4; ++x)
                    {
                        auto cell = Rectangle<float> (cx - s + (float) x * s * 0.52f, cy - s * 0.75f + (float) y * s * 0.52f, s * 0.42f, s * 0.42f);
                        if ((x + y * 2) % 3 == 0) g.fillRect (cell); else g.drawRect (cell, 1.5f);
                    }
                break;
            case 1: /* keys */
                for (int k = 0; k < 5; ++k) g.drawRect (cx - s + (float) k * s * 0.4f, cy - s * 0.6f, s * 0.4f, s * 1.2f, 1.5f);
                for (int k : { 0, 1, 3 }) g.fillRect (cx - s + (float) k * s * 0.4f + s * 0.27f, cy - s * 0.6f, s * 0.26f, s * 0.7f);
                break;
            case 2: /* a mic */
                g.fillRoundedRectangle (cx - s * 0.28f, cy - s * 0.85f, s * 0.56f, s * 1.0f, s * 0.28f);
                { Path p; p.addCentredArc (cx, cy - s * 0.15f, s * 0.5f, s * 0.5f, 0, MathConstants<float>::halfPi, MathConstants<float>::pi * 1.5f, true);
                  g.strokePath (p, PathStrokeType (1.8f)); }
                g.drawLine (cx, cy + s * 0.35f, cx, cy + s * 0.75f, 1.8f);
                g.drawLine (cx - s * 0.3f, cy + s * 0.75f, cx + s * 0.3f, cy + s * 0.75f, 1.8f);
                break;
            case 3: /* strings over a neck */
                g.drawRect (cx - s, cy - s * 0.45f, s * 2.0f, s * 0.9f, 1.5f);
                for (int k = 0; k < 4; ++k) g.drawLine (cx - s, cy - s * 0.3f + (float) k * s * 0.2f, cx + s, cy - s * 0.3f + (float) k * s * 0.2f, 1.0f);
                for (int k = 1; k < 4; ++k) g.drawLine (cx - s + (float) k * s * 0.5f, cy - s * 0.45f, cx - s + (float) k * s * 0.5f, cy + s * 0.45f, 1.5f);
                break;
            default: /* two boxes and a cable */
                g.drawRect (cx - s, cy - s * 0.7f, s * 0.8f, s * 0.6f, 1.5f);
                g.drawRect (cx + s * 0.2f, cy + s * 0.1f, s * 0.8f, s * 0.6f, 1.5f);
                { Path p; p.startNewSubPath (cx - s * 0.6f, cy - s * 0.1f); p.cubicTo (cx - s * 0.6f, cy + s * 0.6f, cx + s * 0.6f, cy - s * 0.6f, cx + s * 0.6f, cy + s * 0.1f);
                  g.strokePath (p, PathStrokeType (1.8f)); }
                break;
        }
    }

    void go()
    {
        if (chosen == 0) return;
        main.session.setupSong (chosen, pro ? Session::Mode::pro : Session::Mode::beginner);
        main.applyMode();
        main.setView ((chosen & Session::beats) ? 0 : (chosen & Session::hardware) ? 3 : 1);
        auto& sc = main.startCard;
        MessageManager::callAsync ([&sc] { sc.reset(); });
        setVisible (false);
    }
};

void MainView::reportBug()
{
    auto* c = new BugReportCard();
    c->onClose = [this] { bugCard.reset(); grabKeyboardFocus(); };
    bugCard.reset (c);
    addAndMakeVisible (c);
    c->setBounds (getLocalBounds());
}

void MainView::saveSong (bool askName, std::function<void()> then)
{
    if (! askName && ! session.isUntitled()) { session.save(); if (then) then(); return; }
    chooser = std::make_unique<FileChooser> ("Save the song", session.file.getParentDirectory().getChildFile (session.isUntitled() ? "My song.d4wn" : session.file.getFileName()), "*.d4wn");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                          [this, then] (const FileChooser& f) {
                              if (f.getResult() == File()) return;          /* cancelled: nothing closes */
                              session.saveTo (f.getResult());
                              if (then) then();
                          });
}

void MainView::exportDialog (bool stems)
{
    const auto name = session.isUntitled() ? String ("My song") : session.file.getFileNameWithoutExtension();
    const auto dir = File::getSpecialLocation (File::userMusicDirectory).getChildFile ("D4WN");
    dir.createDirectory();
    if (stems)
    {
        chooser = std::make_unique<FileChooser> ("A folder for the stems", dir);
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories, [this, name] (const FileChooser& f) {
            if (f.getResult() != File()) session.exportStems (f.getResult().getChildFile (name + " stems"));
        });
        return;
    }
    chooser = std::make_unique<FileChooser> ("Export the song", dir.getChildFile (name + ".wav"), "*.wav");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                          [this] (const FileChooser& f) { if (f.getResult() != File()) session.exportSong (f.getResult()); });
}

void MainView::whenSaved (std::function<void()> then)
{
    if (! session.unsaved()) { then(); return; }
    auto opts = MessageBoxOptions::makeOptionsYesNoCancel (MessageBoxIconType::QuestionIcon, "Save the song?",
                                                           "\"" + session.file.getFileNameWithoutExtension() + "\" has changes that are not saved.",
                                                           "Save", "Don't save", "Cancel", this);
    AlertWindow::showAsync (opts, [this, then] (int r) {
        if (r == 1) saveSong (false, then);
        else if (r == 2) { session.clearAutosave(); then(); }
    });
}

/* after a crash: the autosaved copy is offered once at start */
void MainView::offerRestore()
{
    auto found = Session::autosaveFolder().findChildFiles (File::findFiles, false, "*.d4wn");
    if (found.isEmpty()) return;
    std::sort (found.begin(), found.end(), [] (const File& a, const File& b) { return a.getLastModificationTime() > b.getLastModificationTime(); });
    const auto f = found[0];
    auto opts = MessageBoxOptions::makeOptionsOkCancel (MessageBoxIconType::InfoIcon, "Bring your song back?",
                                                        "D4WN did not close properly last time. There is an autosaved copy of \""
                                                        + f.getFileNameWithoutExtension() + "\" from " + f.getLastModificationTime().toString (true, true, false) + ".",
                                                        "Restore", "Throw away", this);
    AlertWindow::showAsync (opts, [this, f] (int r) { if (r == 1) session.restoreAutosave (f); else f.deleteFile(); });
}

void MainView::askMode()
{
    startCard = std::make_unique<StartCard> (*this);
    addAndMakeVisible (*startCard);
    startCard->setBounds (getLocalBounds());
}

void MainView::applyMode()
{
    top.applyMode();
    if ((top.view == 0 && ! session.shows (Session::beats)) || (top.view == 3 && ! session.shows (Session::hardware)) || (top.view == 4 && ! session.pro())) setView (1);
    beat.repaint(); track.repaint(); mix.repaint();
    session.changed();
}

MainView::~MainView()
{
    pluginDock() = nullptr;
    removePluginSpaceHook();
    session.edit->getTransport().stop (false, true);
}

void MainView::setView (int v)
{
    /* one main view: BEAT is a tab under the arrangement (DRUMS); MIX at the top is a room of its own */
    if (v == 0) { track.openBig (TrackView::drumsT); v = 1; }
    if (v == 2 && top.view != 2) mixRoom.hold (mix);                       /* the mixer moves into the MIX room ... */
    if (v != 2 && mix.getParentComponent() == &mixRoom) track.adopt (beat, mix);   /* ... and back down */
    else if (v == 1 && top.view == 1 && (track.lowerTab() == TrackView::drumsT || track.lowerTab() == TrackView::mixT)) track.showTab (TrackView::editT, false);
    top.view = v;
    track.setVisible (v == 1);
    mixRoom.setVisible (v == 2);
    rig.setVisible (v == 3);
    live.setVisible (v == 4);
    top.repaint();
    resized();
}

void MainView::paint (Graphics& g) { g.fillAll (theme::BG); }

void MainView::resized()
{
    auto r = getLocalBounds();
    top.setBounds (r.removeFromTop (66));
    help.setBounds (r.removeFromBottom (22));
    chordBar.setVisible (chordBarShown);
    if (chordBarShown) chordBar.setBounds (r.removeFromBottom (112));
    /* the frame: devices along the bottom (not under the mixer, which has its own strips), inspector on the left */
    const bool dev = devicesShown && top.view == 1 && track.lowerTab() != TrackView::mixT;
    devices.setVisible (dev);
    inspector.setVisible (inspectorShown && top.view != 3 && top.view != 2);
    if (inspector.isVisible()) inspector.setBounds (r.removeFromLeft (250));
    if (dev) devices.setBounds (r.removeFromBottom (190));
    for (Component* c : { (Component*) &track, (Component*) &mixRoom, (Component*) &rig, (Component*) &live })
        c->setBounds (r);
    if (startCard) startCard->setBounds (getLocalBounds());
    if (rain) { rain->setBounds (getLocalBounds()); rain->toFront (false); }
    if (boot) { boot->setBounds (getLocalBounds()); boot->toFront (false); }
    if (bugCard) bugCard->setBounds (getLocalBounds());
    if (palette) palette->setBounds (getLocalBounds());
}

void MainView::openPalette()
{
    using Cmd = CommandPalette::Cmd;
    Array<Cmd> c;
    auto add = [&] (const String& g, const String& n, const String& k, std::function<void()> f) { c.add ({ n, k, g, std::move (f) }); };
    add ("VIEW", "BEAT: steps and kit", "F2", [this] { setView (0); });
    add ("VIEW", "TRACK: arrangement", "F1", [this] { setView (1); });
    add ("VIEW", "MIX: the mixer", "F3", [this] { setView (2); });
    add ("VIEW", "LIVE: clips and scenes", "F5", [this] { setView (4); });
    add ("VIEW", "CHORD MODE bar", "F6", [this] { toggleChords(); });
    add ("VIEW", "INSPECTOR on / off", "F7", [this] { inspectorShown = ! inspectorShown; resized(); });
    add ("VIEW", "DEVICES on / off", "F8", [this] { devicesShown = ! devicesShown; resized(); });
    add ("VIEW", "Key editor", "", [this] { setView (1); track.setLower (0); });
    add ("VIEW", "MOD: modulators", "", [this] { setView (1); track.setLower (2); });
    add ("VIEW", "Mastering", "", [this] { setView (2); mix.openMastering (true); });
    add ("FILE", "New song", "", [this] { whenSaved ([this] { session.newSong(); askMode(); }); });
    add ("FILE", "Open a song", "", [this] { top.onOpen(); });
    add ("FILE", "Save", "Ctrl+S", [this] { saveSong (false); });
    add ("FILE", "Save as", "Ctrl+Shift+S", [this] { saveSong (true); });
    add ("FILE", "Export the song (WAV, mastered)", "Ctrl+E", [this] { exportDialog (false); });
    add ("FILE", "Export stems (one WAV per track)", "", [this] { exportDialog (true); });
    add ("PLAY", "Play / stop", "Space", [this] { session.togglePlay(); });
    add ("PLAY", "Record", "R", [this] { session.toggleRecord(); });
    add ("PLAY", "Metronome on / off", "C", [this] { session.edit->clickTrackEnabled = ! session.edit->clickTrackEnabled.get(); top.repaint(); });
    add ("PLAY", "Count-in: 1 bar", "", [this] { session.edit->setCountInMode (te::Edit::CountIn::oneBar); });
    add ("PLAY", "Count-in: off", "", [this] { session.edit->setCountInMode (te::Edit::CountIn::none); });
    add ("PLAY", "Tap tempo", "T", [this] { top.tap(); });
    add ("PLAY", "PANIC: every note off", "Shift+Esc", [this] { session.panic(); });
    add ("EDIT", "LEARN: plugin knob to controller knob", "L", [this] { session.startKnobLearn(); });
    add ("EDIT", "Forget the learned controller knobs", "", [this] { session.forgetLearnedKnobs(); });
    add ("PLAY", "Loop on / off", "", [this] { auto& t = session.edit->getTransport(); t.looping = ! t.looping.get(); });
    add ("PLAY", "R3W1ND: catch the last minutes", "", [this] { session.catchLastMinutes(); });
    add ("EDIT", "Undo", "Ctrl+Z", [this] { session.edit->getUndoManager().undo(); });
    add ("EDIT", "Redo", "Ctrl+Shift+Z", [this] { session.edit->getUndoManager().redo(); });
    add ("EDIT", "Duplicate clips", "Ctrl+D", [this] { session.duplicateClips (1); });
    add ("EDIT", "Split clips at the playhead", "Alt+X", [this] { session.splitClipsAtPlayhead(); });
    add ("EDIT", "Glue clips", "Ctrl+J", [this] { session.glueClips(); });
    add ("EDIT", "Quantize clips", "Q", [this] { session.quantizeClips (0.25); });
    add ("TRACK", "Audio track (mic, guitar, hardware)", "", [this] { session.addAudioTrack(); session.changed(); });
    add ("TRACK", "Bounce the selected track to audio", "", [this] { if (auto* t = session.selectedTrack()) session.bounceInPlace (*t); });
    add ("TRACK", "PUMP on all synth tracks", "", [this] { if (auto* t = session.selectedTrack()) session.pumpAllLike (*t); });
    add ("TRACK", "PUMP off everywhere", "", [this] { session.pumpAllOff(); });
    add ("CHORDS", "CHORD MODE on / off", "", [this] { session.setChordMode (! session.chordModeOn()); setView (1); track.setLower (TrackView::chordsT); });
    for (auto& set : chordmode::builtInSets())
        if (! set.hidden)
            add ("CHORDS", "Chord set: " + String (set.name), "", [this, set] { chordmode::Shared::get().setSet (set); setView (1); track.setLower (TrackView::chordsT); session.changed(); });
    for (auto& d : session.swtdInstruments()) add ("INSTRUMENT", "New track: " + d.name, "", [this, d] { session.addTrack (&d); });
    for (auto& d : session.otherInstruments()) if (! PluginLibrary::get().isHidden (d.createIdentifierString())) add ("INSTRUMENT", "New track: " + d.name, "", [this, d] { session.addTrack (&d); });
    add ("INSTRUMENT", "New track: 4OSC", "", [this] { session.addTrack (nullptr); });
    for (auto& d : session.swtdEffects()) add ("EFFECT", "On the selected track: " + d.name, "", [this, d] { if (auto* t = session.selectedTrack()) session.addEffect (*t, d); });
    for (auto& d : session.otherEffects()) if (! PluginLibrary::get().isHidden (d.createIdentifierString())) add ("EFFECT", "On the selected track: " + d.name, "", [this, d] { if (auto* t = session.selectedTrack()) session.addEffect (*t, d); });
    add ("SETUP", "Audio and MIDI", "", [this] { audioSettings(); });
    add ("SETUP", "Find plugins", "", [this] { scanPlugins(); });
    if (session.surfaceName.isNotEmpty()) add ("SETUP", "Controller " + session.surfaceName + ": teach the knobs again", "", [this] { session.surfaceRelearn(); });
    add ("SETUP", "Report a bug or an idea", "", [this] { reportBug(); });
    add ("KEYS", "Find anything (this)", "Ctrl+K", {});
    add ("KEYS", "Piano roll: select all / copy / paste / duplicate", "Ctrl+A/C/V/D", {});
    add ("KEYS", "Piano roll: transpose / octave", "Up/Down, Shift", {});
    add ("KEYS", "Piano roll: frame select", "Ctrl+drag", {});
    add ("KEYS", "Arrangement: copy a clip", "Alt+drag", {});
    add ("KEYS", "Clips: mute", "Shift+M", {});
    add ("KEYS", "Zoom out / in / fit the song", "G / H / Z", {});
    add ("KEYS", "Loop range: drag in the ruler", "", {});
    palette = std::make_unique<CommandPalette> (c, [this] { MessageManager::callAsync ([this] { palette.reset(); grabKeyboardFocus(); }); });
    addAndMakeVisible (*palette);
    palette->setBounds (getLocalBounds());
}

bool MainView::keyPressed (const KeyPress& k)
{
    if (k == KeyPress ('k', ModifierKeys::commandModifier, 0) || k.getTextCharacter() == '?') { openPalette(); return true; }
    if (k == KeyPress::spaceKey) { session.togglePlay(); return true; }
    if (k == KeyPress::F1Key) { setView (1); return true; }
    if (k == KeyPress::F2Key) { setView (0); return true; }
    if (k == KeyPress::F3Key) { setView (2); return true; }
    if (k == KeyPress::F5Key) { setView (4); return true; }
    if (k == KeyPress::F6Key) { toggleChords(); return true; }
    if (k == KeyPress (KeyPress::escapeKey, ModifierKeys::shiftModifier, 0)) { session.panic(); return true; }
    if (k == KeyPress ('l', 0, 0)) { session.startKnobLearn(); return true; }
    /* the tools 1-8 like Cubase, in TRACK */
    if (top.view == 1 && ! k.getModifiers().isAnyModifierKeyDown() && k.getKeyCode() >= '1' && k.getKeyCode() <= '8') { track.setTool (k.getKeyCode() - '0'); return true; }
    if (k == KeyPress::F7Key) { inspectorShown = ! inspectorShown; resized(); return true; }
    if (k == KeyPress::F8Key) { devicesShown = ! devicesShown; resized(); return true; }
    if (k.getTextCharacter() == 'r' && ! k.getModifiers().isAnyModifierKeyDown()) { session.toggleRecord(); return true; }
    if (k.getTextCharacter() == 'c' && ! k.getModifiers().isAnyModifierKeyDown()) { session.edit->clickTrackEnabled = ! session.edit->clickTrackEnabled.get(); top.repaint(); return true; }
    if (k.getTextCharacter() == 't' && ! k.getModifiers().isAnyModifierKeyDown()) { top.tap(); return true; }
    if (k == KeyPress ('s', ModifierKeys::commandModifier, 0)) { saveSong (false); return true; }
    if (k == KeyPress ('s', ModifierKeys::commandModifier | ModifierKeys::shiftModifier, 0)) { saveSong (true); return true; }
    if (k == KeyPress ('e', ModifierKeys::commandModifier, 0)) { exportDialog (false); return true; }
    if (k == KeyPress ('z', ModifierKeys::commandModifier, 0)) { session.edit->getUndoManager().undo(); return true; }
    if (k == KeyPress ('z', ModifierKeys::commandModifier | ModifierKeys::shiftModifier, 0)
        || k == KeyPress ('y', ModifierKeys::commandModifier, 0)) { session.edit->getUndoManager().redo(); return true; }
    return false;
}

/* our own plugins first, then the built-in synth, then everything else */
static void addShelves (PopupMenu&, const Array<PluginDescription>&, std::function<void (const PluginDescription&)>);

void MainView::showInstrumentMenu (std::function<void (const PluginDescription*)> picked)
{
    auto swtd = session.swtdInstruments(), other = session.otherInstruments();
    PopupMenu m;
    { Array<PluginDescription> all (swtd); all.addArray (other); addShelves (m, all, [picked] (const PluginDescription& d) { picked (&d); }); }
    m.addSectionHeader ("SWTD INSTRUMENTS");
    if (swtd.isEmpty()) m.addItem ("Find plugins...", [this] { scanPlugins(); });
    for (auto& d : swtd) m.addItem (d.name, [picked, d] { picked (&d); });
    m.addSectionHeader ("BUILT-IN");
    m.addItem ("4OSC synth", [picked] { picked (nullptr); });
    m.addItem ("Audio track (mic, guitar, hardware synth)", [this] { session.addAudioTrack(); });
    if (! other.isEmpty())
    {
        PopupMenu sub;
        for (auto& d : other) if (! PluginLibrary::get().isHidden (d.createIdentifierString())) sub.addItem (d.name + "  (" + d.manufacturerName + ")", [picked, d] { picked (&d); });
        m.addSubMenu ("Other instruments", sub);
    }
    m.showMenuAsync ({});
}

/* the user's shelves first in every plugin menu: the stars, then each folder (only what fits: instruments or effects) */
static void addShelves (PopupMenu& m, const Array<PluginDescription>& all, std::function<void (const PluginDescription&)> pick)
{
    auto& lib = PluginLibrary::get();
    auto find = [&] (const String& id) -> const PluginDescription* { for (auto& d : all) if (d.createIdentifierString() == id) return &d; return nullptr; };
    bool any = false;
    for (auto& id : lib.favourites)
        if (auto* d = find (id)) { if (! any) m.addSectionHeader (String::fromUTF8 ("\xe2\x98\x85 FAVOURITES")); any = true; m.addItem (d->name, [pick, dd = *d] { pick (dd); }); }
    for (auto& f : lib.folders)
    {
        PopupMenu sub;
        for (auto& id : f.ids) if (auto* d = find (id)) sub.addItem (d->name, [pick, dd = *d] { pick (dd); });
        if (sub.getNumItems() > 0) m.addSubMenu (f.name, sub);
    }
    if (any || ! lib.folders.isEmpty()) m.addSeparator();
}

void MainView::showEffectMenu (std::function<void (const PluginDescription&)> picked)
{
    auto swtd = session.swtdEffects(), other = session.otherEffects();
    PopupMenu m;
    { Array<PluginDescription> all (swtd); all.addArray (other); addShelves (m, all, picked); }
    m.addSectionHeader ("SWTD EFFECTS");
    if (swtd.isEmpty()) m.addItem ("Find plugins...", [this] { scanPlugins(); });
    for (auto& d : swtd) m.addItem (d.name, [picked, d] { picked (d); });
    if (! other.isEmpty())
    {
        PopupMenu sub;
        for (auto& d : other) if (! PluginLibrary::get().isHidden (d.createIdentifierString())) sub.addItem (d.name + "  (" + d.manufacturerName + ")", [picked, d] { picked (d); });
        m.addSubMenu ("Other effects", sub);
    }
    m.showMenuAsync ({});
}

/* Find plugins: SCAN / REMOVE ALL on top, below every plugin D4WN knows, in one folder per maker.
   The JUCE list stays hidden inside - it only does the scanning. */
namespace
{
struct PluginFolders : Component, private ChangeListener
{
    PluginFolders (AudioPluginFormatManager& f, KnownPluginList& k, const File& dead)
        : formats (f), known (k), scanner (f, k, dead, nullptr, true)
    {
        addChildComponent (scanner);
        for (auto* b : { &scan, &clear, &openAll }) { addAndMakeVisible (b); b->textHeight = 11.0f; }
        scan.setTooltip ("Look for new plugins (pick the format) - plugins of any maker work in D4WN");
        scan.onClick = [this] {
            PopupMenu m;
            for (auto* fmt : formats.getFormats())
                if (fmt->canScanForPlugins())
                    m.addItem (fmt->getName(), [this, fmt] { scanner.scanFor (*fmt); });
            m.showMenuAsync (PopupMenu::Options().withTargetComponent (&scan));
        };
        clear.setTooltip ("Forget the whole list (SCAN finds them again)");
        clear.onClick = [this] { known.clear(); };
        openAll.setTooltip ("Open or close all folders");
        openAll.onClick = [this] {
            bool any = false;
            for (int i = 0; i < root.getNumSubItems(); ++i) any |= root.getSubItem (i)->isOpen();
            for (int i = 0; i < root.getNumSubItems(); ++i) root.getSubItem (i)->setOpen (! any);
        };
        tree.setRootItem (&root);
        tree.setRootItemVisible (false);
        tree.setDefaultOpenness (false);
        tree.setColour (TreeView::backgroundColourId, theme::BG);
        tree.setIndentSize (18);
        addAndMakeVisible (tree);
        known.addChangeListener (this);
        rebuild();
    }
    ~PluginFolders() override { known.removeChangeListener (this); tree.setRootItem (nullptr); }

    struct Row : TreeViewItem
    {
        Row (PluginFolders& o, String m, PluginDescription d, int n) : owner (o), maker (std::move (m)), desc (std::move (d)), count (n) {}
        bool mightContainSubItems() override { return count > 0; }
        int getItemHeight() const override { return count > 0 ? 28 : 22; }
        String getUniqueName() const override { return count > 0 ? "m:" + maker : desc.createIdentifierString(); }
        void paintOpenCloseButton (Graphics& g, const Rectangle<float>& area, Colour, bool) override
        {
            Path p;
            auto c = area.getCentre();
            if (isOpen()) p.addTriangle (c.x - 4, c.y - 2, c.x + 4, c.y - 2, c.x, c.y + 3);
            else          p.addTriangle (c.x - 2, c.y - 4, c.x - 2, c.y + 4, c.x + 3, c.y);
            g.setColour (isOpen() ? theme::GLOW : theme::DIM);
            g.fillPath (p);
        }
        void paintItem (Graphics& g, int w, int h) override
        {
            using namespace theme;
            auto r = Rectangle<float> (0, 0, (float) w, (float) h);
            if (count > 0)
            {
                print (g, maker.toUpperCase(), r.withTrimmedLeft (4), Justification::centredLeft, 12.5f, isOpen() ? GLOW : TEXT);
                print (g, String (count) + (count == 1 ? " plugin" : " plugins"), r.withTrimmedRight (8), Justification::centredRight, 10.5f, DIM);
            }
            else
            {
                if (isSelected()) { g.setColour (GLOW.withAlpha (0.12f)); g.fillRect (r); }
                print (g, desc.name, r.withTrimmedLeft (4), Justification::centredLeft, 11.5f, TEXT);
                print (g, String (desc.isInstrument ? "INSTRUMENT" : "EFFECT") + "   " + desc.pluginFormatName, r.withTrimmedRight (8), Justification::centredRight, 10.0f, DIM);
            }
        }
        void itemClicked (const MouseEvent& e) override
        {
            if (count > 0 && ! e.mods.isPopupMenu()) { setOpen (! isOpen()); return; }
            if (! e.mods.isPopupMenu()) return;
            PopupMenu m;
            auto& o = owner;
            if (count > 0)
            {
                const String mk = maker;
                m.addItem ("Remove all from " + mk, [&o, mk] {
                    for (auto& d : o.known.getTypes()) if (o.makerOf (d) == mk) o.known.removeType (d);
                });
            }
            else
            {
                const PluginDescription d = desc;
                m.addItem ("Remove from the list", [&o, d] { o.known.removeType (d); });
                m.addItem ("Scan again", [&o, d] {
                    for (auto* fmt : o.formats.getFormats())
                        if (fmt->getName() == d.pluginFormatName) o.scanner.scanFor (*fmt, { d.fileOrIdentifier });
                });
            }
            m.showMenuAsync ({});
        }
        PluginFolders& owner;
        String maker;
        PluginDescription desc;
        int count;
    };
    struct Root : TreeViewItem { bool mightContainSubItems() override { return true; } };

    String makerOf (const PluginDescription& d) const
    {
        auto m = d.manufacturerName.trim();
        return m.isEmpty() ? String ("UNKNOWN MAKER") : m.toUpperCase();   /* "Arturia" and "ARTURIA" are one folder */
    }
    void rebuild()
    {
        auto state = tree.getOpennessState (true);
        root.clearSubItems();
        std::map<String, Array<PluginDescription>> byMaker;
        for (auto& d : known.getTypes()) byMaker[makerOf (d)].add (d);
        StringArray makers;
        for (auto& [m, _] : byMaker) makers.add (m);
        makers.sortNatural();
        for (auto& m : makers)
        {
            auto& list = byMaker[m];
            std::sort (list.begin(), list.end(), [] (auto& a, auto& b) { return a.name.compareNatural (b.name) < 0; });
            auto* folder = new Row (*this, m, {}, list.size());
            for (auto& d : list) folder->addSubItem (new Row (*this, m, d, 0));
            root.addSubItem (folder);
        }
        if (state != nullptr) tree.restoreOpennessState (*state, true);
        total = known.getNumTypes();
        repaint();
    }
    void changeListenerCallback (ChangeBroadcaster*) override { rebuild(); }
    void paint (Graphics& g) override
    {
        g.fillAll (theme::BG);
        theme::print (g, String (total) + " plugins from " + String (root.getNumSubItems()) + " makers  |  right-click: remove",
                      getLocalBounds().reduced (12, 10).removeFromTop (30).withTrimmedLeft (420).toFloat(), Justification::centredLeft, 10.5f, theme::DIM);
    }
    void resized() override
    {
        auto r = getLocalBounds().reduced (12, 10);
        auto top = r.removeFromTop (30);
        scan.setBounds (top.removeFromLeft (150)); top.removeFromLeft (6);
        clear.setBounds (top.removeFromLeft (120)); top.removeFromLeft (6);
        openAll.setBounds (top.removeFromLeft (130));
        r.removeFromTop (8);
        tree.setBounds (r);
        scanner.setBounds (0, 0, 10, 10);
    }
    AudioPluginFormatManager& formats;
    KnownPluginList& known;
    PluginListComponent scanner;
    CapButton scan { "SCAN FOR NEW", 401 }, clear { "REMOVE ALL", 402 }, openAll { "OPEN / CLOSE ALL", 403 };
    TreeView tree;
    Root root;
    int total = 0;
};
}

std::unique_ptr<Component> makePluginFolders (te::Engine& e, const File& dead)
{
    auto& pm = e.getPluginManager();
    return std::make_unique<PluginFolders> (pm.pluginFormatManager, pm.knownPluginList, dead);
}

void MainView::scanPlugins()
{
    auto& pm = engine.getPluginManager();
    auto dead = Session::songsFolder().getChildFile ("Kit").getSiblingFile ("plugin-scan.crash");
    auto* list = new PluginFolders (pm.pluginFormatManager, pm.knownPluginList, dead);
    list->setSize (760, 560);
    DialogWindow::LaunchOptions o;
    o.content.setOwned (list);
    o.dialogTitle = "Plugins - by maker";
    o.dialogBackgroundColour = theme::COAT;
    o.resizable = true;
    o.useNativeTitleBar = true;
    o.launchAsync();
}

void MainView::audioSettings()
{
    auto* sel = new AudioDeviceSelectorComponent (engine.getDeviceManager().deviceManager, 0, 256, 0, 256, true, true, true, false);
    sel->setSize (560, 460);
    DialogWindow::LaunchOptions o;
    o.content.setOwned (sel);
    o.dialogTitle = "Audio and MIDI";
    o.dialogBackgroundColour = theme::COAT;
    o.useNativeTitleBar = true;
    o.launchAsync();
}

void MainView::HelpLine::timerCallback()
{
    String t;
    auto& d = Desktop::getInstance();
    if (auto* c = d.findComponentAt (d.getMousePosition()))
        for (auto* p = c; p != nullptr && t.isEmpty(); p = p->getParentComponent())
            if (auto* tc = dynamic_cast<TooltipClient*> (p)) t = tc->getTooltip();
    /* the controller's last word (a knob turned, a controller found) for a few seconds */
    if (auto* mv = findParentComponentOfClass<MainView>())
        if (mv->session.status.isNotEmpty() && Time::getMillisecondCounter() - mv->session.statusTime < 3500)
            t = mv->session.status;
    if (t != text) { text = t; repaint(); }
}

void MainView::HelpLine::paint (Graphics& g)
{
    g.fillAll (Colour (0xff0b0c0f));
    g.setColour (theme::LINE);
    g.drawHorizontalLine (0, 0, (float) getWidth());
    g.setColour (theme::GLOW);
    g.fillRect (10, 8, 5, 5);
    theme::print (g, text.isNotEmpty() ? text : String ("Space: play  |  R: record  |  F1-F5: workspaces  |  Ctrl+K: find anything  |  the bug button goes straight to the Discord"),
                  getLocalBounds().toFloat().withTrimmedLeft (24).withTrimmedRight (10), Justification::centredLeft, 11.5f, text.isNotEmpty() ? theme::TEXT.withAlpha (0.85f) : theme::DIM);
}
