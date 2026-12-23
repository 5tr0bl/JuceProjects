/*
  ==============================================================================

    BarRangeSheet.h
    Created: 22 Aug 2025 9:32:13pm
    Author:  Micha

    UI for one bar range: owns a TabOverview with Notes / Guitar / Bass tabs.
    The data lives in the processor (BarRangeSheetData). This component only
    displays it and reports edits via onContentChanged, so the owner (Notepad)
    can write them back.

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "TabOverview.h"

class BarRangeSheet : public juce::Component
{
public:
    BarRangeSheet() : startBar(0), endBar(std::nullopt)
    {
        content.notesEditor.setText(getDefaultTextEditorText(), false);

        content.notesEditor.onTextChange = [this] { notifyContentChanged(); };
        content.guitarView.onTextChange  = [this] { notifyContentChanged(); };
        content.bassView.onTextChange    = [this] { notifyContentChanged(); };

		addAndMakeVisible(content);
    }

	BarRangeSheet(int startBar, std::optional<int> endBar) : BarRangeSheet()
	{
		this->startBar = startBar;
		this->endBar = endBar;
	}

    ~BarRangeSheet() override {}

    void resized() override
    {
        content.setBounds(getLocalBounds());

        // Scale the text with the sheet (and so with the window). Use the smaller of both ratios,
        // so a very wide but low window doesn't blow the font up beyond what fits vertically.
        // Rounded to steps of 0.05, so dragging the window doesn't re-layout the text on every pixel.
        const float scale = juce::jmin(static_cast<float>(getWidth()) / referenceWidth,
                                       static_cast<float>(getHeight()) / referenceHeight);
        const float rounded = std::round(scale * 20.0f) / 20.0f;
        content.setFontScale(juce::jlimit(minFontScale, maxFontScale, rounded));
    }

    // Set all content without triggering onContentChanged
    void setContent(const juce::String& notes, const juce::String& guitarTab, const juce::String& bassTab)
    {
        content.notesEditor.setText(notes, false);
        content.guitarView.setText(guitarTab);
        content.bassView.setText(bassTab);
    }

    juce::String getNotesText() const     { return content.notesEditor.getText(); }
    juce::String getGuitarTabText() const { return content.guitarView.getText(); }
    juce::String getBassTabText() const   { return content.bassView.getText(); }

    // Which of the Notes / Guitar / Bass tabs is shown
    int getSelectedTab() const { return content.getCurrentTabIndex(); }
    void setSelectedTab(int index) { content.setCurrentTabIndex(index, false); }

    // Called whenever the user edits any of the tabs
    std::function<void()> onContentChanged;

    int startBar;
    std::optional<int> endBar;

	// Returns the default text for a new BarRangeSheet's notes
    static juce::String getDefaultTextEditorText()
    {
        return "Enter your notes here...";
    }

    // Returns a text for the end bar displayed in a BarRangeLabel
	juce::String getBarRangeEndText() const
	{
		return endBar.has_value() ? juce::String(endBar.value()) : "End";
	}

private:
    // Sheet size at the default 400x300 window (see Notepad::resized()): font scale 1.0
    static constexpr float referenceWidth = 388.0f, referenceHeight = 216.0f;
    static constexpr float minFontScale = 0.8f, maxFontScale = 3.0f;

    void notifyContentChanged()
    {
        if (onContentChanged)
            onContentChanged();
    }

    TabOverview content;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BarRangeSheet)
};
