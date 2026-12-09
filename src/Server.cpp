#include "Server.h"

DWORD WINAPI LogPumpThread(LPVOID param)
{
    HANDLE hRead = (HANDLE)param;
    char buf[4096];
    DWORD read = 0;
    std::string leftover;
    while (ReadFile(hRead, buf, sizeof(buf)-1, &read, nullptr) && read > 0)
    {
        buf[read] = 0;
        leftover += buf;
        size_t pos;
        while ((pos = leftover.find('\n')) != std::string::npos)
        {
            std::string line = leftover.substr(0, pos);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            wchar_t wline[4096];
            MultiByteToWideChar(CP_UTF8, 0, line.c_str(), -1, wline, 4096);
            WriteLogLine(wline);
            const wchar_t* open = wcschr(wline, L'<');
            const wchar_t* close = open ? wcschr(open, L'>') : nullptr;
            if (open && close && close > open + 1)
            {
                size_t len = close - open - 1;
                if (len < 256)
                {
                    wcsncpy_s(g_currentModel, open + 1, len);
                    g_currentModel[len] = 0;
                    wchar_t lbl[512];
                    swprintf_s(lbl, L"Selected model: %s", g_currentModel);
                    if (g_hLblModelStatus) SetWindowTextW(g_hLblModelStatus, lbl);
                }
            }
            leftover.erase(0, pos + 1);
        }
    }
    if (!leftover.empty())
    {
        wchar_t wline[4096];
        MultiByteToWideChar(CP_UTF8, 0, leftover.c_str(), -1, wline, 4096);
        WriteLogLine(wline);
        const wchar_t* open = wcschr(wline, L'<');
        const wchar_t* close = open ? wcschr(open, L'>') : nullptr;
        if (open && close && close > open + 1)
        {
            size_t len = close - open - 1;
            if (len < 256)
            {
                wcsncpy_s(g_currentModel, open + 1, len);
                g_currentModel[len] = 0;
                wchar_t lbl[512];
                swprintf_s(lbl, L"Selected model: %s", g_currentModel);
                if (g_hLblModelStatus) SetWindowTextW(g_hLblModelStatus, lbl);
            }
        }
    }
    CloseHandle(hRead);
    return 0;
}

