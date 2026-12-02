#include "Worker.h"
#include "Tools.h"

namespace
{
    constexpr int maxLogLines = 400;

    juce::String formatMB (juce::int64 bytes)
    {
        return juce::String ((double) bytes / (1024.0 * 1024.0), 1) + " MB";
    }
}

//==============================================================================
Worker::Worker() : juce::Thread ("TubeGrab worker")
{
    startThread();
}

Worker::~Worker()
{
    signalThreadShouldExit();
    cancel();
    jobEvent.signal();
    stopThread (10000);
}

juce::String Worker::formatExtension (Format f)
{
    switch (f)
    {
        case Format::mp3:  return "mp3";
        case Format::flac: return "flac";
        case Format::wav:  break;
    }
    return "wav";
}

//==============================================================================
bool Worker::startJob (Job job)
{
    {
        const juce::ScopedLock sl (lock);

        if (status.busy || pendingJob.has_value())
            return false;

        pendingJob = std::move (job);
        status = { true, ru ("Запуск…"), -1.0 };
    }

    cancelRequested = false;
    jobEvent.signal();
    return true;
}

bool Worker::startDownload (const juce::String& url, Format format, const juce::File& outputDir)
{
    return startJob ({ JobType::download, url.trim(), format, outputDir });
}

bool Worker::startInstallTools()  { return startJob ({ JobType::installTools, {}, Format::wav, {} }); }
bool Worker::startUpdateYtDlp()   { return startJob ({ JobType::updateYtDlp,  {}, Format::wav, {} }); }

void Worker::cancel()
{
    cancelRequested = true;

    const juce::ScopedLock sl (processLock);

    if (process != nullptr)
        process->killTree();
}

Worker::Status Worker::getStatus() const
{
    const juce::ScopedLock sl (lock);
    return status;
}

juce::StringArray Worker::getNewLogLines (juce::int64& lastSeen) const
{
    const juce::ScopedLock sl (lock);

    juce::StringArray result;
    const auto firstAvailable = logCounter - (juce::int64) logLines.size();
    auto from = juce::jmax (lastSeen, firstAvailable);

    for (auto i = from; i < logCounter; ++i)
        result.add (logLines[(size_t) (i - firstAvailable)]);

    lastSeen = logCounter;
    return result;
}

juce::Array<juce::File> Worker::popCompletedFiles()
{
    const juce::ScopedLock sl (lock);
    auto result = completedFiles;
    completedFiles.clear();
    return result;
}

void Worker::setStatus (const juce::String& text, double progress)
{
    const juce::ScopedLock sl (lock);
    status.text = text;
    status.progress = progress;
}

void Worker::log (const juce::String& line)
{
    const juce::ScopedLock sl (lock);
    logLines.push_back (line);
    ++logCounter;

    while (logLines.size() > (size_t) maxLogLines)
        logLines.pop_front();
}

//==============================================================================
void Worker::run()
{
    while (! threadShouldExit())
    {
        jobEvent.wait (-1);

        if (threadShouldExit())
            break;

        std::optional<Job> job;
        {
            const juce::ScopedLock sl (lock);
            job.swap (pendingJob);
        }

        if (! job.has_value())
            continue;

        switch (job->type)
        {
            case JobType::download:     runDownload (*job);  break;
            case JobType::installTools: runInstallTools();   break;
            case JobType::updateYtDlp:  runUpdateYtDlp();    break;
        }

        const juce::ScopedLock sl (lock);
        status.busy = false;
    }
}

