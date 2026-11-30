#pragma once

#include <juce_core/juce_core.h>
#include <atomic>

// Запуск внешней утилиты с объединённым stdout+stderr.
// В отличие от juce::ChildProcess:
//  - killTree() убивает всё дерево процессов (yt-dlp — это PyInstaller-загрузчик
//    + дочерний python + ffmpeg; kill родителя их не останавливает).
//    Windows: Job Object (KILL_ON_JOB_CLOSE — заодно дети умрут, если упадёт сам FL).
//    POSIX: отдельная группа процессов, kill(-pgid).
//  - read() возвращает данные сразу, как только они есть (а не по заполнении буфера).
//  - дочернему процессу выставляется PYTHONIOENCODING=utf-8, чтобы кириллица в выводе не ломалась.
class ProcessRunner
{
public:
    ProcessRunner() = default;
    ~ProcessRunner();

    bool start (const juce::StringArray& args, juce::String& error);

    // Блокирует до появления данных. 0 = конец вывода (процесс закрыл pipe / убит).
    int read (char* buffer, int maxBytes);

    // Ждёт завершения и возвращает код выхода (-1, если не удалось определить)
    int waitForExit();

    // Можно вызывать из другого потока, пока идёт read()
    void killTree();

private:
   #if JUCE_WINDOWS
    void* job = nullptr;
    void* processHandle = nullptr;
    void* readPipe = nullptr;
   #else
    int pid = -1;
    int readFd = -1;
    bool reaped = false;
    int exitCode = -1;
   #endif

    std::atomic<bool> running { false };

    JUCE_DECLARE_NON_COPYABLE (ProcessRunner)
};
