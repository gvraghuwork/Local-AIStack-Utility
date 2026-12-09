#pragma once
#include "Macros.h"

struct TtsServer {
    httplib::Server server;
    std::atomic<bool> running{false};
    std::thread serverThread;
    int port = 8102;

    void start(int p);
    void stop();
};

extern TtsServer g_ttsServer;
extern HANDLE g_ttsThreadHandle;
extern bool g_ttsRunning;

void addCorsHeaders(httplib::Response& res);
std::string sanitizeVoiceName(const std::string& voice);
bool contains_telugu_utf8(const std::string& text);
bool RunPiper(const std::string& piperExe, const std::string& voicePath,
              const std::string& outputFile, const std::string& text);
