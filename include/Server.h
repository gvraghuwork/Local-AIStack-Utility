#pragma once
#include "Macros.h"
#include "Tts.h"
#include "Config.h"

DWORD WINAPI LogPumpThread(LPVOID param);
bool StartServerProcess(int idx);
void StopServerProcess(int idx);