//==============================================================================
int Worker::runProcess (const juce::StringArray& args,
                        const std::function<void (const juce::String&)>& onLine)
{
    log ("> " + args.joinIntoString (" "));

    {
        const juce::ScopedLock sl (processLock);
        process = std::make_unique<ProcessRunner>();
        juce::String error;

        if (! process->start (args, error))
        {
            process.reset();
            log (ru ("Не удалось запустить процесс: ") + args[0] + " (" + error + ")");
            return -1;
        }

        if (cancelled()) // отмену нажали, пока процесс стартовал
            process->killTree();
    }

    std::string current;

    auto flushLine = [&]
    {
        if (! current.empty())
        {
            auto line = juce::String::fromUTF8 (current.data(), (int) current.size()).trim();
            current.clear();

            if (line.isNotEmpty())
                onLine (line);
        }
    };

    char buffer[4096];

    for (;;)
    {
        const auto n = process->read (buffer, (int) sizeof (buffer));

        if (n <= 0)
            break;

        for (int i = 0; i < n; ++i)
        {
            if (buffer[i] == '\n' || buffer[i] == '\r')
                flushLine();
            else
                current.push_back (buffer[i]);
        }
    }

    flushLine();

    const auto exitCode = process->waitForExit();

    {
        const juce::ScopedLock sl (processLock);
        process.reset();
    }

    return exitCode;
}

//==============================================================================
void Worker::runDownload (const Job& job)
{
    const auto ytDlp = Tools::find ("yt-dlp");

    if (! ytDlp.existsAsFile())
    {
        log (ru ("yt-dlp не найден. Нажмите «Установить утилиты»."));
        setStatus (ru ("Нет yt-dlp — установите утилиты"), 0.0);
        return;
    }

    if (! (job.url.startsWithIgnoreCase ("http://") || job.url.startsWithIgnoreCase ("https://")))
    {
        setStatus (ru ("Это не похоже на ссылку"), 0.0);
        return;
    }

    if (! job.outputDir.createDirectory())
    {
        setStatus (ru ("Не удалось создать папку: ") + job.outputDir.getFullPathName(), 0.0);
        return;
    }

    // Отдельная временная папка на задачу: имя итогового файла узнаём сканированием,
    // а не парсингом вывода (на Windows кодировка консоли может испортить кириллицу).
    auto tempDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                       .getChildFile ("TubeGrab")
                       .getChildFile (juce::Uuid().toString());
    tempDir.createDirectory();

    const auto ext = formatExtension (job.format);

    juce::StringArray args;
    args.add (ytDlp.getFullPathName());
    args.addArray ({ "--newline", "--no-playlist", "--no-mtime",
                     "-f", "bestaudio/best",
                     "-x", "--audio-format", ext });

    if (job.format == Format::mp3)
        args.addArray ({ "--audio-quality", "320K" });

    args.addArray ({ "-P", tempDir.getFullPathName(),
                     "-o", "%(title).150B [%(id)s].%(ext)s",
                     "--progress-template",
                     "download:[tg] %(progress.downloaded_bytes)s %(progress.total_bytes,progress.total_bytes_estimate)s" });

    // Пути к утилитам передаём всегда: DAW, запущенная из Finder/Dock, не передаёт yt-dlp
    // PATH из shell (Homebrew), и сам он ffmpeg/deno не найдёт
    if (auto ffmpeg = Tools::find ("ffmpeg"); ffmpeg.existsAsFile())
        args.addArray ({ "--ffmpeg-location", ffmpeg.getParentDirectory().getFullPathName() });

    if (auto deno = Tools::find ("deno"); deno.existsAsFile())
        args.addArray ({ "--js-runtimes", "deno:" + deno.getFullPathName() });

    args.add ("--");
    args.add (job.url);

    setStatus (ru ("Получаю информацию о видео…"), -1.0);

    juce::String lastError;
    bool errorTextOnNextLine = false;

    const auto exitCode = runProcess (args, [&] (const juce::String& line)
    {
        if (line.startsWith ("[tg]"))
        {
            auto parts = juce::StringArray::fromTokens (line.fromFirstOccurrenceOf ("[tg]", false, false), " ", {});
            parts.removeEmptyStrings();

            const auto done  = parts.size() > 0 ? parts[0].getLargeIntValue() : 0;
            const auto total = parts.size() > 1 ? parts[1].getDoubleValue() : 0.0;

            if (total > 0.0)
                setStatus (ru ("Скачиваю: ") + formatMB (done) + " / " + formatMB ((juce::int64) total),
                           juce::jlimit (0.0, 1.0, (double) done / total));
            else
                setStatus (ru ("Скачиваю: ") + formatMB (done), -1.0);

            return; // строки прогресса в лог не пишем
        }

        log (line);

        // yt-dlp иногда печатает "ERROR: \r<текст>" — текст попадает в следующую строку
        if (errorTextOnNextLine)
        {
            lastError = line;
            errorTextOnNextLine = false;
        }

        if (line.startsWith ("[ExtractAudio]"))
            setStatus (ru ("Конвертирую в ") + ext.toUpperCase() + "…", -1.0);
        else if (line.startsWith ("ERROR:"))
        {
            lastError = line.fromFirstOccurrenceOf ("ERROR:", false, false).trim();
            errorTextOnNextLine = lastError.isEmpty();
        }
    });

    if (cancelled())
    {
        setStatus (ru ("Отменено"), 0.0);
        tempDir.deleteRecursively();
        return;
    }

    auto results = tempDir.findChildFiles (juce::File::findFiles, false, "*." + ext);

    if (exitCode != 0 || results.isEmpty())
    {
        setStatus (lastError.isNotEmpty() ? ru ("Ошибка: ") + lastError
                                          : ru ("Ошибка (код ") + juce::String (exitCode) + ru ("), см. лог"),
                   0.0);
        tempDir.deleteRecursively();
        return;
    }

    juce::File lastMoved;

    for (auto& f : results)
    {
        auto target = job.outputDir.getNonexistentChildFile (f.getFileNameWithoutExtension(), f.getFileExtension(), true);

        // moveFileTo не работает между дисками (TEMP на C:, папка на D:) — тогда копируем
        if (f.moveFileTo (target) || (f.copyFileTo (target) && f.deleteFile()) || target.existsAsFile())
        {
            log (ru ("Готово: ") + target.getFullPathName());
            lastMoved = target;

            const juce::ScopedLock sl (lock);
            completedFiles.add (target);
        }
        else
        {
            log (ru ("Не удалось переместить файл в ") + target.getFullPathName());
        }
    }

    tempDir.deleteRecursively();

    if (lastMoved.existsAsFile())
    {
        setStatus (ru ("Готово: ") + lastMoved.getFileName(), 1.0);

        if (onFileCompleted)
            onFileCompleted();
    }
    else
    {
        setStatus (ru ("Не удалось сохранить файл, см. лог"), 0.0);
    }
}

