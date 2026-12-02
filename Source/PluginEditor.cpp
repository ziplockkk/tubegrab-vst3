#include "PluginEditor.h"
#include "Tools.h"
#include <BinaryData.h>

namespace
{
    constexpr int baseHeight = 470;
    constexpr int logHeight  = 150;

    void styleLabel (juce::Label& l, float size, bool bold = false)
    {
        l.setFont (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
        l.setJustificationType (juce::Justification::centredLeft);
    }
}

TubeGrabEditor::TubeGrabEditor (TubeGrabProcessor& p)
    : AudioProcessorEditor (p), processor (p)
{
    logo = juce::ImageCache::getFromMemory (BinaryData::icon_small_64_png, BinaryData::icon_small_64_pngSize);

    titleLabel.setText ("TubeGrab", juce::dontSendNotification);
    styleLabel (titleLabel, 20.0f, true);
    addAndMakeVisible (titleLabel);

    styleLabel (toolsLabel, 13.0f);
    toolsLabel.setJustificationType (juce::Justification::centredRight);
    toolsLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
    addAndMakeVisible (toolsLabel);

    urlLabel.setText (ru ("Ссылка"), juce::dontSendNotification);
    styleLabel (urlLabel, 14.0f);
    addAndMakeVisible (urlLabel);

    urlEditor.setTextToShowWhenEmpty ("https://www.youtube.com/watch?v=...", juce::Colours::grey);
    urlEditor.setFont (juce::FontOptions (15.0f));
    urlEditor.onReturnKey = [this] { startDownload(); };
    addAndMakeVisible (urlEditor);

    // FL Studio иногда перехватывает клавиатуру у окон плагинов — кнопка вставки выручает
    pasteButton.onClick = [this]
    {
        urlEditor.setText (juce::SystemClipboard::getTextFromClipboard().trim(), false);
    };
    addAndMakeVisible (pasteButton);

    downloadButton.onClick = [this] { startDownload(); };
    downloadButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2e7d32));
    addAndMakeVisible (downloadButton);

    formatLabel.setText (ru ("Формат"), juce::dontSendNotification);
    styleLabel (formatLabel, 14.0f);
    addAndMakeVisible (formatLabel);

    formatBox.addItem ("WAV", 1);
    formatBox.addItem ("MP3 320", 2);
    formatBox.addItem ("FLAC", 3);
    formatBox.setSelectedId ((int) processor.format + 1, juce::dontSendNotification);
    formatBox.onChange = [this] { processor.format = (Worker::Format) (formatBox.getSelectedId() - 1); };
    addAndMakeVisible (formatBox);

    styleLabel (folderLabel, 13.0f);
    folderLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    folderLabel.setMinimumHorizontalScale (0.6f);
    addAndMakeVisible (folderLabel);

    chooseFolderButton.onClick = [this] { chooseFolder(); };
    addAndMakeVisible (chooseFolderButton);

    openFolderButton.onClick = [this]
    {
        processor.outputDir.createDirectory();
        processor.outputDir.startAsProcess();
    };
    addAndMakeVisible (openFolderButton);

    progressBar.setPercentageDisplay (true);
    addAndMakeVisible (progressBar);

    cancelButton.onClick = [this] { processor.worker.cancel(); };
    addAndMakeVisible (cancelButton);

    styleLabel (statusLabel, 13.0f);
    statusLabel.setMinimumHorizontalScale (0.7f);
    addAndMakeVisible (statusLabel);

    historyLabel.setText (ru ("Скачанные файлы"), juce::dontSendNotification);
    styleLabel (historyLabel, 14.0f, true);
    addAndMakeVisible (historyLabel);

    historyList.setModel (this);
    historyList.setRowHeight (24);
    historyList.setColour (juce::ListBox::outlineColourId, juce::Colours::grey.withAlpha (0.4f));
    historyList.setOutlineThickness (1);
    addAndMakeVisible (historyList);

    playButton.onClick = [this] { togglePreview(); };
    addAndMakeVisible (playButton);

    revealButton.onClick = [this]
    {
        if (auto f = selectedFile(); f.existsAsFile())
            f.revealToUser();
    };
    addAndMakeVisible (revealButton);

    removeButton.onClick = [this] { deleteKeyPressed (historyList.getSelectedRow()); };
    addAndMakeVisible (removeButton);

    hintLabel.setText (ru ("Перетащите файл из списка в Playlist или Channel Rack. Двойной клик — прослушать."),
                       juce::dontSendNotification);
    styleLabel (hintLabel, 12.0f);
    hintLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
    addAndMakeVisible (hintLabel);

    installToolsButton.onClick = [this]
    {
        if (! processor.worker.startInstallTools())
            statusLabel.setText (ru ("Дождитесь окончания текущей задачи"), juce::dontSendNotification);
    };
    addAndMakeVisible (installToolsButton);

    updateYtDlpButton.onClick = [this]
    {
        if (! processor.worker.startUpdateYtDlp())
            statusLabel.setText (ru ("Дождитесь окончания текущей задачи"), juce::dontSendNotification);
    };
    addAndMakeVisible (updateYtDlpButton);

    logToggleButton.setClickingTogglesState (true);
    logToggleButton.onClick = [this]
    {
        showLog = logToggleButton.getToggleState();
        logView.setVisible (showLog);
        setSize (getWidth(), getHeight() + (showLog ? logHeight : -logHeight));
    };
    addAndMakeVisible (logToggleButton);

    logView.setMultiLine (true);
    logView.setReadOnly (true);
    logView.setScrollbarsShown (true);
    logView.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::plain));
    addChildComponent (logView);

    refreshFolderLabel();
    toolsLabel.setText (Tools::statusSummary(), juce::dontSendNotification);

    setResizable (true, true);
    setResizeLimits (520, baseHeight - 60, 1400, 1200);
    setSize (640, baseHeight);

    timerCallback();
    startTimerHz (10);
}

