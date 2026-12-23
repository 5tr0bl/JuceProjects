/*
  ==============================================================================

    TabulatureView.h
    Created: 30 Dec 2025 3:30:40pm
    Author:  mst

    Version 1 of the tablature view: a monospaced TextEditor with one line per
    string. Will be replaced by a grid-based editor later; keep the public
    interface (getText/setText/onTextChange) so callers don't need to change.

    All edits go through a TabModel, which keeps every line the same length
    (see TabModel.h for the editing rules). The TextEditor only displays the
    model's text and provides caret, selection and scrolling.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "TabModel.h"

class TabulatureView : public juce::Component
{
public:
    // Default constructor which calls the explicit constructor below
    TabulatureView() : TabulatureView(6) {}

    explicit TabulatureView(int numLines) : lineCount(numLines), model(numLines), tabulatureEditor(*this)
    {
        // User-editable text editor
        // No word wrap: a wrapped string line would break the column alignment, so scroll horizontally instead
        tabulatureEditor.setMultiLine(true, false);
        tabulatureEditor.setReturnKeyStartsNewLine(false);
        tabulatureEditor.setCaretVisible(true);
        tabulatureEditor.setScrollbarsShown(true);

        tabulatureEditor.setFont(makeFont(baseFontHeight));
        tabulatureEditor.setText(model.toText(), false);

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

    juce::String getText() const { return model.toText(); }

    // Normalizes the text (equal line lengths). Doesn't trigger onTextChange.
    void setText(const juce::String& newText)
    {
        model.setText(newText);
        tabulatureEditor.setText(model.toText(), false);
    }

    // Called whenever the user edits the tablature
    std::function<void()> onTextChange;

    // Returns the default (empty) tablature text with one line per string
    static juce::String getDefaultTextEditorText(int numLines)
    {
        return TabModel::getDefaultText(numLines);
    }

private:
    // Routes every way of changing the text to the owner's TabModel:
    // - typing, paste and cut arrive in insertTextAtCaret()
    // - Backspace/Delete would also end up there (JUCE implements them as "select one char, then cut"),
    //   which can't be told apart from cutting a 1-char selection, so they are caught in keyPressed() first.
    // Caret movement, selection, copy and select-all stay with juce::TextEditor.
    class TabTextEditor : public juce::TextEditor
    {
    public:
        explicit TabTextEditor(TabulatureView& ownerView) : owner(ownerView) {}

        void insertTextAtCaret(const juce::String& text) override
        {
            owner.handleTextInput(text);
        }

        bool keyPressed(const juce::KeyPress& key) override
        {
            if (key.isKeyCode(juce::KeyPress::backspaceKey))
            {
                owner.handleBackspace();
                return true;
            }

            // Shift+Delete is "cut" on Windows; leave that to the base class (ends up in insertTextAtCaret)
            if (key.isKeyCode(juce::KeyPress::deleteKey) && !key.getModifiers().isShiftDown())
            {
                owner.handleDelete();
                return true;
            }

            return juce::TextEditor::keyPressed(key);
        }

    private:
        TabulatureView& owner;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TabTextEditor)
    };

    void handleTextInput(const juce::String& text)
    {
        const auto selection = tabulatureEditor.getHighlightedRegion();
        if (!selection.isEmpty())
            model.clearCells(selection.getStart(), selection.getEnd());

        // Map the caret before any column gets inserted, as that changes the mapping
        const auto cell = model.caretToCell(selection.getStart());
        int col = cell.col;

        for (auto p = text.getCharPointer(); !p.isEmpty();)
        {
            const auto ch = p.getAndAdvance();
            if (ch >= ' ') // ignore line breaks and tabs, e.g. in pasted text
                col = model.typeCharacter(cell.line, col, ch);
        }

        applyModel(model.cellToCaret(cell.line, col));
    }

    void handleBackspace()
    {
        const auto selection = tabulatureEditor.getHighlightedRegion();
        if (!selection.isEmpty())
        {
            model.clearCells(selection.getStart(), selection.getEnd());
            applyModel(selection.getStart());
            return;
        }

        const auto cell = model.caretToCell(tabulatureEditor.getCaretPosition());
        const int col = model.backspace(cell.line, cell.col);
        applyModel(model.cellToCaret(cell.line, col));
    }

    void handleDelete()
    {
        const auto selection = tabulatureEditor.getHighlightedRegion();
        if (!selection.isEmpty())
        {
            model.clearCells(selection.getStart(), selection.getEnd());
            applyModel(selection.getStart());
            return;
        }

        const auto cell = model.caretToCell(tabulatureEditor.getCaretPosition());
        const int col = model.deleteForward(cell.line, cell.col);
        applyModel(model.cellToCaret(cell.line, col));
    }

    // Shows the model's text, places the caret and reports the change.
    // Note: setText() isn't recorded by the TextEditor's undo manager, so Ctrl+Z does nothing here (yet).
    void applyModel(int newCaretPosition)
    {
        const auto newText = model.toText();
        const bool changed = newText != tabulatureEditor.getText();

        tabulatureEditor.setText(newText, false);
        tabulatureEditor.setCaretPosition(newCaretPosition);

        if (changed && onTextChange)
            onTextChange();
    }

    // Monospaced, so the columns of all strings line up
    static juce::Font makeFont(float height)
    {
        return juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), height, juce::Font::plain));
    }

    int lineCount;
    TabModel model;
    TabTextEditor tabulatureEditor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TabulatureView)
};
