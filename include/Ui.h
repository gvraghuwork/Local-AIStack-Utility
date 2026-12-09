#pragma once
#include "Macros.h"
#include "Server.h"

HBITMAP LoadPng(const wchar_t* name);
void UpdateServerUI(ServerInfo& srv, int idx);
void UpdateServerStatusLabel();
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);