bool StartServerProcess(int idx)
{
    LoadOrCreateConfig();
    EnsureConfigYaml();
    if (idx == 0)
    {
        if (g_procRunning[0]) return true;
        wchar_t msg[512];
        swprintf_s(msg, L"Starting process: %s", g_llamaSwapPath);
        WriteLogLine(msg);

        HANDLE hReadPipe = nullptr, hWritePipe = nullptr;
        SECURITY_ATTRIBUTES sa = { sizeof(sa), nullptr, TRUE };
        if (!CreatePipe(&hReadPipe, &hWritePipe, &sa, 0))
        {
            WriteLogLine(L"Failed to create pipe");
            return false;
        }
        SetHandleInformation(hReadPipe, HANDLE_FLAG_INHERIT, 0);

        STARTUPINFOW si = { sizeof(si) };
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdOutput = hWritePipe;
        si.hStdError = hWritePipe;
        si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

        wchar_t listenArg[MAX_PATH];
        swprintf_s(listenArg, L"-listen 127.0.0.1:%d", g_serverPort);
        std::wstring cmdLine = L"\"" + std::wstring(g_llamaSwapPath) + L"\" " + std::wstring(g_llamaSwapArgs) + L" " + std::wstring(listenArg);
        if (CreateProcessW(nullptr, (LPWSTR)cmdLine.c_str(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &g_procInfo[0]))
        {
            CloseHandle(hWritePipe);
            g_procRunning[0] = true;
            CreateThread(nullptr, 0, LogPumpThread, hReadPipe, 0, nullptr);
            WriteLogLine(L"Process started successfully");
            return true;
        }
        CloseHandle(hWritePipe);
        CloseHandle(hReadPipe);
        swprintf_s(msg, L"Failed to start process, error=%lu", GetLastError());
        WriteLogLine(msg);
        return false;
    }
    if (idx == 1)
    {
        if (g_procRunning[1]) return true;
        ApplyEnvironment();
        EnsureWebUIDirs();
        wchar_t msg[512];
        swprintf_s(msg, L"Starting WebUI: %s", g_webuiExe);
        WriteLogLine(msg);

        HANDLE hReadPipe = nullptr, hWritePipe = nullptr;
        SECURITY_ATTRIBUTES sa = { sizeof(sa), nullptr, TRUE };
        if (!CreatePipe(&hReadPipe, &hWritePipe, &sa, 0))
        {
            WriteLogLine(L"Failed to create pipe");
            return false;
        }
        SetHandleInformation(hReadPipe, HANDLE_FLAG_INHERIT, 0);

        STARTUPINFOW si = { sizeof(si) };
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdOutput = hWritePipe;
        si.hStdError = hWritePipe;
        si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

        wchar_t portArg[32];
        swprintf_s(portArg, L"--port %d", g_webuiPort);
        std::wstring cmdLine = L"\"" + std::wstring(g_webuiExe) + L"\" serve --host " + std::wstring(g_webuiHost) + L" " + std::wstring(portArg);
        if (CreateProcessW(nullptr, (LPWSTR)cmdLine.c_str(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &g_procInfo[1]))
        {
            CloseHandle(hWritePipe);
            g_procRunning[1] = true;
            CreateThread(nullptr, 0, LogPumpThread, hReadPipe, 0, nullptr);
            WriteLogLine(L"WebUI started successfully");
            return true;
        }
        CloseHandle(hWritePipe);
        CloseHandle(hReadPipe);
        swprintf_s(msg, L"Failed to start WebUI, error=%lu", GetLastError());
        WriteLogLine(msg);
        return false;
    }
    if (idx == 2)
    {
        if (g_procRunning[2]) return true;
        wchar_t msg[512];
        swprintf_s(msg, L"Starting Whisper: %s", g_whisperExe);
        WriteLogLine(msg);
        HANDLE hReadPipe = nullptr, hWritePipe = nullptr;
        SECURITY_ATTRIBUTES sa = { sizeof(sa), nullptr, TRUE };
        if (!CreatePipe(&hReadPipe, &hWritePipe, &sa, 0)) { WriteLogLine(L"Failed to create pipe"); return false; }
        SetHandleInformation(hReadPipe, HANDLE_FLAG_INHERIT, 0);
        STARTUPINFOW si = { sizeof(si) };
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdOutput = hWritePipe;
        si.hStdError = hWritePipe;
        si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        std::wstring cmdLine = L"\"" + std::wstring(g_whisperExe) + L"\" -m \"" + std::wstring(g_whisperModel) + L"\" -l " + std::wstring(g_whisperLang) + L" -t " + std::to_wstring(g_whisperThreads);
        if (g_whisperNoGpu) cmdLine += L" --no-gpu";
        wchar_t portArg[32]; swprintf_s(portArg, L" --port %d", g_whisperPort);
        cmdLine += portArg;
        cmdLine += L" --inference-path " + std::wstring(g_whisperInferencePath);
        if (g_whisperConvert) cmdLine += L" --convert";
        if (CreateProcessW(nullptr, (LPWSTR)cmdLine.c_str(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &g_procInfo[2]))
        {
            CloseHandle(hWritePipe);
            g_procRunning[2] = true;
            CreateThread(nullptr, 0, LogPumpThread, hReadPipe, 0, nullptr);
            WriteLogLine(L"Whisper started successfully");
            return true;
        }
        CloseHandle(hWritePipe);
        CloseHandle(hReadPipe);
        swprintf_s(msg, L"Failed to start Whisper, error=%lu", GetLastError());
        WriteLogLine(msg);
        return false;
    }
    if (idx == 3)
    {
        if (g_ttsRunning) return true;
        wchar_t msg[512];
        swprintf_s(msg, L"Starting TTS server on port %d", g_ttsPort);
        WriteLogLine(msg);
        g_ttsServer.start(g_ttsPort);
        g_ttsRunning = true;
        WriteLogLine(L"TTS server started successfully");
        return true;
    }
    return true;
}

void StopServerProcess(int idx)
{
    if (idx == 0)
    {
        if (!g_procRunning[0]) return;
        WriteLogLine(L"Stopping process");
        TerminateProcess(g_procInfo[0].hProcess, 0);
        CloseHandle(g_procInfo[0].hProcess);
        CloseHandle(g_procInfo[0].hThread);
        ZeroMemory(&g_procInfo[0], sizeof(g_procInfo[0]));
        g_procRunning[0] = false;
    }
    else if (idx == 1)
    {
        if (!g_procRunning[1]) return;
        WriteLogLine(L"Stopping WebUI");
        TerminateProcess(g_procInfo[1].hProcess, 0);
        CloseHandle(g_procInfo[1].hProcess);
        CloseHandle(g_procInfo[1].hThread);
        ZeroMemory(&g_procInfo[1], sizeof(g_procInfo[1]));
        g_procRunning[1] = false;
    }
    else if (idx == 2)
    {
        if (!g_procRunning[2]) return;
        WriteLogLine(L"Stopping Whisper");
        TerminateProcess(g_procInfo[2].hProcess, 0);
        CloseHandle(g_procInfo[2].hProcess);
        CloseHandle(g_procInfo[2].hThread);
        ZeroMemory(&g_procInfo[2], sizeof(g_procInfo[2]));
        g_procRunning[2] = false;
    }
    else if (idx == 3)
    {
        if (!g_ttsRunning) return;
        WriteLogLine(L"Stopping TTS server");
        g_ttsServer.stop();
        g_ttsRunning = false;
    }
}
