/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
*/
class NotepadAudioProcessor  : public juce::AudioProcessor
                            #if JucePlugin_Enable_ARA
                             , public juce::AudioProcessorARAExtension
                            #endif
{
public:
    //==============================================================================
    NotepadAudioProcessor();
    ~NotepadAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // const always better for getters
    // noexcept safe here, as atomic operation will not throw exception
	int getBarCount() const noexcept { return barCount.load(); }
	bool getIsPlaying() const noexcept { return isPlaying.load(); }

    struct BarRangeSheetData {
        int startBar;
        std::optional<int> endBar;
        juce::String barRangeHeader;
        juce::String text;       // "Notes" tab
        juce::String guitarTab;  // "Guitar" tab, one line per string (6)
        juce::String bassTab;    // "Bass" tab, one line per string (4)
    };

    // The only place that defines what a new, empty sheet contains (notes placeholder, empty tabs).
    // Use it everywhere a sheet is created, so no field is forgotten.
    static BarRangeSheetData createDefaultSheetData(int startBar, std::optional<int> endBar);

    // Version of the XML state format written by getStateInformation.
    // 1: added guitarTab/bassTab (states without a version attribute are 0: notes only)
    static constexpr int stateFormatVersion = 1;
    std::vector<BarRangeSheetData> barRangeSheetData;

	// Returns a text for the end bar displayed in a BarRangeLabel.
	// Used in both Processor and Editor. 
    inline juce::String getEndBarText(const std::optional<int> endBar)
    {
		return endBar.has_value() ? juce::String(endBar.value()) : "End";
    }

	//const int DEFAULT_END_BAR = -1; // Default end bar for new sheets

    // Editor window size. Lives here because the editor is destroyed when the window closes.
    // Atomic, as some hosts call getStateInformation from a non-message thread.
    static constexpr int defaultEditorWidth = 400, defaultEditorHeight = 300;
    int getEditorWidth() const noexcept  { return editorWidth.load(); }
    int getEditorHeight() const noexcept { return editorHeight.load(); }
    void setEditorSize(int width, int height) noexcept { editorWidth.store(width); editorHeight.store(height); }

    // Incremented every time setStateInformation loads new sheet data (preset load, undo, ...).
    // Notepad polls it from its timer and rebuilds its sheets when it changes, so an open editor
    // never shows (or writes back into) stale sheets.
    int getStateVersion() const noexcept { return stateVersion.load(); }

private:
    std::atomic<int> stateVersion { 0 };
    std::atomic<int> editorWidth { defaultEditorWidth };
    std::atomic<int> editorHeight { defaultEditorHeight };

    //==============================================================================
    std::atomic<int> barCount;
	std::atomic<bool> isPlaying;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NotepadAudioProcessor)
};
