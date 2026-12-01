#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr int maxHistory = 50;
}

TubeGrabProcessor::TubeGrabProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      outputDir (defaultOutputDir())
{
    formatManager.registerBasicFormats();
    readAheadThread.startThread();

    // Вызывается из рабочего потока; AsyncUpdater переносит обработку на message thread
    worker.onFileCompleted = [this] { triggerAsyncUpdate(); };
}

TubeGrabProcessor::~TubeGrabProcessor()
{
    worker.onFileCompleted = nullptr;
    cancelPendingUpdate();
    transport.setSource (nullptr);
    readerSource.reset();
    readAheadThread.stopThread (2000);
}

juce::File TubeGrabProcessor::defaultOutputDir()
{
   #if JUCE_MAC
    // ~/Music не требует разрешения на доступ к «Документам» (TCC) у хоста
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("TubeGrab");
   #else
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("TubeGrab");
   #endif
}

//==============================================================================
void TubeGrabProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    transport.prepareToPlay (samplesPerBlock, sampleRate);
}

void TubeGrabProcessor::releaseResources()
{
    transport.releaseResources();
}

bool TubeGrabProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void TubeGrabProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // Предпрослушка скачанного файла. AudioTransportSource сам ресемплирует
    // и читает с диска в отдельном потоке (readAheadThread).
    juce::AudioSourceChannelInfo info (&buffer, 0, buffer.getNumSamples());
    transport.getNextAudioBlock (info);
}

//==============================================================================
bool TubeGrabProcessor::startPreview (const juce::File& file)
{
    stopPreview();

    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));

    if (reader == nullptr)
        return false;

    const auto fileSampleRate = reader->sampleRate;
    auto newSource = std::make_unique<juce::AudioFormatReaderSource> (reader.release(), true);

    transport.setSource (newSource.get(), 1 << 15, &readAheadThread, fileSampleRate, 2);
    readerSource = std::move (newSource);
    previewFile = file;

    transport.setPosition (0.0);
    transport.start();
    return true;
}

void TubeGrabProcessor::stopPreview()
{
    transport.stop();
    transport.setSource (nullptr);
    readerSource.reset();
    previewFile = juce::File();
}

//==============================================================================
void TubeGrabProcessor::handleAsyncUpdate()
{
    for (auto& f : worker.popCompletedFiles())
        addToHistory (f);
}

void TubeGrabProcessor::addToHistory (const juce::File& f)
{
    history.removeAllInstancesOf (f);
    history.insert (0, f);

    while (history.size() > maxHistory)
        history.removeLast();

    ++historyVersion;
}

void TubeGrabProcessor::removeFromHistory (int index)
{
    if (juce::isPositiveAndBelow (index, history.size()))
    {
        if (history[index] == previewFile)
            stopPreview();

        history.remove (index);
        ++historyVersion;
    }
}

//==============================================================================
void TubeGrabProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree state ("TubeGrab");
    state.setProperty ("outputDir", outputDir.getFullPathName(), nullptr);
    state.setProperty ("format", (int) format, nullptr);

    juce::ValueTree hist ("History");

    for (auto& f : history)
    {
        juce::ValueTree item ("Item");
        item.setProperty ("path", f.getFullPathName(), nullptr);
        hist.appendChild (item, nullptr);
    }

    state.appendChild (hist, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void TubeGrabProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);

    if (xml == nullptr)
        return;

    auto state = juce::ValueTree::fromXml (*xml);

    if (! state.hasType ("TubeGrab"))
        return;

    if (auto dir = state.getProperty ("outputDir").toString(); juce::File::isAbsolutePath (dir))
        outputDir = juce::File (dir);

    format = (Worker::Format) juce::jlimit (0, 2, (int) state.getProperty ("format", 0));

    history.clear();

    for (auto item : state.getChildWithName ("History"))
    {
        auto path = item.getProperty ("path").toString();

        if (juce::File::isAbsolutePath (path))
            history.add (juce::File (path));
    }

    ++historyVersion;
}

//==============================================================================
juce::AudioProcessorEditor* TubeGrabProcessor::createEditor()
{
    return new TubeGrabEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TubeGrabProcessor();
}
