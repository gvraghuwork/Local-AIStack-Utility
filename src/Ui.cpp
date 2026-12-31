#include "Ui.h"
#include <oleauto.h>

HBITMAP LoadPng(const wchar_t* name)
{
    UINT resId = 0;
    if (wcscmp(name, L"Led_On.png") == 0) resId = IDB_LED_ON;
    else if (wcscmp(name, L"Led_Off.png") == 0) resId = IDB_LED_OFF;
    if (!resId) return nullptr;

    HRSRC hRes = FindResourceW(g_hInstance, MAKEINTRESOURCEW(resId), L"PNG");
    if (!hRes) return nullptr;

    HGLOBAL hData = LoadResource(g_hInstance, hRes);
    if (!hData) return nullptr;

    void* pData = LockResource(hData);
    DWORD dataSize = SizeofResource(g_hInstance, hRes);
    if (!pData || dataSize == 0) return nullptr;

    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, dataSize);
    if (!hMem) return nullptr;
    void* pMem = GlobalLock(hMem);
    if (!pMem) { GlobalFree(hMem); return nullptr; }
    memcpy(pMem, pData, dataSize);
    GlobalUnlock(hMem);

    IStream* pStream = nullptr;
    if (CreateStreamOnHGlobal(hMem, TRUE, &pStream) != S_OK) return nullptr;

    Gdiplus::Bitmap src(pStream, FALSE);
    pStream->Release();
    if (src.GetLastStatus() != Gdiplus::Ok) return nullptr;

    int h = 30;
    int w = (int)(src.GetWidth() * h / (double)src.GetHeight());
    if (w < 1) w = 1;
    Gdiplus::Bitmap dst(w, h, PixelFormat24bppRGB);
    Gdiplus::Graphics g(&dst);
    g.Clear(Gdiplus::Color(255, 255, 255));
    g.DrawImage(&src, 0, 0, w, h);
    HBITMAP hbmp = nullptr;
    dst.GetHBITMAP(Gdiplus::Color(255, 255, 255), &hbmp);
    return hbmp;
}

void UpdateServerUI(ServerInfo& srv, int idx)
{
    if (srv.running)
    {
        SetWindowTextW(srv.hBtn, srv.btnStopText);
        if (idx == 0)
        {
            wchar_t lblText[128];
            swprintf_s(lblText, L"llama-swap Server running on port %d", g_serverPort);
            SetWindowTextW(srv.hLbl, lblText);
            if (g_hLblModelStatus) ShowWindow(g_hLblModelStatus, SW_SHOW);
        }
        else if (idx == 1)
        {
            wchar_t lblText[128];
            swprintf_s(lblText, L"WebUI Server running on port %d", g_webuiPort);
            SetWindowTextW(srv.hLbl, lblText);
        }
        else if (idx == 2)
        {
            wchar_t lblText[128];
            swprintf_s(lblText, L"Whisper Server running on port %d", g_whisperPort);
            SetWindowTextW(srv.hLbl, lblText);
        }
        else if (idx == 3)
        {
            wchar_t lblText[128];
            swprintf_s(lblText, L"TTS Server running on port %d", g_ttsPort);
            SetWindowTextW(srv.hLbl, lblText);
        }
        else
        {
            SetWindowTextW(srv.hLbl, srv.lblRunningText);
        }
        HBITMAP hbmp = LoadPng(L"Led_On.png");
        if (hbmp) { HBITMAP old = (HBITMAP)SendMessage(srv.hPic, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hbmp); if (old) DeleteObject(old); }
    }
    else
    {
        SetWindowTextW(srv.hBtn, srv.btnStartText);
        SetWindowTextW(srv.hLbl, srv.lblStoppedText);
        if (idx == 0 && g_hLblModelStatus) { SetWindowTextW(g_hLblModelStatus, L""); ShowWindow(g_hLblModelStatus, SW_HIDE); }
        HBITMAP hbmp = LoadPng(L"Led_Off.png");
        if (hbmp) { HBITMAP old = (HBITMAP)SendMessage(srv.hPic, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hbmp); if (old) DeleteObject(old); }
    }
}

