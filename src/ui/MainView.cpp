/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
#include "Views.h"
#include "BugReport.h"

MainView::MainView (te::Engine& e) : session (e), engine (e), top (session), beat (session, *this), track (session, *this), mix (session, *this)
{
    addAndMakeVisible (top);
    addChildComponent (beat);
    addChildComponent (track);
    addChildComponent (mix);
    top.onView = [this] (int v) { setView (v); };
    top.onPlugins = [this] { scanPlugins(); };
    top.onSettings = [this] { audioSettings(); };
    top.onBug = [this] { reportBug(); };
    top.onSave = [this] { session.save(); };
    top.onOpen = [this] {
        chooser = std::make_unique<FileChooser> ("Open a song", Session::songsFolder(), "*.d4wn");
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this] (const FileChooser& f) {
            if (f.getResult().existsAsFile()) session.load (f.getResult());
        });
    };
    top.onMode = [this] { session.setMode (session.pro() ? Session::Mode::beginner : Session::Mode::pro); applyMode(); };
    top.onNew = [this] { session.newSong(); askMode(); };
    setWantsKeyboardFocus (true);
    setView (0);
    applyMode();
}

/* a new song starts with one question, nothing else: BEGINNER or PRO */
class StartCard : public Component
{
public:
    explicit StartCard (MainView& m) : main (m)
    {
        for (auto* b : { &beginner, &pro }) { addAndMakeVisible (b); b->textHeight = 22.0f; }
        beginner.onClick = [this] { pick (Session::Mode::beginner); };
        pro.onClick = [this] { pick (Session::Mode::pro); };
    }
    void paint (Graphics& g) override
    {
        using namespace theme;
        g.fillAll (Colour (0xd0000000));
        auto card = cardArea().toFloat();
        coat (g, card.toNearestInt(), getTopLevelComponent()->getLocalBounds(), 77);
        g.setColour (Colour (0xa0000000));
        g.drawRoundedRectangle (card, 6, 1.5f);
        glowText (g, "NEW SONG", card.withHeight (70).translated (0, 18), Justification::centred, 30.0f);
        print (g, "How do you want to work?", card.withHeight (30).translated (0, 86), Justification::centred, 15.0f, DIM);
        auto b = beginner.getBounds().toFloat(), p = pro.getBounds().toFloat();
        print (g, "Simple like a sketchbook: beats, instruments, record. Everything else stays out of the way.",
               b.translated (0, b.getHeight() + 8).withHeight (44), Justification::centredTop, 12.5f, DIM, 2);
        print (g, "Everything: inserts, routing, plugin manager, audio setup, every editor.",
               p.translated (0, p.getHeight() + 8).withHeight (44), Justification::centredTop, 12.5f, DIM, 2);
        print (g, "You can switch any time with the PRO button.", card.removeFromBottom (34), Justification::centred, 11.5f, DIM);
    }
    void resized() override
    {
        auto c = cardArea().reduced (40, 0);
        auto row = Rectangle<int> (c.getX(), cardArea().getY() + 140, c.getWidth(), 86);
        beginner.setBounds (row.removeFromLeft (row.getWidth() / 2).reduced (14, 0));
        pro.setBounds (row.reduced (14, 0));
    }
    void mouseDown (const MouseEvent&) override {}
private:
    MainView& main;
    CapButton beginner { "BEGINNER", 501 }, pro { "PRO", 502 };
    Rectangle<int> cardArea() const { return getLocalBounds().withSizeKeepingCentre (640, 340); }
    void pick (Session::Mode m)
    {
        main.session.setMode (m);
        main.applyMode();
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

void MainView::askMode()
{
    startCard = std::make_unique<StartCard> (*this);
    addAndMakeVisible (*startCard);
    startCard->setBounds (getLocalBounds());
}

void MainView::applyMode()
{
    top.applyMode();
    beat.repaint(); track.repaint(); mix.repaint();
    session.changed();
}

MainView::~MainView()
{
    session.edit->getTransport().stop (false, true);
}

void MainView::setView (int v)
{
    top.view = v;
    beat.setVisible (v == 0);
    track.setVisible (v == 1);
    mix.setVisible (v == 2);
    top.repaint();
}

void MainView::paint (Graphics& g) { g.fillAll (theme::BG); }

void MainView::resized()
{
    auto r = getLocalBounds();
    top.setBounds (r.removeFromTop (66));
    for (Component* c : { (Component*) &beat, (Component*) &track, (Component*) &mix })
        c->setBounds (r);
    if (startCard) startCard->setBounds (getLocalBounds());
    if (bugCard) bugCard->setBounds (getLocalBounds());
}

bool MainView::keyPressed (const KeyPress& k)
{
    if (k == KeyPress::spaceKey) { session.togglePlay(); return true; }
    if (k == KeyPress::F1Key) { setView (0); return true; }
    if (k == KeyPress::F2Key) { setView (1); return true; }
    if (k == KeyPress::F3Key) { setView (2); return true; }
    if (k.getTextCharacter() == 'r' && ! k.getModifiers().isAnyModifierKeyDown()) { session.toggleRecord(); return true; }
    if (k == KeyPress ('s', ModifierKeys::commandModifier, 0)) { session.save(); return true; }
    if (k == KeyPress ('z', ModifierKeys::commandModifier, 0)) { session.edit->getUndoManager().undo(); return true; }
    if (k == KeyPress ('z', ModifierKeys::commandModifier | ModifierKeys::shiftModifier, 0)
        || k == KeyPress ('y', ModifierKeys::commandModifier, 0)) { session.edit->getUndoManager().redo(); return true; }
    return false;
}

/* our own plugins first, then the built-in synth, then everything else */
void MainView::showInstrumentMenu (std::function<void (const PluginDescription*)> picked)
{
    auto swtd = session.swtdInstruments(), other = session.otherInstruments();
    PopupMenu m;
    m.addSectionHeader ("SWTD INSTRUMENTS");
    if (swtd.isEmpty()) m.addItem ("Find plugins...", [this] { scanPlugins(); });
    for (auto& d : swtd) m.addItem (d.name, [picked, d] { picked (&d); });
    m.addSectionHeader ("BUILT-IN");
    m.addItem ("4OSC synth", [picked] { picked (nullptr); });
    m.addItem ("Audio track (mic, guitar, hardware synth)", [this] { session.addAudioTrack(); });
    if (! other.isEmpty())
    {
        PopupMenu sub;
        for (auto& d : other) sub.addItem (d.name + "  (" + d.manufacturerName + ")", [picked, d] { picked (&d); });
        m.addSubMenu ("Other instruments", sub);
    }
    m.showMenuAsync ({});
}

void MainView::showEffectMenu (std::function<void (const PluginDescription&)> picked)
{
    auto swtd = session.swtdEffects(), other = session.otherEffects();
    PopupMenu m;
    m.addSectionHeader ("SWTD EFFECTS");
    if (swtd.isEmpty()) m.addItem ("Find plugins...", [this] { scanPlugins(); });
    for (auto& d : swtd) m.addItem (d.name, [picked, d] { picked (d); });
    if (! other.isEmpty())
    {
        PopupMenu sub;
        for (auto& d : other) sub.addItem (d.name + "  (" + d.manufacturerName + ")", [picked, d] { picked (d); });
        m.addSubMenu ("Other effects", sub);
    }
    m.showMenuAsync ({});
}

void MainView::scanPlugins()
{
    auto& pm = engine.getPluginManager();
    auto dead = Session::songsFolder().getChildFile ("Kit").getSiblingFile ("plugin-scan.crash");
    auto* list = new PluginListComponent (pm.pluginFormatManager, pm.knownPluginList, dead, nullptr, true);
    list->setSize (760, 520);
    DialogWindow::LaunchOptions o;
    o.content.setOwned (list);
    o.dialogTitle = "Plugins - press Options > Scan for new plugins";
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
