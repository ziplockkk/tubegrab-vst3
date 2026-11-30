#pragma once

#include <juce_core/juce_core.h>

// Поиск внешних утилит: yt-dlp, ffmpeg, deno (JS-рантайм, нужен yt-dlp для YouTube).
// Порядок: собственная папка плагина (%APPDATA%\TubeGrab\bin), затем PATH.
namespace Tools
{
    juce::File getToolsDir();

    juce::String exeName (const juce::String& baseName); // "yt-dlp" -> "yt-dlp.exe" на Windows

    juce::File findInToolsDir (const juce::String& baseName);
    juce::File findInPath (const juce::String& baseName);
    juce::File find (const juce::String& baseName);     // сначала папка плагина, потом PATH

    // URL для автоматической установки (пустая строка — платформа не поддерживается)
    juce::String ytDlpUrl();
    juce::String ffmpegZipUrl();
    juce::String denoZipUrl();

    juce::String statusSummary(); // "yt-dlp: есть | ffmpeg: нет | deno: есть"
}

// UTF-8 литералы -> juce::String (JUCE не принимает не-ASCII из const char* напрямую)
inline juce::String ru (const char* utf8) { return juce::String::fromUTF8 (utf8); }
