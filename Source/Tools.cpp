#include "Tools.h"

#if JUCE_MAC
 #include <sys/xattr.h>
#endif

namespace Tools
{

juce::File getToolsDir()
{
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);

   #if JUCE_MAC
    base = base.getChildFile ("Application Support"); // на macOS это ~/Library
   #endif

    return base.getChildFile ("TubeGrab").getChildFile ("bin");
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
    // Для тестов: проверить установщик, даже если утилиты уже стоят в системе
    if (juce::SystemStats::getEnvironmentVariable ("TUBEGRAB_IGNORE_SYSTEM_TOOLS", {}).isNotEmpty())
        return {};

   #if JUCE_WINDOWS
    const auto separator = ";";
   #else
    const auto separator = ":";
   #endif

    auto dirs = juce::StringArray::fromTokens (juce::SystemStats::getEnvironmentVariable ("PATH", {}),
                                               separator, "\"");
    dirs.removeEmptyStrings();

   #if JUCE_MAC
    // DAW, запущенная из Finder/Dock, не видит PATH из shell — добавим типичные места Homebrew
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

juce::Array<Download> installPlan()
{
    juce::Array<Download> plan;

   #if JUCE_WINDOWS
    plan.add ({ "yt-dlp", { "https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp.exe" }, false, {} });
    plan.add ({ "deno", { "https://github.com/denoland/deno/releases/latest/download/deno-x86_64-pc-windows-msvc.zip" },
                true, { "deno.exe" } });
    plan.add ({ "ffmpeg", { "https://github.com/yt-dlp/FFmpeg-Builds/releases/download/latest/ffmpeg-master-latest-win64-gpl.zip" },
                true, { "bin/ffmpeg.exe", "bin/ffprobe.exe" } });

   #elif JUCE_MAC
    #if defined (__aarch64__) || defined (__arm64__)
     const juce::String denoArch = "aarch64", ffArch = "arm64";
    #else
     const juce::String denoArch = "x86_64", ffArch = "amd64";
    #endif

    // yt-dlp_macos — universal-бинарник (arm64 + x86_64)
    plan.add ({ "yt-dlp", { "https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp_macos" }, false, {} });
    plan.add ({ "deno", { "https://github.com/denoland/deno/releases/latest/download/deno-" + denoArch + "-apple-darwin.zip" },
                true, { "deno" } });

    // Подписанные сборки ffmpeg для macOS: https://ffmpeg.martin-riedl.de
    // Для Intel release-сборки выпускаются только до января 2027 — дальше берём snapshot
    auto ffUrls = [&] (const juce::String& file)
    {
        const juce::String base = "https://ffmpeg.martin-riedl.de/redirect/latest/macos/" + ffArch;
        return juce::StringArray { base + "/release/" + file, base + "/snapshot/" + file };
    };

    plan.add ({ "ffmpeg", ffUrls ("ffmpeg.zip"), true, { "ffmpeg" } });
    plan.add ({ "ffprobe", ffUrls ("ffprobe.zip"), true, { "ffprobe" } });
   #endif

    return plan;
}

void prepareExecutable (const juce::File& f)
{
   #if ! JUCE_WINDOWS
    f.setExecutePermission (true);
   #endif

   #if JUCE_MAC
    // Файлы мы пишем сами, обычно карантина нет; но если хост его ставит — снимаем
    removexattr (f.getFullPathName().toRawUTF8(), "com.apple.quarantine", 0);
   #endif

    juce::ignoreUnused (f);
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
