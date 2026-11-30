#include "Tools.h"

namespace Tools
{

juce::File getToolsDir()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("TubeGrab")
               .getChildFile ("bin");
}

juce::String exeName (const juce::String& baseName)
{
   #if JUCE_WINDOWS
    return baseName + ".exe";
   #else
    return baseName;
   #endif
}

juce::File findInToolsDir (const juce::String& baseName)
{
    auto f = getToolsDir().getChildFile (exeName (baseName));
    return f.existsAsFile() ? f : juce::File();
}

juce::File findInPath (const juce::String& baseName)
{
   #if JUCE_WINDOWS
    const auto separator = ";";
   #else
    const auto separator = ":";
   #endif

    auto dirs = juce::StringArray::fromTokens (juce::SystemStats::getEnvironmentVariable ("PATH", {}),
                                               separator, "\"");
    dirs.removeEmptyStrings();

   #if JUCE_MAC
    // Хост, запущенный из Finder, не видит PATH из shell — добавим типичные места Homebrew
    dirs.addIfNotAlreadyThere ("/opt/homebrew/bin");
    dirs.addIfNotAlreadyThere ("/usr/local/bin");
   #endif

    for (auto& d : dirs)
    {
        if (! juce::File::isAbsolutePath (d.trim()))
            continue;

        auto f = juce::File (d.trim()).getChildFile (exeName (baseName));

        if (f.existsAsFile())
            return f;
    }

    return {};
}

juce::File find (const juce::String& baseName)
{
    auto f = findInToolsDir (baseName);
    return f.existsAsFile() ? f : findInPath (baseName);
}

juce::String ytDlpUrl()
{
   #if JUCE_WINDOWS
    return "https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp.exe";
   #else
    return {};
   #endif
}

juce::String ffmpegZipUrl()
{
   #if JUCE_WINDOWS
    return "https://github.com/yt-dlp/FFmpeg-Builds/releases/download/latest/ffmpeg-master-latest-win64-gpl.zip";
   #else
    return {};
   #endif
}

juce::String denoZipUrl()
{
   #if JUCE_WINDOWS
    return "https://github.com/denoland/deno/releases/latest/download/deno-x86_64-pc-windows-msvc.zip";
   #else
    return {};
   #endif
}

juce::String statusSummary()
{
    auto mark = [] (const juce::String& name)
    {
        return name + ": " + (find (name).existsAsFile() ? ru ("есть") : ru ("нет"));
    };

    return mark ("yt-dlp") + "   " + mark ("ffmpeg") + "   " + mark ("deno");
}

} // namespace Tools
