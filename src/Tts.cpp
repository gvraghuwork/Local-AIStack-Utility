#include "Tts.h"

void addCorsHeaders(httplib::Response& res)
{
    res.set_header("Access-Control-Allow-Origin", "*");
    res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    res.set_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
}

std::string sanitizeVoiceName(const std::string& voice)
{
    std::string out;
    out.reserve(voice.size());
    for (char c : voice)
    {
        if (c == '/' || c == '\\') continue;
        out.push_back(c);
    }
    size_t pos = 0;
    while ((pos = out.find("..", pos)) != std::string::npos)
    {
        out.erase(pos, 2);
    }
    return out;
}

bool contains_telugu_utf8(const std::string& text)
{
    for (size_t i = 0; i + 2 < text.size(); ++i) {
        unsigned char b1 = static_cast<unsigned char>(text[i]);
        unsigned char b2 = static_cast<unsigned char>(text[i + 1]);
        unsigned char b3 = static_cast<unsigned char>(text[i + 2]);
        if (b1 == 0xE0 && (b2 == 0xB0 || b2 == 0xB1) && (b3 >= 0x80 && b3 <= 0xBF)) {
            return true;
        }
    }
    return false;
}

bool RunPiper(const std::string& piperExe, const std::string& voicePath,
              const std::string& outputFile, const std::string& text)
{
    HANDLE hStdinRead = nullptr, hStdinWrite = nullptr;
    SECURITY_ATTRIBUTES sa = { sizeof(sa), nullptr, TRUE };
    if (!CreatePipe(&hStdinRead, &hStdinWrite, &sa, 0)) return false;
    SetHandleInformation(hStdinWrite, HANDLE_FLAG_INHERIT, 0);

    HANDLE hNul = CreateFileA("NUL", GENERIC_WRITE, FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hNul == INVALID_HANDLE_VALUE)
    {
        CloseHandle(hStdinRead);
        CloseHandle(hStdinWrite);
        return false;
    }

    STARTUPINFOA si = { sizeof(si) };
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = hStdinRead;
    si.hStdOutput = hNul;
    si.hStdError = hNul;

    std::string cmd = "\"" + piperExe + "\" --model \"" + voicePath + "\" --output_file \"" + outputFile + "\"";
    std::vector<char> cmdBuf(cmd.begin(), cmd.end());
    cmdBuf.push_back(0);

    PROCESS_INFORMATION pi = {};
    if (!CreateProcessA(nullptr, cmdBuf.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi))
    {
        CloseHandle(hStdinRead);
        CloseHandle(hStdinWrite);
        CloseHandle(hNul);
        return false;
    }
    CloseHandle(pi.hThread);
    CloseHandle(hStdinRead);
    CloseHandle(hNul);

    DWORD written = 0;
    WriteFile(hStdinWrite, text.c_str(), (DWORD)text.size(), &written, nullptr);
    CloseHandle(hStdinWrite);

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exitCode = 1;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hProcess);
    return exitCode == 0;
}

