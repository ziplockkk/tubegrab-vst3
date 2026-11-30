#include "ProcessRunner.h"

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
 #include <algorithm>
 #include <string>
 #include <vector>
#else
 #include <cerrno>
 #include <csignal>
 #include <cstring>
 #include <fcntl.h>
 #include <string>
 #include <sys/wait.h>
 #include <unistd.h>
 #include <vector>
 extern char** environ;
#endif

//==============================================================================
#if JUCE_WINDOWS

namespace
{
    // Квотирование аргумента по правилам CommandLineToArgvW / MSVCRT
    std::wstring quoteArg (const std::wstring& arg)
    {
        if (! arg.empty() && arg.find_first_of (L" \t\n\v\"") == std::wstring::npos)
            return arg;

        std::wstring r = L"\"";

        for (auto it = arg.begin();; ++it)
        {
            size_t backslashes = 0;

            while (it != arg.end() && *it == L'\\')
            {
                ++it;
                ++backslashes;
            }

            if (it == arg.end())
            {
                r.append (backslashes * 2, L'\\');
                break;
            }

            if (*it == L'"')
            {
                r.append (backslashes * 2 + 1, L'\\');
                r.push_back (*it);
            }
            else
            {
                r.append (backslashes, L'\\');
                r.push_back (*it);
            }
        }

        r.push_back (L'"');
        return r;
    }

    bool startsWithNoCase (const std::wstring& s, const wchar_t* prefix)
    {
        const auto len = wcslen (prefix);
        return s.size() >= len && _wcsnicmp (s.c_str(), prefix, len) == 0;
    }

    // Текущее окружение + PYTHONIOENCODING=utf-8 / PYTHONUTF8=1
    std::vector<wchar_t> buildEnvironment()
    {
        std::vector<std::wstring> vars;

        if (auto* block = GetEnvironmentStringsW())
        {
            for (auto* p = block; *p != L'\0'; p += wcslen (p) + 1)
            {
                std::wstring v (p);

                if (! startsWithNoCase (v, L"PYTHONIOENCODING=") && ! startsWithNoCase (v, L"PYTHONUTF8="))
                    vars.push_back (std::move (v));
            }

            FreeEnvironmentStringsW (block);
        }

        vars.push_back (L"PYTHONIOENCODING=utf-8");
        vars.push_back (L"PYTHONUTF8=1");

        std::sort (vars.begin(), vars.end(), [] (const std::wstring& a, const std::wstring& b)
        {
            return _wcsicmp (a.c_str(), b.c_str()) < 0;
        });

        std::vector<wchar_t> env;

        for (auto& v : vars)
        {
            env.insert (env.end(), v.begin(), v.end());
            env.push_back (L'\0');
        }

        env.push_back (L'\0');
        return env;
    }
}

ProcessRunner::~ProcessRunner()
{
    killTree();

    if (readPipe != nullptr)      CloseHandle ((HANDLE) readPipe);
    if (processHandle != nullptr) CloseHandle ((HANDLE) processHandle);
    if (job != nullptr)           CloseHandle ((HANDLE) job); // KILL_ON_JOB_CLOSE добьёт остатки
}

bool ProcessRunner::start (const juce::StringArray& args, juce::String& error)
{
    SECURITY_ATTRIBUTES sa { sizeof (sa), nullptr, TRUE };

    HANDLE rd = nullptr, wr = nullptr;

    if (! CreatePipe (&rd, &wr, &sa, 0))
    {
        error = "CreatePipe failed: " + juce::String ((int) GetLastError());
        return false;
    }

    SetHandleInformation (rd, HANDLE_FLAG_INHERIT, 0);

    HANDLE nul = CreateFileW (L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);

    // Наследуются только наши два хэндла, а не всё, что открыто в процессе FL Studio
    HANDLE inherit[2] = { wr, nul };
    SIZE_T attrSize = 0;
    InitializeProcThreadAttributeList (nullptr, 1, 0, &attrSize);
    std::vector<char> attrBuffer (attrSize);
    auto attrs = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST> (attrBuffer.data());

    bool attrsOk = InitializeProcThreadAttributeList (attrs, 1, 0, &attrSize)
                && UpdateProcThreadAttribute (attrs, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                              inherit, sizeof (inherit), nullptr, nullptr);

    STARTUPINFOEXW si {};
    si.StartupInfo.cb = sizeof (si);
    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.StartupInfo.wShowWindow = SW_HIDE;
    si.StartupInfo.hStdInput = nul;
    si.StartupInfo.hStdOutput = wr;
    si.StartupInfo.hStdError = wr;
    si.lpAttributeList = attrsOk ? attrs : nullptr;

    std::wstring cmd;

    for (auto& a : args)
    {
        if (! cmd.empty())
            cmd += L' ';

        cmd += quoteArg (a.toWideCharPointer());
    }

    std::vector<wchar_t> cmdBuf (cmd.begin(), cmd.end());
    cmdBuf.push_back (L'\0');

    auto env = buildEnvironment();

    job = CreateJobObjectW (nullptr, nullptr);

    if (job != nullptr)
    {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION li {};
        li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject ((HANDLE) job, JobObjectExtendedLimitInformation, &li, sizeof (li));
    }

    PROCESS_INFORMATION pi {};
    const DWORD flags = CREATE_NO_WINDOW | CREATE_SUSPENDED | CREATE_UNICODE_ENVIRONMENT
                      | (attrsOk ? EXTENDED_STARTUPINFO_PRESENT : 0);

    const BOOL ok = CreateProcessW (nullptr, cmdBuf.data(), nullptr, nullptr, TRUE, flags,
                                    env.data(), nullptr, &si.StartupInfo, &pi);
    const DWORD err = GetLastError();

    if (attrsOk)
        DeleteProcThreadAttributeList (attrs);

    CloseHandle (wr); // наш экземпляр пишущего конца закрываем, иначе не увидим EOF
    if (nul != INVALID_HANDLE_VALUE) CloseHandle (nul);

    if (! ok)
    {
        CloseHandle (rd);
        error = "CreateProcess failed: " + juce::String ((int) err);
        return false;
    }

    if (job != nullptr && ! AssignProcessToJobObject ((HANDLE) job, pi.hProcess))
    {
        CloseHandle ((HANDLE) job);
        job = nullptr; // без Job Object отмена убьёт только корневой процесс
    }

    ResumeThread (pi.hThread);
    CloseHandle (pi.hThread);

    processHandle = pi.hProcess;
    readPipe = rd;
    running = true;
    return true;
}

