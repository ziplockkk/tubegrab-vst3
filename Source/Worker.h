#pragma once

#include <juce_core/juce_core.h>
#include "ProcessRunner.h"
#include <atomic>
#include <deque>
#include <functional>
#include <optional>

// Фоновый поток: скачивание аудио через yt-dlp, установка/обновление утилит.
// Одна задача за раз. Аудиопоток и UI никогда не ждут этот поток.
class Worker : private juce::Thread
{
public:
    enum class Format { wav = 0, mp3, flac };

    struct Status
    {
        bool busy = false;
        juce::String text;
        double progress = 0.0; // 0..1, либо -1 = неопределённый
    };

    Worker();
    ~Worker() override;

    bool startDownload (const juce::String& url, Format format, const juce::File& outputDir);
    bool startInstallTools();
    bool startUpdateYtDlp();
    void cancel();

    Status getStatus() const;

    // Лог: возвращает строки, появившиеся после lastSeen, и обновляет lastSeen
    juce::StringArray getNewLogLines (juce::int64& lastSeen) const;

    // Готовые файлы (забираются процессором на message thread)
    juce::Array<juce::File> popCompletedFiles();

    // Вызывается из рабочего потока, когда появился новый готовый файл
    std::function<void()> onFileCompleted;

    static juce::String formatExtension (Format f);

private:
    enum class JobType { download, installTools, updateYtDlp };

    struct Job
    {
        JobType type;
        juce::String url;
        Format format = Format::wav;
        juce::File outputDir;
    };

    void run() override;
    bool startJob (Job);

    void runDownload (const Job&);
    void runInstallTools();
    void runUpdateYtDlp();

    // Запуск процесса; каждая строка вывода -> onLine. Возвращает код выхода (-1 при ошибке запуска)
    int runProcess (const juce::StringArray& args, const std::function<void (const juce::String&)>& onLine);
    bool httpDownload (const juce::String& url, const juce::File& dest, const juce::String& label);
    bool extractFromZip (const juce::File& zip, const juce::StringArray& entrySuffixes, const juce::File& destDir);

    void setStatus (const juce::String& text, double progress);
    void log (const juce::String& line);
    bool cancelled() const { return threadShouldExit() || cancelRequested.load(); }

    mutable juce::CriticalSection lock;
    Status status;
    std::deque<juce::String> logLines;
    juce::int64 logCounter = 0; // общее число строк, когда-либо записанных в лог
    juce::Array<juce::File> completedFiles;
    std::optional<Job> pendingJob;

    juce::CriticalSection processLock;
    std::unique_ptr<ProcessRunner> process;

    std::atomic<bool> cancelRequested { false };
    juce::WaitableEvent jobEvent;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Worker)
};