void TtsServer::start(int p)
{
    port = p;
    running = true;
    serverThread = std::thread([this]() {
        server.set_base_dir(".", "text/plain");

        server.Post("/api/tts", [this](const httplib::Request& req, httplib::Response& res) {
            addCorsHeaders(res);
            if (!running) {
                res.status = 503;
                res.set_content("TTS server stopping", "text/plain");
                return;
            }

            std::string text = req.get_param_value("text");
            std::string voice = req.get_param_value("voice");
            std::string language = req.get_param_value("language");

            if (text.empty()) {
                res.status = 400;
                res.set_content("Missing 'text' parameter", "text/plain");
                return;
            }

            std::string voiceModel;
            if (!voice.empty()) {
                voiceModel = voice;
            } else if (language == "te" || language == "telugu") {
                char telugu[MAX_PATH];
                WideCharToMultiByte(CP_UTF8, 0, g_ttsDefaultTelugu, -1, telugu, MAX_PATH, nullptr, nullptr);
                voiceModel = telugu;
            } else {
                char english[MAX_PATH];
                WideCharToMultiByte(CP_UTF8, 0, g_ttsDefaultEnglish, -1, english, MAX_PATH, nullptr, nullptr);
                voiceModel = english;
            }

            std::string voicePath;
            char voicesDir[MAX_PATH];
            WideCharToMultiByte(CP_UTF8, 0, g_ttsVoicesDir, -1, voicesDir, MAX_PATH, nullptr, nullptr);
            voicePath = std::string(voicesDir) + "\\" + voiceModel + ".onnx";

            struct stat buffer;
            if (stat(voicePath.c_str(), &buffer) != 0) {
                res.status = 404;
                res.set_content("Voice model not found: " + voiceModel, "text/plain");
                return;
            }

            char piperExe[MAX_PATH];
            WideCharToMultiByte(CP_UTF8, 0, g_ttsPiperExe, -1, piperExe, MAX_PATH, nullptr, nullptr);

            char tempPath[MAX_PATH];
            GetTempPathA(MAX_PATH, tempPath);
            std::string outputFile = std::string(tempPath) + "tts_output_" + std::to_string(GetCurrentThreadId()) + ".wav";

            std::lock_guard<std::mutex> lock(g_ttsMutex);
            if (!RunPiper(piperExe, voicePath, outputFile, text)) {
                res.status = 500;
                res.set_content("Piper execution failed", "text/plain");
                return;
            }

            FILE* f = nullptr;
            fopen_s(&f, outputFile.c_str(), "rb");
            if (!f) {
                res.status = 500;
                res.set_content("Failed to read generated audio", "text/plain");
                return;
            }
            fseek(f, 0, SEEK_END);
            long fsize = ftell(f);
            fseek(f, 0, SEEK_SET);
            std::vector<char> audioData(fsize);
            fread(audioData.data(), 1, fsize, f);
            fclose(f);

            DeleteFileA(outputFile.c_str());

            res.set_content(audioData.data(), audioData.size(), "audio/wav");
        });

        server.Get("/health", [this](const httplib::Request&, httplib::Response& res) {
            addCorsHeaders(res);
            res.set_content("OK", "text/plain");
        });

        server.Options("/v1/audio/speech", [](const httplib::Request&, httplib::Response& res) {
            addCorsHeaders(res);
            res.status = 200;
            res.set_content("", "text/plain");
        });

        server.Options("/v1/models", [](const httplib::Request&, httplib::Response& res) {
            addCorsHeaders(res);
            res.status = 200;
            res.set_content("", "text/plain");
        });

        server.Post("/v1/audio/speech", [this](const httplib::Request& req, httplib::Response& res) {
            addCorsHeaders(res);
            if (!running) {
                json err; err["error"] = "TTS server stopping";
                res.status = 503;
                res.set_content(err.dump(), "application/json");
                return;
            }

            json body;
            try {
                body = json::parse(req.body);
            } catch (...) {
                json err; err["error"] = "Invalid JSON body";
                res.status = 400;
                res.set_content(err.dump(), "application/json");
                return;
            }

            if (!body.contains("input") || !body["input"].is_string() ||
                body["input"].get<std::string>().empty())
            {
                json err; err["error"] = "Missing or empty 'input'";
                res.status = 400;
                res.set_content(err.dump(), "application/json");
                return;
            }
            std::string text = body["input"].get<std::string>();

            std::string voice;
            if (body.contains("voice") && body["voice"].is_string()) {
                voice = body["voice"].get<std::string>();
            }

            char voicesDir[MAX_PATH];
            WideCharToMultiByte(CP_UTF8, 0, g_ttsVoicesDir, -1, voicesDir, MAX_PATH, nullptr, nullptr);
            std::string voicesDirStr = std::string(voicesDir);

            char english[MAX_PATH];
            WideCharToMultiByte(CP_UTF8, 0, g_ttsDefaultEnglish, -1, english, MAX_PATH, nullptr, nullptr);
            char telugu[MAX_PATH];
            WideCharToMultiByte(CP_UTF8, 0, g_ttsDefaultTelugu, -1, telugu, MAX_PATH, nullptr, nullptr);

            static const std::vector<std::string> placeholders = {
                "auto", "default", "alloy", "echo", "fable", "onyx", "nova", "shimmer"
            };
            bool isPlaceholder = voice.empty();
            for (const auto& p2 : placeholders) {
                if (voice == p2) { isPlaceholder = true; break; }
            }

            std::string voiceModel;
            if (!isPlaceholder) {
                std::string candidatePath = voicesDirStr + "\\" + voice + ".onnx";
                struct stat st;
                if (stat(candidatePath.c_str(), &st) == 0) {
                    voiceModel = voice;
                } else {
                    isPlaceholder = true;
                }
            }

            if (voiceModel.empty()) {
                if (contains_telugu_utf8(text)) {
                    std::string tp = voicesDirStr + "\\" + std::string(telugu) + ".onnx";
                    struct stat st;
                    if (stat(tp.c_str(), &st) == 0) {
                        voiceModel = telugu;
                    } else {
                        voiceModel = english;
                    }
                } else {
                    voiceModel = english;
                }
            }

            voice = sanitizeVoiceName(voiceModel);
            std::string voicePath = voicesDirStr + "\\" + voice + ".onnx";

            struct stat buffer;
            if (stat(voicePath.c_str(), &buffer) != 0) {
                json err; err["error"] = "Voice model not found: " + voice;
                res.status = 404;
                res.set_content(err.dump(), "application/json");
                return;
            }

            char piperExe[MAX_PATH];
            WideCharToMultiByte(CP_UTF8, 0, g_ttsPiperExe, -1, piperExe, MAX_PATH, nullptr, nullptr);

            char tempPath[MAX_PATH];
            GetTempPathA(MAX_PATH, tempPath);
            std::string outputFile = std::string(tempPath) + "tts_openai_" + std::to_string(GetCurrentThreadId()) + ".wav";

            std::lock_guard<std::mutex> lock(g_ttsMutex);

            if (!RunPiper(piperExe, voicePath, outputFile, text)) {
                json err; err["error"] = "Piper execution failed";
                res.status = 500;
                res.set_content(err.dump(), "application/json");
                return;
            }

            FILE* f = nullptr;
            fopen_s(&f, outputFile.c_str(), "rb");
            if (!f) {
                json err; err["error"] = "Failed to read generated audio";
                res.status = 500;
                res.set_content(err.dump(), "application/json");
                return;
            }
            fseek(f, 0, SEEK_END);
            long fsize = ftell(f);
            fseek(f, 0, SEEK_SET);
            std::vector<char> audioData(fsize);
            fread(audioData.data(), 1, fsize, f);
            fclose(f);

            DeleteFileA(outputFile.c_str());

            if (audioData.empty()) {
                json err; err["error"] = "Piper returned empty audio";
                res.status = 500;
                res.set_content(err.dump(), "application/json");
                return;
            }

            res.set_content(audioData.data(), audioData.size(), "audio/wav");
        });

        server.Get("/v1/models", [this](const httplib::Request&, httplib::Response& res) {
            addCorsHeaders(res);
            json models;
            models["object"] = "list";
            models["data"] = json::array({ {{"id", "tts-1"}, {"object", "model"}} });
            res.set_content(models.dump(), "application/json");
        });

        server.listen("127.0.0.1", port);
    });
}

void TtsServer::stop()
{
    running = false;
    server.stop();
    if (serverThread.joinable()) {
        serverThread.join();
    }
}

TtsServer g_ttsServer;
HANDLE g_ttsThreadHandle = nullptr;
bool g_ttsRunning = false;
