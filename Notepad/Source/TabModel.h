/*
  ==============================================================================

    TabModel.h

    Tablature as a grid of characters: one line per string, and all lines
    always have the same length. Each column is one time step.

    Editing rules (the only operations that change the line length are the
    column operations, and they always act on all strings at once):
      - A note character (digit, h, p, /, b, x, ...) overwrites the cell.
        Typing on a bar line or past the closing bar first inserts a '-' column.
      - Space inserts a '-' column, '|' inserts a bar-line column.
      - Backspace/Delete turn the cell back into '-'. On an all-'-' column or
        an all-'|' column they remove the whole column.
      - A leading and a trailing column of '|' are the frame: never
        overwritten or removed.

    Pure data, no UI. The grid-based editor that will replace the TextEditor
    in TabulatureView is meant to reuse these operations.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class TabModel
{
public:
    static constexpr juce::juce_wchar emptyCell = '-';
    static constexpr juce::juce_wchar barLine = '|';

    struct Cell
    {
        int line;
        int col;
    };

    explicit TabModel(int numStringsToUse) : numStrings(juce::jmax(1, numStringsToUse))
    {
        setText(getDefaultText(numStrings));
    }

    // An empty tab: "|---|" for every string
    static juce::String getDefaultText(int numStrings)
    {
        juce::StringArray defaultLines;
        for (int i = 0; i < numStrings; ++i)
            defaultLines.add("|---|");
        return defaultLines.joinIntoString("\n");
    }

    //==============================================================================
    // Text conversion

    // Parses one line per string. Missing lines are added, extra lines are dropped and
    // short lines are padded with '-', so that all lines end up with the same length.
    void setText(const juce::String& text)
    {
        const auto parsed = juce::StringArray::fromLines(text);

        lines.clear();
        int maxLength = 0;
        for (int i = 0; i < numStrings; ++i)
        {
            lines.add(i < parsed.size() ? parsed[i] : juce::String());
            maxLength = juce::jmax(maxLength, lines[i].length());
        }

        if (maxLength == 0)
        {
            setText(getDefaultText(numStrings));
            return;
        }

        for (auto& line : lines)
            line = line.paddedRight(emptyCell, maxLength);

        length = maxLength;
    }

    juce::String toText() const { return lines.joinIntoString("\n"); }

    int getNumStrings() const noexcept { return numStrings; }
    int getLength() const noexcept     { return length; }

    //==============================================================================
    // Mapping between a caret index in toText() and a cell.
    // Every line is length chars plus a '\n', so this is plain arithmetic.
    // col == length means "at the end of the line" (behind the last character).

    Cell caretToCell(int caretIndex) const
    {
        const int lineWidth = length + 1;
        const int index = juce::jlimit(0, numStrings * lineWidth - 1, caretIndex);
        return { index / lineWidth, index % lineWidth };
    }

    int cellToCaret(int line, int col) const
    {
        return line * (length + 1) + juce::jlimit(0, length, col);
    }

    //==============================================================================
    // Low-level grid operations

    juce::juce_wchar getCell(int line, int col) const
    {
        return isInside(line, col) ? lines[line][col] : juce::juce_wchar(0);
    }

    void setCell(int line, int col, juce::juce_wchar ch)
    {
        if (!isInside(line, col))
            return;

        auto& s = lines.getReference(line);
        s = s.substring(0, col) + juce::String::charToString(ch) + s.substring(col + 1);
    }

    // Inserts a column filled with ch before col (col == length appends)
    void insertColumn(int col, juce::juce_wchar ch)
    {
        col = juce::jlimit(0, length, col);
        const auto cell = juce::String::charToString(ch);

        for (auto& s : lines)
            s = s.substring(0, col) + cell + s.substring(col);

        ++length;
    }

    void removeColumn(int col)
    {
        if (col < 0 || col >= length)
            return;

        for (auto& s : lines)
            s = s.substring(0, col) + s.substring(col + 1);

        --length;
    }

    bool isColumnAll(int col, juce::juce_wchar ch) const
    {
        if (col < 0 || col >= length)
            return false;

        for (const auto& s : lines)
            if (s[col] != ch)
                return false;

        return true;
    }

    bool isColumnEmpty(int col) const { return isColumnAll(col, emptyCell); }

    // The leading/trailing bar-line columns of the "|---|" frame
    bool hasLeftFrame() const  { return isColumnAll(0, barLine); }
    bool hasRightFrame() const { return length > 1 && isColumnAll(length - 1, barLine); }

    bool isFrameColumn(int col) const
    {
        return (col == 0 && hasLeftFrame()) || (col == length - 1 && hasRightFrame());
    }

    //==============================================================================
    // Editing operations. Each takes the caret position as (line, col) and returns
    // the caret column afterwards (the line never changes).

    int typeCharacter(int line, int col, juce::juce_wchar ch)
    {
        col = clampToEditableInsertPosition(col);

        if (ch == ' ')
        {
            insertColumn(col, emptyCell);
            return col + 1;
        }

        if (ch == barLine)
        {
            insertColumn(col, barLine);
            return col + 1;
        }

        // Note: overwrite. Bar lines (including the closing one) are never overwritten,
        // so make room in front of them first.
        if (col >= length || getCell(line, col) == barLine)
            insertColumn(col, emptyCell);

        setCell(line, col, ch);
        return col + 1;
    }

    int backspace(int line, int col)
    {
        // At the end of the line, behave as if the caret was in front of the closing bar
        if (col >= length && hasRightFrame())
            col = length - 1;

        if (col <= 0 || isFrameColumn(col - 1))
            return col;

        return clearOrRemove(line, col - 1);
    }

    int deleteForward(int line, int col)
    {
        if (col >= length || isFrameColumn(col))
            return col;

        clearOrRemove(line, col);
        return col;
    }

    // Clears the cells between two caret indices (a TextEditor selection) to '-'.
    // Frame and bar-line cells are kept, so bar lines don't get broken up.
    void clearCells(int fromCaret, int toCaret)
    {
        for (int i = fromCaret; i < toCaret; ++i)
        {
            const auto cell = caretToCell(i);
            if (cell.col < length && !isFrameColumn(cell.col) && getCell(cell.line, cell.col) != barLine)
                setCell(cell.line, cell.col, emptyCell);
        }
    }

private:
    bool isInside(int line, int col) const
    {
        return line >= 0 && line < numStrings && col >= 0 && col < length;
    }

    // Keeps insert/overwrite positions inside the frame
    int clampToEditableInsertPosition(int col) const
    {
        if (col <= 0 && hasLeftFrame())
            col = 1;
        if (col >= length && hasRightFrame())
            col = length - 1;
        return juce::jlimit(0, length, col);
    }

    // Removes the column if it holds nothing on any string (or is a bar line),
    // otherwise clears just this string's cell. Returns col.
    int clearOrRemove(int line, int col)
    {
        if (isColumnEmpty(col) || isColumnAll(col, barLine))
            removeColumn(col);
        else
            setCell(line, col, emptyCell);

        return col;
    }

    int numStrings;
    int length = 0;
    juce::StringArray lines;
};
