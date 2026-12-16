/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz - D4WN */
/* Ctrl+K: type what you want, Enter does it. Every command, every instrument and effect, with its key next to it -
   so this is also the list of all shortcuts (?). Like Bitwig's and Ableton 12's search, but for doing things. */
#pragma once
#include "Theme.h"

class CommandPalette : public Component, private TextEditor::Listener, private KeyListener
{
public:
    struct Cmd { String name, key, group; std::function<void()> run; };

    CommandPalette (Array<Cmd> all, std::function<void()> close) : cmds (std::move (all)), onClose (std::move (close))
    {
        addAndMakeVisible (field);
        field.setFont (theme::font (17.0f));
        field.setTextToShowWhenEmpty ("Type: export, reverb, herzrasen, click, chords ...", theme::DIM);
        field.setColour (TextEditor::backgroundColourId, theme::dark (0xff0b0c0f));
        field.setColour (TextEditor::outlineColourId, theme::GLOW.withAlpha (0.5f));
        field.setColour (TextEditor::focusedOutlineColourId, theme::GLOW);
        field.addListener (this);
        field.addKeyListener (this);
        filter();
    }
    void visibilityChanged() override { if (isVisible()) field.grabKeyboardFocus(); }
    void parentHierarchyChanged() override { field.grabKeyboardFocus(); }

    void resized() override
    {
        box = getLocalBounds().withSizeKeepingCentre (jmin (680, getWidth() - 40), jmin (520, getHeight() - 80)).withY (90);
        field.setBounds (box.reduced (14).removeFromTop (38));
    }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0x99000000));
        g.setColour (theme::dark (0xff15171b));
        g.fillRoundedRectangle (box.toFloat(), 10.0f);
        g.setColour (theme::GLOW.withAlpha (0.35f));
        g.drawRoundedRectangle (box.toFloat().reduced (0.5f), 10.0f, 1.0f);
        auto list = box.reduced (14).withTrimmedTop (48);
        const int rows = list.getHeight() / rowH;
        top = jlimit (0, jmax (0, shown.size() - rows), jlimit (sel - rows + 1, sel, top));
        for (int i = 0; i < rows && top + i < shown.size(); ++i)
        {
            auto& c = cmds.getReference (shown[top + i]);
            auto r = list.removeFromTop (rowH).toFloat();
            if (top + i == sel) { g.setColour (theme::GLOW.withAlpha (0.18f)); g.fillRoundedRectangle (r, 5.0f); }
            theme::print (g, c.group, r.removeFromLeft (110).reduced (8, 0), Justification::centredLeft, 10.5f, theme::DIM);
            theme::print (g, c.key, r.removeFromRight (150).reduced (8, 0), Justification::centredRight, 11.5f, theme::GLOW.withAlpha (0.8f));
            theme::print (g, c.name, r.reduced (4, 0), Justification::centredLeft, 14.0f, top + i == sel ? theme::TEXT : theme::TEXT.withAlpha (0.8f));
        }
        if (shown.isEmpty()) theme::print (g, "Nothing with that name", list.toFloat(), Justification::centredTop, 13.0f, theme::DIM);
    }
    void mouseDown (const MouseEvent& e) override
    {
        if (! box.contains (e.getPosition())) { onClose(); return; }
        const int i = top + (e.y - (box.getY() + 14 + 48)) / rowH;
        if (e.y > box.getY() + 62 && isPositiveAndBelow (i, shown.size())) { sel = i; runSelected(); }
    }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override { sel = jlimit (0, jmax (0, shown.size() - 1), sel - (int) (w.deltaY * 12)); repaint(); }

private:
    Array<Cmd> cmds;
    Array<int> shown;
    std::function<void()> onClose;
    TextEditor field;
    Rectangle<int> box;
    int sel = 0, top = 0;
    static constexpr int rowH = 30;

    /* every word must appear somewhere in the name or the group; names that start with the text come first */
    void filter()
    {
        const auto words = StringArray::fromTokens (field.getText().toLowerCase(), " ", {});
        Array<std::pair<int, int>> scored;
        for (int i = 0; i < cmds.size(); ++i)
        {
            const auto hay = (cmds[i].name + " " + cmds[i].group + " " + cmds[i].key).toLowerCase();
            bool all = true;
            for (auto& w : words) all = all && hay.contains (w);
            if (! all) continue;
            const int score = words.isEmpty() ? 0 : (cmds[i].name.toLowerCase().startsWith (words[0]) ? 0 : 1);
            scored.add ({ score, i });
        }
        std::stable_sort (scored.begin(), scored.end(), [] (auto& a, auto& b) { return a.first < b.first; });
        shown.clear();
        for (auto& p : scored) shown.add (p.second);
        sel = 0; top = 0;
        repaint();
    }
    void runSelected()
    {
        if (! isPositiveAndBelow (sel, shown.size())) return;
        auto run = cmds[shown[sel]].run;
        onClose();          /* closes (deletes) this first */
        if (run) run();
    }
    void textEditorTextChanged (TextEditor&) override { filter(); }
    void textEditorReturnKeyPressed (TextEditor&) override { runSelected(); }
    void textEditorEscapeKeyPressed (TextEditor&) override { onClose(); }
    bool keyPressed (const KeyPress& k, Component*) override { return keyPressed (k); }
    bool keyPressed (const KeyPress& k) override
    {
        if (k == KeyPress::downKey) { sel = jmin (shown.size() - 1, sel + 1); repaint(); return true; }
        if (k == KeyPress::upKey) { sel = jmax (0, sel - 1); repaint(); return true; }
        if (k == KeyPress::escapeKey) { onClose(); return true; }
        return false;
    }
};