void OpenConfigFile(const wchar_t* fileName)
{
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    wchar_t* slash = wcsrchr(exePath, L'\\');
    if (slash) *slash = 0;
    wchar_t path[MAX_PATH];
    swprintf_s(path, L"%s\\%s", exePath, fileName);

    if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES)
    {
        wchar_t msg[MAX_PATH + 64];
        swprintf_s(msg, L"Configuration file not found:\n%s", path);
        MessageBoxW(nullptr, msg, L"Config", MB_OK | MB_ICONWARNING);
        return;
    }
    ShellExecuteW(nullptr, L"open", L"notepad.exe", path, nullptr, SW_SHOW);
}

void UpdateServerStatusLabel()
{
    int runningCount = 0;
    bool llamaRunning = false;
    for (int i = 0; i < 4; i++) {
        if (g_servers[i].running) {
            runningCount++;
            if (i == 0) llamaRunning = true;
        }
    }

    wchar_t statusText[128];
    if (runningCount == 0) {
        swprintf_s(statusText, L"Server Status: All Stopped");
    } else if (runningCount == 4) {
        swprintf_s(statusText, L"Server Status: All Running");
    } else {
        swprintf_s(statusText, L"Server Status: %d/4 Running", runningCount);
    }
    SetWindowTextW(g_hLblServerStatus, statusText);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        {
            g_nid.cbSize = sizeof(NOTIFYICONDATA);
            g_nid.hWnd = hWnd;
            g_nid.uID = ID_TRAY_APP_ICON;
            g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
            g_nid.uCallbackMessage = WM_TRAYICON;
            g_nid.hIcon = LoadIcon(g_hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
            wcscpy_s(g_nid.szTip, L"Local AI Stack Utility");
            Shell_NotifyIcon(NIM_ADD, &g_nid);

            const int margin = 20;
            const int btnWidth = 140;
            const int ctrlHeight = 30;
            const int picSize = 30;
            const int spacing = 55;
            int yPos = margin;

            for (int i = 0; i < 4; i++)
            {
                int btnId = ID_BTN_LLAMA + i * 3;
                int picId = ID_PIC_LLAMA + i * 3;
                int lblId = ID_LBL_LLAMA + i * 3;
                if (i == 3) {
                    btnId = ID_BTN_TTS;
                    picId = ID_PIC_TTS;
                    lblId = ID_LBL_TTS;
                }
                g_servers[i].hBtn = CreateWindowW(L"BUTTON", g_servers[i].btnStartText, WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                    margin, yPos, btnWidth, ctrlHeight, hWnd, (HMENU)(INT_PTR)btnId, g_hInstance, nullptr);
                g_servers[i].hPic = CreateWindowW(L"STATIC", nullptr, WS_VISIBLE | WS_CHILD | SS_BITMAP | SS_CENTERIMAGE,
                    margin + btnWidth + margin, yPos, picSize, ctrlHeight, hWnd, (HMENU)(INT_PTR)picId, g_hInstance, nullptr);
                int lblX = margin + btnWidth + margin + picSize + margin;
                int lblWidth = 550 - lblX - margin;
                g_servers[i].hLbl = CreateWindowW(L"STATIC", g_servers[i].lblStoppedText, WS_VISIBLE | WS_CHILD | SS_LEFT | SS_CENTERIMAGE,
                    lblX, yPos, lblWidth, ctrlHeight, hWnd, (HMENU)(INT_PTR)lblId, g_hInstance, nullptr);
                UpdateServerUI(g_servers[i], i);
                yPos += spacing;
            }

            g_hLblServerStatus = CreateWindowW(L"STATIC", L"Server Status: All Stopped", WS_VISIBLE | WS_CHILD | SS_LEFT | SS_CENTERIMAGE,
                margin, yPos + 10, 550 - margin * 2, ctrlHeight, hWnd, (HMENU)ID_LBL_SERVER_STATUS, g_hInstance, nullptr);
            g_hLblModelStatus = CreateWindowW(L"STATIC", L"", WS_CHILD | SS_LEFT | SS_CENTERIMAGE,
                230, 20 + 22, 300, ctrlHeight, hWnd, (HMENU)ID_LBL_MODEL_STATUS, g_hInstance, nullptr);

            HMENU hSysMenu = GetSystemMenu(hWnd, FALSE);
            if (hSysMenu)
            {
                AppendMenu(hSysMenu, MF_SEPARATOR, 0, nullptr);
                AppendMenu(hSysMenu, MF_STRING, IDM_CONFIG_APP, L"Config App");
                AppendMenu(hSysMenu, MF_STRING, IDM_CONFIG_SERVER, L"Config Llama-Swap Server");
                AppendMenu(hSysMenu, MF_STRING, IDM_SETUP, L"Setup Local AI Stack");
                AppendMenu(hSysMenu, MF_STRING, IDM_HELP, L"Help");
                AppendMenu(hSysMenu, MF_STRING, IDM_ABOUT, L"About");
            }
        }
        break;

    case WM_TRAYICON:
        {
            if (lParam == WM_RBUTTONUP)
            {
                POINT pt;
                GetCursorPos(&pt);
                HMENU hMenu = CreatePopupMenu();

                if (g_isWindowVisible)
                {
                    AppendMenu(hMenu, MF_STRING, ID_TRAY_HIDE, L"Hide Window");
                }
                else
                {
                    AppendMenu(hMenu, MF_STRING, ID_TRAY_SHOW, L"Show Window");
                }
                AppendMenu(hMenu, MF_SEPARATOR, 0, nullptr);

                for (int i = 0; i < 4; i++)
                {
                    AppendMenu(hMenu, MF_STRING, g_servers[i].trayStartStopId,
                        g_servers[i].running ? g_servers[i].btnStopText : g_servers[i].btnStartText);
                }

                AppendMenu(hMenu, MF_SEPARATOR, 0, nullptr);

                bool anyRunning = false;
                for (int i = 0; i < 4; i++) {
                    if (g_servers[i].running) { anyRunning = true; break; }
                }

                if (anyRunning)
                    AppendMenu(hMenu, MF_STRING | MF_GRAYED | MF_DISABLED, ID_TRAY_EXIT, L"Exit (stop servers first)");
                else
                    AppendMenu(hMenu, MF_STRING, ID_TRAY_EXIT, L"Exit");

                SetForegroundWindow(hWnd);
                TrackPopupMenu(hMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hWnd, nullptr);
                DestroyMenu(hMenu);
            }
            else if (lParam == WM_LBUTTONDBLCLK)
            {
                if (g_isWindowVisible)
                {
                    ShowWindow(hWnd, SW_HIDE);
                    g_isWindowVisible = false;
                }
                else
                {
                    ShowWindow(hWnd, SW_SHOW);
                    SetForegroundWindow(hWnd);
                    g_isWindowVisible = true;
                }
            }
        }
        break;

    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            switch (wmId)
            {
            case ID_TRAY_SHOW:
                ShowWindow(hWnd, SW_SHOW);
                SetForegroundWindow(hWnd);
                g_isWindowVisible = true;
                break;
            case ID_TRAY_HIDE:
                ShowWindow(hWnd, SW_HIDE);
                g_isWindowVisible = false;
                break;
             case ID_TRAY_EXIT:
                {
                    bool anyRunning = false;
                    for (int i = 0; i < 4; i++) {
                        if (g_servers[i].running) { anyRunning = true; break; }
                    }
                    if (anyRunning) break;
                    Shell_NotifyIcon(NIM_DELETE, &g_nid);
                    DestroyWindow(hWnd);
                }
                break;
            case ID_TRAY_STARTSTOP_LLAMA:
            case ID_TRAY_STARTSTOP_WEBUI:
            case ID_TRAY_STARTSTOP_WHISPER:
            case ID_TRAY_STARTSTOP_TTS:
                {
                    int idx = -1;
                    for (int i = 0; i < 4; i++) {
                        if (g_servers[i].trayStartStopId == wmId) { idx = i; break; }
                    }
                    if (idx >= 0) {
                        if (idx == 3) {
                            if (g_servers[idx].running) StopServerProcess(idx); else StartServerProcess(idx);
                            g_servers[idx].running = g_ttsRunning;
                        } else {
                            if (g_servers[idx].running) StopServerProcess(idx); else StartServerProcess(idx);
                            g_servers[idx].running = (idx == 0) ? g_procRunning[0] : (idx == 1) ? g_procRunning[1] : g_procRunning[2];
                        }
                        UpdateServerUI(g_servers[idx], idx);
                        UpdateServerStatusLabel();
                    }
                }
                break;
            case ID_BTN_LLAMA:
            case ID_BTN_WEBUI:
            case ID_BTN_WHISPER:
            case ID_BTN_TTS:
                {
                    int idx = -1;
                    if (wmId == ID_BTN_TTS) idx = 3;
                    else idx = (wmId - ID_BTN_LLAMA) / 3;
                    if (idx >= 0 && idx < 4) {
                        if (idx == 3) {
                            if (g_servers[idx].running) StopServerProcess(idx); else StartServerProcess(idx);
                            g_servers[idx].running = g_ttsRunning;
                        } else {
                            if (g_servers[idx].running) StopServerProcess(idx); else StartServerProcess(idx);
                            g_servers[idx].running = (idx == 0) ? g_procRunning[0] : (idx == 1) ? g_procRunning[1] : g_procRunning[2];
                        }
                        UpdateServerUI(g_servers[idx], idx);
                        UpdateServerStatusLabel();
                    }
                }
                break;
            }
        }
        break;

    case WM_SYSCOMMAND:
        {
            int cmd = LOWORD(wParam);
            switch (cmd)
            {
            case IDM_CONFIG_APP:
                OpenConfigFile(L"LocalAIStackUtility.cfg");
                break;
            case IDM_CONFIG_SERVER:
                OpenConfigFile(L"config.yaml");
                break;
            case IDM_SETUP:
                ShellExecuteW(nullptr, L"open", L"https://github.com/gvraghuwork/Local-AIStack-Utility/blob/main/Installation.md", nullptr, nullptr, SW_SHOWNORMAL);
                break;
            case IDM_HELP:
                ShellExecuteW(nullptr, L"open", L"https://github.com/gvraghuwork/Local-AIStack-Utility/blob/main/ReadMe.md", nullptr, nullptr, SW_SHOWNORMAL);
                break;
            case IDM_ABOUT:
                {
                    SYSTEMTIME st;
                    GetLocalTime(&st);
                    static const wchar_t* months[] = {
                        L"January", L"February", L"March", L"April", L"May", L"June",
                        L"July", L"August", L"September", L"October", L"November", L"December"
                    };
                    wchar_t date[64];
                    swprintf_s(date, L"%02d-%s-%02d", st.wDay, months[st.wMonth - 1], st.wYear % 100);
                    wchar_t text[256];
                    swprintf_s(text, L"Author : Raghavendra Prasad\nversion: 1.0\nDate: %s", date);
                    MessageBoxW(hWnd, text, L"About Local AI Stack Utility", MB_OK | MB_ICONINFORMATION);
                }
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;

    case WM_DESTROY:
        Shell_NotifyIcon(NIM_DELETE, &g_nid);
        PostQuitMessage(0);
        break;

    case WM_CLOSE:
        {
            bool anyRunning = false;
            for (int i = 0; i < 4; i++) {
                if (g_servers[i].running) { anyRunning = true; break; }
            }
            if (anyRunning)
            {
                ShowWindow(hWnd, SW_HIDE);
                g_isWindowVisible = false;
            }
            else
            {
                Shell_NotifyIcon(NIM_DELETE, &g_nid);
                DestroyWindow(hWnd);
            }
        }
        return 0;

    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            RECT rect;
            GetClientRect(hWnd, &rect);
            FillRect(hdc, &rect, (HBRUSH)(COLOR_WINDOW + 1));
            EndPaint(hWnd, &ps);
        }
        break;

    case WM_CTLCOLORSTATIC:
        {
            HDC hdc = (HDC)wParam;
            HWND hCtrl = (HWND)lParam;
            SetBkColor(hdc, GetSysColor(COLOR_WINDOW));
            if (hCtrl == g_hLblModelStatus)
            {
                SetTextColor(hdc, RGB(0, 128, 0));
            }
            else
            {
                SetTextColor(hdc, RGB(0, 0, 0));
            }
            return (INT_PTR)GetSysColorBrush(COLOR_WINDOW);
        }
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}