//==============================================================================
bool Worker::httpDownload (const juce::String& url, const juce::File& dest, const juce::String& label)
{
    log (ru ("Скачиваю ") + url);
    setStatus (label + ru (": подключение…"), -1.0);

    auto stream = juce::URL (url).createInputStream (
        juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
            .withConnectionTimeoutMs (20000)
            .withNumRedirectsToFollow (10));

    if (stream == nullptr)
    {
        log (ru ("Не удалось подключиться: ") + url);
        return false;
    }

    const auto total = stream->getTotalLength();
    dest.getParentDirectory().createDirectory();
    juce::TemporaryFile temp (dest);
    juce::int64 done = 0;

    {
        juce::FileOutputStream out (temp.getFile());

        if (! out.openedOk())
        {
            log (ru ("Не удалось создать файл: ") + temp.getFile().getFullPathName());
            return false;
        }

        juce::HeapBlock<char> buffer (1 << 16);

        while (! stream->isExhausted())
        {
            if (cancelled())
                return false;

            const auto n = stream->read (buffer.get(), 1 << 16);

            if (n <= 0)
                break;

            if (! out.write (buffer.get(), (size_t) n))
            {
                log (ru ("Ошибка записи на диск"));
                return false;
            }

            done += n;

            setStatus (label + ": " + formatMB (done) + (total > 0 ? " / " + formatMB (total) : juce::String()),
                       total > 0 ? (double) done / (double) total : -1.0);
        }

        out.flush();
    }

    if (done == 0 || (total > 0 && done != total))
    {
        log (ru ("Загрузка оборвалась: ") + formatMB (done));
        return false;
    }

    return temp.overwriteTargetFileWithTemporary();
}

