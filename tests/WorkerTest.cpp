// Сквозной тест Worker без DAW: установка утилит (Windows), загрузка через yt-dlp
// с локального HTTP-сервера, конвертация в WAV/MP3/FLAC, уникальные имена, ошибки, отмена.
//
//   worker_test install                     — скачать yt-dlp/deno/ffmpeg в папку плагина (только Windows)
//   worker_test dl http://127.0.0.1:8765/   — тесты загрузки (нужен запущенный tests/slow_server.py)
//
// Код возврата != 0, если хоть одна проверка не прошла.
#include <juce_core/juce_core.h>
#include <iostream>
#include <sstream>
#include "Worker.h"
#include "Tools.h"

namespace
{
    int failures = 0;

    void out (const juce::String& s) { std::cout << s.toStdString() << std::endl; }

    void check (bool cond, const juce::String& what)
    {
        out ((cond ? "  [PASS] " : "  [FAIL] ") + what);
        if (! cond) ++failures;
    }

    // Ждём, пока задача завершится; печатаем лог
    Worker::Status waitIdle (Worker& w, juce::int64& seen, double timeoutSec)
    {
        const auto start = juce::Time::getMillisecondCounterHiRes();

        for (;;)
        {
            juce::Thread::sleep (100);
            auto st = w.getStatus();

            for (auto& l : w.getNewLogLines (seen))
                out ("    log| " + l);

            if (! st.busy)
            {
                out ("    status| " + st.text);
                return st;
            }

            if (juce::Time::getMillisecondCounterHiRes() - start > timeoutSec * 1000.0)
            {
                out ("    TIMEOUT, status: " + st.text);
                ++failures;
                w.cancel();
                return st;
            }
        }
    }
}

int main (int argc, char** argv)
{
    const juce::String mode = argc > 1 ? argv[1] : "dl";
    const juce::String baseUrl = argc > 2 ? argv[2] : "http://127.0.0.1:8765/";

    Worker w;
    juce::int64 seen = 0;

    if (mode == "install")
    {
        out ("== install tools into " + Tools::getToolsDir().getFullPathName());
        check (w.startInstallTools(), "install job started");
        auto st = waitIdle (w, seen, 900);
        check (st.progress == 1.0, "install reported success");

        for (auto name : { "yt-dlp", "ffmpeg", "ffprobe", "deno" })
            check (Tools::findInToolsDir (name).existsAsFile(), juce::String (name) + " present in tools dir");

        check (! Tools::getToolsDir().getChildFile ("ffmpeg-download.zip").exists(), "zip cleaned up");

        out ("== second install is a no-op");
        check (w.startInstallTools(), "install job started");
        st = waitIdle (w, seen, 60);
        check (st.progress == 1.0, "install reported success");
    }
    else if (mode == "dl")
    {
        auto outDir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (ru ("tg-test Сэмплы"));
        outDir.deleteRecursively();

        const auto trackUrl = baseUrl + juce::URL::addEscapeChars (ru ("Тестовый трек.webm"), false);

        for (auto fmt : { Worker::Format::wav, Worker::Format::mp3, Worker::Format::flac })
        {
            const auto ext = Worker::formatExtension (fmt);
            out ("== download as " + ext);
            check (w.startDownload (trackUrl, fmt, outDir), "job started");
            waitIdle (w, seen, 120);

            auto files = w.popCompletedFiles();
            check (files.size() == 1, "one file completed");

            if (files.size() == 1)
            {
                check (files[0].getFileName().startsWith (ru ("Тестовый трек")), "cyrillic name kept: " + files[0].getFileName());
                check (files[0].hasFileExtension (ext), "extension ." + ext);
                check (files[0].getSize() > 50000, "non-trivial size: " + juce::String (files[0].getSize()));
                check (files[0].getParentDirectory() == outDir, "saved into output dir");
            }
        }

        out ("== same track again -> unique name");
        check (w.startDownload (trackUrl, Worker::Format::wav, outDir), "job started");
        waitIdle (w, seen, 120);
        auto again = w.popCompletedFiles();
        check (again.size() == 1 && again[0].getFileName().contains ("(2)"), "got numbered copy");

        out ("== busy rejection");
        check (w.startDownload (trackUrl, Worker::Format::wav, outDir), "first job started");
        check (! w.startDownload (trackUrl, Worker::Format::wav, outDir), "second job rejected while busy");
        waitIdle (w, seen, 120);
        w.popCompletedFiles();

        out ("== 404");
        check (w.startDownload (baseUrl + "missing.webm", Worker::Format::wav, outDir), "job started");
        auto st = waitIdle (w, seen, 120);
        check (st.text.contains ("404"), "error shown in status");
        check (w.popCompletedFiles().isEmpty(), "nothing completed");

        out ("== not a url");
        check (w.startDownload ("hello", Worker::Format::wav, outDir), "job started");
        st = waitIdle (w, seen, 10);
        check (st.progress == 0.0 && w.popCompletedFiles().isEmpty(), "rejected");

        out ("== cancel during slow download");
        check (w.startDownload (baseUrl + "big.webm", Worker::Format::wav, outDir), "job started");

        for (int i = 0; i < 300 && ! w.getStatus().text.contains ("MB"); ++i)
            juce::Thread::sleep (100);

        check (w.getStatus().text.contains ("MB"), "download is in progress: " + w.getStatus().text);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        w.cancel();
        st = waitIdle (w, seen, 30);
        const auto cancelMs = juce::Time::getMillisecondCounterHiRes() - t0;
        check (cancelMs < 10000, "cancel finished in " + juce::String ((int) cancelMs) + " ms");
        check (w.popCompletedFiles().isEmpty(), "nothing completed after cancel");

        auto tempRoot = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("TubeGrab");
        check (tempRoot.getNumberOfChildFiles (juce::File::findDirectories) == 0, "temp job dirs cleaned up");

        out ("== works again after cancel");
        check (w.startDownload (trackUrl, Worker::Format::mp3, outDir), "job started");
        waitIdle (w, seen, 120);
        check (w.popCompletedFiles().size() == 1, "completed");
    }
    else
    {
        out ("unknown mode");
        return 2;
    }

    out (failures == 0 ? "ALL PASSED" : juce::String (failures) + " FAILURE(S)");
    return failures == 0 ? 0 : 1;
}
