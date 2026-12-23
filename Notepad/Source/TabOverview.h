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

    juce::TextEditor notesEditor;
    TabulatureView guitarView { 6 };
    TabulatureView bassView { 4 };

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TabOverview)
};
