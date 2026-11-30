#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include "Worker.h"

class TubeGrabProcessor : public juce::AudioProcessor,
                          private juce::AsyncUpdater
{
public:
    TubeGrabProcessor();
    ~TubeGrabProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "TubeGrab"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==============================================================================
    // Всё ниже — только с message thread
    Worker worker;

    juce::File outputDir;
    Worker::Format format = Worker::Format::wav;

    const juce::Array<juce::File>& getHistory() const { return history; }
    int getHistoryVersion() const { return historyVersion; }
    void removeFromHistory (int index);

    bool startPreview (const juce::File&);
    void stopPreview();
    bool isPreviewPlaying() const { return transport.isPlaying(); }
    juce::File getPreviewFile() const { return previewFile; }

    static juce::File defaultOutputDir();

private:
    void handleAsyncUpdate() override;
    void addToHistory (const juce::File&);

    juce::Array<juce::File> history; // новые сверху
    int historyVersion = 0;

    juce::AudioFormatManager formatManager;
    juce::TimeSliceThread readAheadThread { "TubeGrab read-ahead" };
    juce::AudioTransportSource transport;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    juce::File previewFile;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TubeGrabProcessor)
};