int ProcessRunner::read (char* buffer, int maxBytes)
{
    for (;;)
    {
        DWORD n = 0;

        if (! ReadFile ((HANDLE) readPipe, buffer, (DWORD) maxBytes, &n, nullptr))
            return 0; // ERROR_BROKEN_PIPE: все писатели закрылись

        if (n > 0)
            return (int) n;
    }
}

int ProcessRunner::waitForExit()
{
    if (processHandle == nullptr)
        return -1;

    WaitForSingleObject ((HANDLE) processHandle, 15000);

    DWORD code = 0;
    running = false;

    if (! GetExitCodeProcess ((HANDLE) processHandle, &code) || code == STILL_ACTIVE)
        return -1;

    return (int) code;
}

void ProcessRunner::killTree()
{
    if (! running)
        return;

    if (job != nullptr)
        TerminateJobObject ((HANDLE) job, 1);
    else if (processHandle != nullptr)
        TerminateProcess ((HANDLE) processHandle, 1);
}

//==============================================================================
#else

ProcessRunner::~ProcessRunner()
{
    if (pid > 0 && ! reaped)
    {
        ::kill (-pid, SIGKILL);
        ::waitpid (pid, nullptr, 0);
    }

    if (readFd >= 0)
        ::close (readFd);
}

bool ProcessRunner::start (const juce::StringArray& args, juce::String& error)
{
    if (args.isEmpty())
    {
        error = "no arguments";
        return false;
    }

    // Всё, что требует аллокаций, готовим ДО fork()
    std::vector<std::string> argStore;
    for (auto& a : args)
        argStore.push_back (a.toStdString());

    std::vector<char*> argv;
    for (auto& a : argStore)
        argv.push_back (a.data());
    argv.push_back (nullptr);

    std::vector<std::string> envStore;
    for (char** e = environ; e != nullptr && *e != nullptr; ++e)
        if (std::strncmp (*e, "PYTHONIOENCODING=", 17) != 0 && std::strncmp (*e, "PYTHONUTF8=", 11) != 0)
            envStore.emplace_back (*e);
    envStore.emplace_back ("PYTHONIOENCODING=utf-8");
    envStore.emplace_back ("PYTHONUTF8=1");

    std::vector<char*> envp;
    for (auto& e : envStore)
        envp.push_back (e.data());
    envp.push_back (nullptr);

    int fds[2];

    if (::pipe (fds) != 0)
    {
        error = "pipe failed";
        return false;
    }

    ::fcntl (fds[0], F_SETFD, FD_CLOEXEC);
    ::fcntl (fds[1], F_SETFD, FD_CLOEXEC);

    const int devNull = ::open ("/dev/null", O_RDONLY | O_CLOEXEC);

    const pid_t child = ::fork();

    if (child < 0)
    {
        ::close (fds[0]);
        ::close (fds[1]);
        if (devNull >= 0) ::close (devNull);
        error = "fork failed";
        return false;
    }

    if (child == 0)
    {
        ::setpgid (0, 0); // своя группа: kill(-pgid) заденет всех потомков
        ::dup2 (fds[1], STDOUT_FILENO);
        ::dup2 (fds[1], STDERR_FILENO);
        if (devNull >= 0) ::dup2 (devNull, STDIN_FILENO);
        ::execve (argv[0], argv.data(), envp.data());
        ::_exit (127);
    }

    ::setpgid (child, child); // дублируем в родителе, чтобы не было гонки с kill()
    ::close (fds[1]);
    if (devNull >= 0) ::close (devNull);

    pid = child;
    readFd = fds[0];
    running = true;
    return true;
}

int ProcessRunner::read (char* buffer, int maxBytes)
{
    for (;;)
    {
        const auto n = ::read (readFd, buffer, (size_t) maxBytes);

        if (n < 0 && errno == EINTR)
            continue;

        return n > 0 ? (int) n : 0;
    }
}

int ProcessRunner::waitForExit()
{
    if (pid <= 0)
        return -1;

    if (! reaped)
    {
        int status = 0;

        while (::waitpid (pid, &status, 0) < 0 && errno == EINTR) {}

        reaped = true;
        running = false;

        if (WIFEXITED (status))
            exitCode = WEXITSTATUS (status);
        else if (WIFSIGNALED (status))
            exitCode = 128 + WTERMSIG (status);
    }

    return exitCode;
}

void ProcessRunner::killTree()
{
    if (running && pid > 0)
        ::kill (-pid, SIGKILL);
}

#endif
