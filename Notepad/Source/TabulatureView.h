/*
  ==============================================================================

    TabulatureView.h
    Created: 30 Dec 2025 3:30:40pm
    Author:  mst

    Version 1 of the tablature view: a monospaced TextEditor with one line per
    string. Will be replaced by a grid-based editor later; keep the public
    interface (getText/setText/onTextChange) so callers don't need to change.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class TabulatureView : public juce::Component
{
public:
    // Default constructor which calls the explicit constructor below
    TabulatureView() : TabulatureView(6) {}

    explicit TabulatureView(int numLines) : lineCount(numLines)
    {
        // User-editable text editor
        tabulatureEditor.setMultiLine(true);
        tabulatureEditor.setReturnKeyStartsNewLine(false);
        tabulatureEditor.setCaretVisible(true);
        tabulatureEditor.setScrollbarsShown(true);

        // Monospaced, so the columns of all strings line up
        tabulatureEditor.setFont(juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(),
                                                              14.0f, juce::Font::plain)));
        tabulatureEditor.setText(getDefaultTextEditorText(lineCount), false);

        tabulatureEditor.onTextChange = [this]
            {
                if (onTextChange)
                    onTextChange();
            };

        addAndMakeVisible(tabulatureEditor);
    }

    ~TabulatureView() override = default;

    void resized() override
    {
        tabulatureEditor.setBounds(getLocalBounds());
    }

    int getLineCount() const noexcept { return lineCount; }

    juce::String getText() const { return tabulatureEditor.getText(); }

    // Doesn't trigger onTextChange
    void setText(const juce::String& newText) { tabulatureEditor.setText(newText, false); }

    // Called whenever the user edits the tablature
    std::function<void()> onTextChange;

    // Returns the default (empty) tablature text with one line per string
    static juce::String getDefaultTextEditorText(int numLines)
    {
        juce::String text = "|---|";

        for (int i = 1; i < numLines; i++)
            text << "\n|---|";

        return text;
    }

private:
    int lineCount;

    juce::TextEditor tabulatureEditor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TabulatureView)
};