bool Worker::extractFromZip (const juce::File& zip, const juce::StringArray& entrySuffixes, const juce::File& destDir)
{
    juce::ZipFile zf (zip);
    bool allOk = true;

    for (auto& suffix : entrySuffixes)
    {
        bool found = false;

        for (int i = 0; i < zf.getNumEntries(); ++i)
        {
            auto* entry = zf.getEntry (i);
            auto name = entry->filename.replaceCharacter ('\\', '/');

            if (! (name == suffix || name.endsWithIgnoreCase ("/" + suffix)))
                continue;

            std::unique_ptr<juce::InputStream> in (zf.createStreamForEntry (i));
            auto target = destDir.getChildFile (name.fromLastOccurrenceOf ("/", false, false));
            juce::TemporaryFile temp (target);

            bool written = false;
            {
                juce::FileOutputStream out (temp.getFile());
                written = in != nullptr && out.openedOk() && out.writeFromInputStream (*in, -1) > 0;
                out.flush();
            }

            found = written && temp.overwriteTargetFileWithTemporary();

            if (found)
                Tools::prepareExecutable (target);

            break;
        }

        if (found)
        {
            log (ru ("Распаковано: ") + suffix);
        }
        else
        {
            log (ru ("В архиве не найден ") + suffix);
            allOk = false;
        }
    }

    return allOk;
}

//==============================================================================
void Worker::runInstallTools()
{
    const auto plan = Tools::installPlan();

    if (plan.isEmpty())
    {
        log (ru ("Автоустановка есть для Windows и macOS. Здесь поставьте yt-dlp, ffmpeg и deno пакетным менеджером."));
        setStatus (ru ("Автоустановка не поддерживается на этой ОС"), 0.0);
        return;
    }

    const auto dir = Tools::getToolsDir();
    dir.createDirectory();
    log (ru ("Папка утилит: ") + dir.getFullPathName());

    bool ok = true;

    for (auto& item : plan)
    {
        if (cancelled())
            break;

        if (auto existing = Tools::find (item.tool); existing.existsAsFile())
        {
            log (item.tool + ru (" уже есть: ") + existing.getFullPathName());
            continue;
        }

        bool installed = false;

        for (auto& url : item.urls)
        {
            if (cancelled())
                break;

            if (item.isZip)
            {
                auto zip = dir.getChildFile (item.tool + "-download.zip");
                installed = httpDownload (url, zip, item.tool) && extractFromZip (zip, item.zipEntries, dir);
                zip.deleteFile();
            }
            else
            {
                auto dest = dir.getChildFile (Tools::exeName (item.tool));
                installed = httpDownload (url, dest, item.tool);

                if (installed)
                    Tools::prepareExecutable (dest);
            }

            if (installed)
                break;

            log (ru ("Не получилось, пробую следующий источник…"));
        }

        ok = installed && ok;
    }

    if (cancelled())
        setStatus (ru ("Установка отменена"), 0.0);
    else if (ok)
        setStatus (ru ("Утилиты установлены"), 1.0);
    else
        setStatus (ru ("Установка с ошибками, см. лог"), 0.0);
}

void Worker::runUpdateYtDlp()
{
    auto ytDlp = Tools::findInToolsDir ("yt-dlp");

    if (! ytDlp.existsAsFile())
    {
        auto inPath = Tools::findInPath ("yt-dlp");
        setStatus (inPath.existsAsFile() ? ru ("yt-dlp из PATH — обновляйте тем, чем ставили (winget/brew/pip)")
                                         : ru ("yt-dlp не установлен"),
                   0.0);
        return;
    }

    setStatus (ru ("Обновляю yt-dlp…"), -1.0);

    const auto exitCode = runProcess ({ ytDlp.getFullPathName(), "-U" },
                                      [this] (const juce::String& line) { log (line); });

    setStatus (exitCode == 0 ? ru ("yt-dlp: обновление завершено") : ru ("Ошибка обновления, см. лог"),
               exitCode == 0 ? 1.0 : 0.0);
}
