/*
  ==============================================================================

    TabView.h
    Created: 30 Dec 2025 2:36:42pm
    Author:  Micha Strobl

    The content of one BarRangeSheet: a juce::TabbedComponent with the tabs
    Notes (plain text), Guitar (6-string tab) and Bass (4-string tab).

    The tab contents are members of this class (the TabbedComponent doesn't
    own them, deleteComponentWhenNotNeeded = false). Each BarRangeSheet owns
    one TabOverview.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "TabulatureView.h"

class TabOverview : public juce::TabbedComponent
{
public:
    enum TabIndex { notesTab = 0, guitarTab, bassTab };

    TabOverview() : juce::TabbedComponent(juce::TabbedButtonBar::TabsAtTop)
    {
        notesEditor.setMultiLine(true);
        notesEditor.setReturnKeyStartsNewLine(true);
        notesEditor.setCaretVisible(true);
        notesEditor.setScrollbarsShown(true);
        notesEditor.setFont(juce::Font(juce::FontOptions(notesBaseFontHeight)));

        const auto tabColour = getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId);

        addTab("Notes",  tabColour, &notesEditor, false, notesTab);
        addTab("Guitar", tabColour, &guitarView,  false, guitarTab);
        addTab("Bass",   tabColour, &bassView,    false, bassTab);
    }

    ~TabOverview() override
    {
        // Remove the tabs while their content components (members) still exist
        clearTabs();
    }

    // Scales the text of all three tabs. 1.0 = default window size.
    void setFontScale(float scale)
    {
        if (scale == fontScale)
            return; // applyFontToAllText re-lays out all text, so skip it when nothing changes

        fontScale = scale;
        notesEditor.applyFontToAllText(juce::Font(juce::FontOptions(notesBaseFontHeight * scale)));
        guitarView.setFontScale(scale);
        bassView.setFontScale(scale);
    }

    juce::TextEditor notesEditor;
    TabulatureView guitarView { 6 };
    TabulatureView bassView { 4 };

private:
    // Notes font height at scale 1.0 (JUCE's TextEditor default)
    static constexpr float notesBaseFontHeight = 15.0f;

    float fontScale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TabOverview)
};
