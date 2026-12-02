#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "Tools.h"

class TubeGrabEditor : public juce::AudioProcessorEditor,
                       public juce::DragAndDropContainer,
                       private juce::ListBoxModel,
                       private juce::Timer
{
public:
    explicit TubeGrabEditor (TubeGrabProcessor&);
    ~TubeGrabEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // Перетаскивание строки истории за пределы окна -> обычный drag&drop файла (в Playlist / Channel Rack FL)
    bool shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails&,
                                               juce::StringArray& files, bool& canMoveFiles) override;

private:
    // ListBoxModel
    int getNumRows() override;
    void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool selected) override;
    juce::var getDragSourceDescription (const juce::SparseSet<int>& rows) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
    void deleteKeyPressed (int lastRowSelected) override;
    void selectedRowsChanged (int lastRowSelected) override;

    void timerCallback() override;

    void startDownload();
    void chooseFolder();
    void togglePreview();
    void refreshFolderLabel();
    void updateButtons (const Worker::Status&);
    juce::File selectedFile() const;

    TubeGrabProcessor& processor;
    juce::Image logo;
    juce::Rectangle<int> logoBounds;

    juce::Label titleLabel, urlLabel, formatLabel, folderLabel, statusLabel, historyLabel, toolsLabel, hintLabel;
    juce::TextEditor urlEditor;
    juce::TextButton pasteButton { ru ("Вставить") };
    juce::TextButton downloadButton { ru ("Скачать") };
    juce::TextButton cancelButton { ru ("Отмена") };
    juce::ComboBox formatBox;
    juce::TextButton chooseFolderButton { ru ("Папка…") };
    juce::TextButton openFolderButton { ru ("Открыть") };

    double progressValue = 0.0;
    juce::ProgressBar progressBar { progressValue };

    juce::ListBox historyList;
    juce::TextButton playButton { ru ("Прослушать") };
    juce::TextButton revealButton { ru ("Показать файл") };
    juce::TextButton removeButton { ru ("Убрать из списка") };

    juce::TextButton installToolsButton { ru ("Установить утилиты") };
    juce::TextButton updateYtDlpButton { ru ("Обновить yt-dlp") };
    juce::TextButton logToggleButton { ru ("Лог") };
    juce::TextEditor logView;

    std::unique_ptr<juce::FileChooser> folderChooser;

    int lastHistoryVersion = -1;
    int lastHistorySize = 0;
    juce::int64 lastLogLine = 0;
    int ticks = 0;
    bool showLog = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TubeGrabEditor)
};
