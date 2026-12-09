#include "Macros.h"

HINSTANCE g_hInstance = nullptr;
HWND g_hWnd = nullptr;
NOTIFYICONDATA g_nid = {};
bool g_isWindowVisible = true;

wchar_t g_llamaSwapPath[MAX_PATH] = L"C:\\AI\\bin\\llama-swap.exe";
wchar_t g_llamaSwapArgs[MAX_PATH] = L"-config config.yaml";
int g_serverPort = 8100;

wchar_t g_webuiExe[MAX_PATH] = L"G:\\OpenWebUI\\venv\\Scripts\\open-webui.exe";
wchar_t g_webuiHost[MAX_PATH] = L"0.0.0.0";
int g_webuiPort = 8200;
wchar_t g_dataDir[MAX_PATH] = L"I:\\WebUIData";

wchar_t g_whisperExe[MAX_PATH] = L"C:\\AI\\Bin\\whisper\\whisper-server.exe";
wchar_t g_whisperModel[MAX_PATH] = L"G:\\AIModels\\Voice\\STT\\ggml-base.en.bin";
int g_whisperPort = 8101;
wchar_t g_whisperLang[32] = L"en";
int g_whisperThreads = 8;
bool g_whisperNoGpu = true;
wchar_t g_whisperInferencePath[MAX_PATH] = L"/v1/audio/transcriptions";
bool g_whisperConvert = true;

wchar_t g_ttsPiperExe[MAX_PATH] = L"C:\\AI\\Bin\\piper\\piper.exe";
wchar_t g_ttsVoicesDir[MAX_PATH] = L"G:\\AIModels\\Voice\\TTS";
wchar_t g_ttsDefaultTelugu[MAX_PATH] = L"te_IN-padmavathi-medium";
wchar_t g_ttsDefaultEnglish[MAX_PATH] = L"en_US-lessac-medium";
int g_ttsPort = 8102;

std::vector<std::pair<std::wstring, std::wstring>> g_envVars;
std::mutex g_ttsMutex;

ServerInfo g_servers[4] = {
    { nullptr, nullptr, nullptr, false, ID_TRAY_STARTSTOP_LLAMA, L"llama-swap", L"Start llama-swap", L"Stop llama-swap", L"llama-swap Server running", L"llama-swap Server stopped" },
    { nullptr, nullptr, nullptr, false, ID_TRAY_STARTSTOP_WEBUI, L"WebUI", L"Start WebUI", L"Stop WebUI", L"WebUI Server running", L"WebUI Server stopped" },
    { nullptr, nullptr, nullptr, false, ID_TRAY_STARTSTOP_WHISPER, L"Whisper", L"Start Whisper", L"Stop Whisper", L"Whisper Server running", L"Whisper Server stopped" },
    { nullptr, nullptr, nullptr, false, ID_TRAY_STARTSTOP_TTS, L"TTS", L"Start TTS", L"Stop TTS", L"TTS Server running", L"TTS Server stopped" }
};

HWND g_hLblServerStatus = nullptr;
HWND g_hLblModelStatus = nullptr;
wchar_t g_currentModel[256] = L"";

PROCESS_INFORMATION g_procInfo[3] = {};
bool g_procRunning[4] = {};
Gdiplus::GdiplusStartupInput g_gdiplusStartupInput;
ULONG_PTR g_gdiplusToken = 0;
