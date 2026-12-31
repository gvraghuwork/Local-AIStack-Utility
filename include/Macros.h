#pragma once

#include <winsock2.h>
#include <ws2tcpip.h>
#include <shellapi.h>
#include <string>
#include <cstring>
#include <cstdio>
#include <ctime>
#include <io.h>
#include <vector>
#include <utility>
#include <map>
#include <gdiplus.h>
#include <thread>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <queue>
#include "httplib.h"
#include "json.hpp"
#include "../Res/Resource.h"

using json = nlohmann::json;

#pragma comment(lib, "gdiplus.lib")

#define ID_TRAY_APP_ICON        1001
#define ID_TRAY_EXIT            1002
#define ID_TRAY_SHOW            1003
#define ID_TRAY_HIDE            1004
#define ID_TRAY_STARTSTOP_LLAMA 1005
#define ID_TRAY_STARTSTOP_WEBUI 1006
#define ID_TRAY_STARTSTOP_WHISPER 1007
#define ID_TRAY_STARTSTOP_TTS   1008
#define WM_TRAYICON             (WM_USER + 1)
#define ID_BTN_LLAMA            2001
#define ID_PIC_LLAMA            2002
#define ID_LBL_LLAMA            2003
#define ID_BTN_WEBUI            2004
#define ID_PIC_WEBUI            2005
#define ID_LBL_WEBUI            2006
#define ID_BTN_WHISPER          2007
#define ID_PIC_WHISPER          2008
#define ID_LBL_WHISPER          2009
#define ID_BTN_TTS              2010
#define ID_PIC_TTS              2011
#define ID_LBL_TTS              2012
#define ID_LBL_SERVER_STATUS    2013
#define ID_LBL_MODEL_STATUS     2014

#define IDM_CONFIG_APP        4001
#define IDM_CONFIG_SERVER     4002
#define IDM_SETUP             4003
#define IDM_HELP              4004
#define IDM_ABOUT             4005

#define STR_HELPER(x)         #x
#define STR(x)                STR_HELPER(x)

#define APP_VERSION_MAJOR     1
#define APP_VERSION_MINOR     2
#define APP_VERSION_PATCH     0
#define APP_VERSION_STR       STR(APP_VERSION_MAJOR) L"." STR(APP_VERSION_MINOR) L"." STR(APP_VERSION_PATCH)

extern HINSTANCE g_hInstance;
extern HWND g_hWnd;
extern NOTIFYICONDATA g_nid;
extern bool g_isWindowVisible;

extern wchar_t g_llamaSwapPath[MAX_PATH];
extern wchar_t g_llamaSwapArgs[MAX_PATH];
extern int g_serverPort;

extern wchar_t g_webuiExe[MAX_PATH];
extern wchar_t g_webuiHost[MAX_PATH];
extern int g_webuiPort;
extern wchar_t g_dataDir[MAX_PATH];

extern wchar_t g_whisperExe[MAX_PATH];
extern wchar_t g_whisperModel[MAX_PATH];
extern int g_whisperPort;
extern wchar_t g_whisperLang[32];
extern int g_whisperThreads;
extern bool g_whisperNoGpu;
extern wchar_t g_whisperInferencePath[MAX_PATH];
extern bool g_whisperConvert;

extern wchar_t g_ttsPiperExe[MAX_PATH];
extern wchar_t g_ttsVoicesDir[MAX_PATH];
extern wchar_t g_ttsDefaultTelugu[MAX_PATH];
extern wchar_t g_ttsDefaultEnglish[MAX_PATH];
extern int g_ttsPort;

extern std::vector<std::pair<std::wstring, std::wstring>> g_envVars;
extern std::mutex g_ttsMutex;

struct ServerInfo {
    HWND hBtn = nullptr;
    HWND hPic = nullptr;
    HWND hLbl = nullptr;
    bool running = false;
    int trayStartStopId = 0;
    const wchar_t* name = nullptr;
    const wchar_t* btnStartText = nullptr;
    const wchar_t* btnStopText = nullptr;
    const wchar_t* lblRunningText = nullptr;
    const wchar_t* lblStoppedText = nullptr;
};

extern ServerInfo g_servers[4];

extern HWND g_hLblServerStatus;
extern HWND g_hLblModelStatus;
extern wchar_t g_currentModel[256];

extern PROCESS_INFORMATION g_procInfo[3];
extern bool g_procRunning[4];
extern Gdiplus::GdiplusStartupInput g_gdiplusStartupInput;
extern ULONG_PTR g_gdiplusToken;