TubeGrabEditor::~TubeGrabEditor()
{
    stopTimer();
    historyList.setModel (nullptr);
}

//==============================================================================
void TubeGrabEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    if (logo.isValid())
        g.drawImage (logo, logoBounds.toFloat(), juce::RectanglePlacement::centred);
}

void TubeGrabEditor::resized()
{
    auto area = getLocalBounds().reduced (12);
    constexpr int gap = 6;

    auto row = [&] (int h)
    {
        auto r = area.removeFromTop (h);
        area.removeFromTop (gap);
        return r;
    };

    if (showLog)
    {
        logView.setBounds (area.removeFromBottom (logHeight - gap));
        area.removeFromBottom (gap);
    }

    // Низ: утилиты
    auto tools = area.removeFromBottom (28);
    area.removeFromBottom (gap);
    installToolsButton.setBounds (tools.removeFromLeft (160));
    tools.removeFromLeft (gap);
    updateYtDlpButton.setBounds (tools.removeFromLeft (140));
    tools.removeFromLeft (gap);
    logToggleButton.setBounds (tools.removeFromLeft (60));

    auto top = row (28);
    logoBounds = top.removeFromLeft (28);
    top.removeFromLeft (4);
    titleLabel.setBounds (top.removeFromLeft (120));
    toolsLabel.setBounds (top);

    auto urlRow = row (30);
    urlLabel.setBounds (urlRow.removeFromLeft (60));
    downloadButton.setBounds (urlRow.removeFromRight (100));
    urlRow.removeFromRight (gap);
    pasteButton.setBounds (urlRow.removeFromRight (90));
    urlRow.removeFromRight (gap);
    urlEditor.setBounds (urlRow);

    auto optRow = row (28);
    formatLabel.setBounds (optRow.removeFromLeft (60));
    formatBox.setBounds (optRow.removeFromLeft (110));
    optRow.removeFromLeft (gap * 2);
    openFolderButton.setBounds (optRow.removeFromRight (80));
    optRow.removeFromRight (gap);
    chooseFolderButton.setBounds (optRow.removeFromRight (80));
    optRow.removeFromRight (gap);
    folderLabel.setBounds (optRow);

    auto progRow = row (22);
    cancelButton.setBounds (progRow.removeFromRight (80));
    progRow.removeFromRight (gap);
    progressBar.setBounds (progRow);

    statusLabel.setBounds (row (20));
    historyLabel.setBounds (row (20));

    hintLabel.setBounds (area.removeFromBottom (18));
    area.removeFromBottom (gap);

    auto histButtons = area.removeFromBottom (28);
    area.removeFromBottom (gap);
    playButton.setBounds (histButtons.removeFromLeft (120));
    histButtons.removeFromLeft (gap);
    revealButton.setBounds (histButtons.removeFromLeft (130));
    histButtons.removeFromLeft (gap);
    removeButton.setBounds (histButtons.removeFromLeft (150));

    historyList.setBounds (area);
}

//==============================================================================
void TubeGrabEditor::startDownload()
{
    auto url = urlEditor.getText().trim();

    if (url.isEmpty())
    {
        statusLabel.setText (ru ("Вставьте ссылку"), juce::dontSendNotification);
        return;
    }

    if (! processor.worker.startDownload (url, processor.format, processor.outputDir))
        statusLabel.setText (ru ("Дождитесь окончания текущей задачи"), juce::dontSendNotification);
}

void TubeGrabEditor::chooseFolder()
{
    folderChooser = std::make_unique<juce::FileChooser> (ru ("Куда сохранять файлы"), processor.outputDir);

    folderChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                [this] (const juce::FileChooser& fc)
                                {
                                    auto dir = fc.getResult();

                                    if (dir != juce::File())
                                    {
                                        processor.outputDir = dir;
                                        refreshFolderLabel();
                                    }
                                });
}

void TubeGrabEditor::refreshFolderLabel()
{
    folderLabel.setText (processor.outputDir.getFullPathName(), juce::dontSendNotification);
    folderLabel.setTooltip (processor.outputDir.getFullPathName());
}

