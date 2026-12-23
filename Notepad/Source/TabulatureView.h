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
        tabulatureEditor.setFont(makeFont(baseFontHeight));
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

    // Font height at scale 1.0 (default window size)
    static constexpr float baseFontHeight = 14.0f;

    // Scales the font of the existing and future text, relative to baseFontHeight
    void setFontScale(float scale)
    {
        tabulatureEditor.applyFontToAllText(makeFont(baseFontHeight * scale));
    }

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
    // Monospaced, so the columns of all strings line up
    static juce::Font makeFont(float height)
    {
        return juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), height, juce::Font::plain));
    }

    int lineCount;

    juce::TextEditor tabulatureEditor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TabulatureView)
};
