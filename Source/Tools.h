#pragma once

#include <juce_core/juce_core.h>

// Поиск и установка внешних утилит: yt-dlp, ffmpeg/ffprobe, deno (JS-рантайм, нужен yt-dlp для YouTube).
// Порядок поиска: собственная папка плагина, затем PATH (+ Homebrew на macOS).
//   Windows: %APPDATA%\TubeGrab\bin
//   macOS:   ~/Library/Application Support/TubeGrab/bin
namespace Tools
{
    juce::File getToolsDir();

    juce::String exeName (const juce::String& baseName); // "yt-dlp" -> "yt-dlp.exe" на Windows

    juce::File findInToolsDir (const juce::String& baseName);
    juce::File findInPath (const juce::String& baseName);
    juce::File find (const juce::String& baseName);     // сначала папка плагина, потом PATH

    // Что скачать для автоустановки на текущей ОС (пусто — ОС не поддерживается)
    struct Download
    {
        juce::String tool;           // имя утилиты; пропускаем, если она уже есть
        juce::StringArray urls;      // пробуем по очереди, пока одна не сработает
        bool isZip = false;
        juce::StringArray zipEntries; // какие файлы достать из архива (по окончанию пути)
    };

    juce::Array<Download> installPlan();

    // chmod +x и снятие карантина Gatekeeper (macOS) для скачанного бинарника
    void prepareExecutable (const juce::File&);

    juce::String statusSummary(); // "yt-dlp: есть | ffmpeg: нет | deno: есть"
}

// UTF-8 литералы -> juce::String (JUCE не принимает не-ASCII из const char* напрямую)
inline juce::String ru (const char* utf8) { return juce::String::fromUTF8 (utf8); }