void TubeGrabEditor::togglePreview()
{
    if (processor.isPreviewPlaying())
    {
        processor.stopPreview();
        return;
    }

    auto f = selectedFile();

    if (! f.existsAsFile())
    {
        statusLabel.setText (ru ("Выберите файл в списке"), juce::dontSendNotification);
        return;
    }

    if (! processor.startPreview (f))
        statusLabel.setText (ru ("Не удалось открыть файл для прослушивания"), juce::dontSendNotification);
}

juce::File TubeGrabEditor::selectedFile() const
{
    const auto row = historyList.getSelectedRow();
    const auto& history = processor.getHistory();
    return juce::isPositiveAndBelow (row, history.size()) ? history.getReference (row) : juce::File();
}

void TubeGrabEditor::updateButtons (const Worker::Status& st)
{
    downloadButton.setEnabled (! st.busy);
    installToolsButton.setEnabled (! st.busy);
    updateYtDlpButton.setEnabled (! st.busy);
    cancelButton.setEnabled (st.busy);

    playButton.setButtonText (processor.isPreviewPlaying() ? ru ("Стоп") : ru ("Прослушать"));

    const bool hasSelection = selectedFile() != juce::File();
    revealButton.setEnabled (hasSelection);
    removeButton.setEnabled (hasSelection);
}

//==============================================================================
void TubeGrabEditor::timerCallback()
{
    const auto st = processor.worker.getStatus();

    progressValue = st.progress;

    if (st.text.isNotEmpty() && statusLabel.getText() != st.text)
        statusLabel.setText (st.text, juce::dontSendNotification);

    updateButtons (st);

    if (lastHistoryVersion != processor.getHistoryVersion())
    {
        const auto newSize = processor.getHistory().size();
        const bool grew = lastHistoryVersion >= 0 && newSize > lastHistorySize;
        lastHistoryVersion = processor.getHistoryVersion();
        lastHistorySize = newSize;
        historyList.updateContent();
        historyList.repaint();

        if (grew)
            historyList.selectRow (0); // новый файл сверху — сразу выделяем, чтобы можно было тащить
    }

    if (auto lines = processor.worker.getNewLogLines (lastLogLine); ! lines.isEmpty())
    {
        logView.moveCaretToEnd();
        logView.insertTextAtCaret (lines.joinIntoString ("\n") + "\n");

        if (logView.getText().length() > 200000)
            logView.setText (logView.getText().getLastCharacters (100000), false);
    }

    if (ticks++ % 20 == 0) // раз в 2 секунды — проверка наличия утилит
        toolsLabel.setText (Tools::statusSummary(), juce::dontSendNotification);
}

//==============================================================================
int TubeGrabEditor::getNumRows()
{
    return processor.getHistory().size();
}

void TubeGrabEditor::paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool selected)
{
    const auto& history = processor.getHistory();

    if (! juce::isPositiveAndBelow (row, history.size()))
        return;

    const auto& f = history.getReference (row);
    const bool exists = f.existsAsFile();

    if (selected)
        g.fillAll (juce::Colour (0xff3a5f8a));

    auto bounds = juce::Rectangle<int> (0, 0, width, height).reduced (8, 0);

    if (exists && f == processor.getPreviewFile() && processor.isPreviewPlaying())
    {
        g.setColour (juce::Colour (0xff66bb6a));
        g.fillEllipse (bounds.removeFromLeft (10).withSizeKeepingCentre (8, 8).toFloat());
        bounds.removeFromLeft (6);
    }

    g.setColour (exists ? juce::Colours::white : juce::Colours::grey);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText (f.getFileName() + (exists ? juce::String() : ru ("  (файл не найден)")),
                bounds, juce::Justification::centredLeft, true);
}

juce::var TubeGrabEditor::getDragSourceDescription (const juce::SparseSet<int>& rows)
{
    const auto& history = processor.getHistory();

    if (rows.size() > 0 && juce::isPositiveAndBelow (rows[0], history.size()))
    {
        const auto& f = history.getReference (rows[0]);

        if (f.existsAsFile())
            return f.getFullPathName();
    }

    return {};
}

bool TubeGrabEditor::shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails& details,
                                                           juce::StringArray& files, bool& canMoveFiles)
{
    const auto path = details.description.toString();

    if (path.isEmpty() || ! juce::File (path).existsAsFile())
        return false;

    files.add (path);
    canMoveFiles = false;
    return true;
}

void TubeGrabEditor::listBoxItemDoubleClicked (int row, const juce::MouseEvent&)
{
    historyList.selectRow (row);

    if (processor.isPreviewPlaying())
        processor.stopPreview();

    togglePreview();
}

void TubeGrabEditor::deleteKeyPressed (int lastRowSelected)
{
    processor.removeFromHistory (lastRowSelected);
}

void TubeGrabEditor::selectedRowsChanged (int)
{
    updateButtons (processor.worker.getStatus());
}
