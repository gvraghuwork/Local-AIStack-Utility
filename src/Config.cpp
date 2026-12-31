#include "Config.h"

bool GetEnvDefault(const wchar_t *key, wchar_t *out, size_t sz)
{
    if (wcscmp(key, L"HF_HOME") == 0)
    {
        wcscpy_s(out, sz, L"hf_cache");
        return true;
    }
    if (wcscmp(key, L"TORCH_HOME") == 0)
    {
        wcscpy_s(out, sz, L"torch_cache");
        return true;
    }
    if (wcscmp(key, L"TEMP") == 0)
    {
        wcscpy_s(out, sz, L"temp");
        return true;
    }
    if (wcscmp(key, L"TMP") == 0)
    {
        wcscpy_s(out, sz, L"temp");
        return true;
    }
    if (wcscmp(key, L"WEBUI_SECRET_KEY_FILE") == 0)
    {
        wcscpy_s(out, sz, L".webui_secret_key");
        return true;
    }
    static const struct
    {
        const wchar_t *k;
        const wchar_t *v;
    } fixed[] = {
        {L"ENABLE_OLLAMA_API", L"False"},
        {L"OPENAI_API_BASE_URL", L"http://127.0.0.1"},
        {L"OPENAI_API_KEY", L"sk-local"},
        {L"RAG_EMBEDDING_ENGINE", L"openai"},
        {L"RAG_OPENAI_API_BASE_URL", L"http://127.0.0.1"},
        {L"RAG_OPENAI_API_KEY", L"sk-local"},
        {L"RAG_EMBEDDING_MODEL", L"granite-embed-r2"},
        {L"AUDIO_STT_ENGINE", L"openai"},
        {L"AUDIO_STT_MODEL", L"whisper-1"},
        {L"AUDIO_TTS_ENGINE", L"openai"},
        {L"AUDIO_TTS_MODEL", L"tts-1"},
        {L"AUDIO_TTS_VOICE", L"auto"},
        {L"ENABLE_IMAGE_GENERATION", L"True"},
        {L"IMAGE_GENERATION_ENGINE", L"openai"},
        {L"IMAGE_GENERATION_MODEL", L"flux3-klein-8gb"},
        {L"SCARF_NO_ANALYTICS", L"True"},
        {L"DO_NOT_TRACK", L"True"},
        {L"ANONYMIZED_TELEMETRY", L"False"},
        {L"PYTHONUTF8", L"1"},
        {L"PYTHONIOENCODING", L"utf-8"}};
    for (auto &f : fixed)
    {
        if (wcscmp(key, f.k) == 0)
        {
            wcscpy_s(out, sz, f.v);
            return true;
        }
    }
    return false;
}

void ApplyEnvironment()
{
    wchar_t keyPath[MAX_PATH];
    swprintf_s(keyPath, L"%s\\.webui_secret_key", g_dataDir);
    wchar_t keyValue[MAX_PATH] = L"";
    FILE *kf = nullptr;
    if (_wfopen_s(&kf, keyPath, L"r") == 0 && kf)
    {
        wchar_t raw[MAX_PATH] = {};
        if (fgetws(raw, MAX_PATH, kf))
        {
            size_t len = wcslen(raw);
            while (len > 0 && (raw[len - 1] == L'\n' || raw[len - 1] == L'\r' || raw[len - 1] == L' ' || raw[len - 1] == L'\t'))
                raw[--len] = 0;
        }
        wcscpy_s(keyValue, raw);
        fclose(kf);
    }

    SetEnvironmentVariableW(L"DATA_DIR", g_dataDir);
    SetEnvironmentVariableW(L"WEBUI_SECRET_KEY", keyValue);
    SetEnvironmentVariableW(L"WEBUI_SECRET_KEY_FILE", keyPath);
    for (auto &kv : g_envVars)
    {
        wchar_t resolved[MAX_PATH] = {};
        if (wcscmp(kv.first.c_str(), L"HF_HOME") == 0 ||
            wcscmp(kv.first.c_str(), L"TORCH_HOME") == 0 ||
            wcscmp(kv.first.c_str(), L"TEMP") == 0 ||
            wcscmp(kv.first.c_str(), L"TMP") == 0)
        {
            if (kv.second.find(L":\\") != std::wstring::npos)
                wcscpy_s(resolved, kv.second.c_str());
            else
                swprintf_s(resolved, L"%s\\%s", g_dataDir, kv.second.c_str());
        }
        else if (wcscmp(kv.first.c_str(), L"WEBUI_SECRET_KEY_FILE") == 0)
        {
            if (kv.second.find(L":\\") != std::wstring::npos)
                wcscpy_s(resolved, kv.second.c_str());
            else
                swprintf_s(resolved, L"%s\\%s", g_dataDir, kv.second.c_str());
        }
        else
        {
            wcscpy_s(resolved, kv.second.c_str());
        }
        SetEnvironmentVariableW(kv.first.c_str(), resolved);
    }
}

void EnsureWebUIDirs()
{
    wchar_t dir[MAX_PATH];
    swprintf_s(dir, L"%s", g_dataDir);
    CreateDirectoryW(dir, nullptr);
    swprintf_s(dir, L"%s\\hf_cache", g_dataDir);
    CreateDirectoryW(dir, nullptr);
    swprintf_s(dir, L"%s\\torch_cache", g_dataDir);
    CreateDirectoryW(dir, nullptr);
    swprintf_s(dir, L"%s\\temp", g_dataDir);
    CreateDirectoryW(dir, nullptr);
}

void LoadOrCreateConfig()
{
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    wchar_t *slash = wcsrchr(exePath, L'\\');
    if (slash)
        *slash = 0;
    wchar_t cfgPath[MAX_PATH];
    swprintf_s(cfgPath, L"%s\\LocalAIStackUtility.cfg", exePath);

    bool cfgMissing = !GetFileAttributesW(cfgPath) || GetFileAttributesW(cfgPath) == INVALID_FILE_ATTRIBUTES;

    if (cfgMissing)
    {
        char def[8192] = {};
        int n = 0;
        char exeN[MAX_PATH], hostN[MAX_PATH], dataN[MAX_PATH];
        WideCharToMultiByte(CP_UTF8, 0, g_webuiExe, -1, exeN, MAX_PATH, nullptr, nullptr);
        WideCharToMultiByte(CP_UTF8, 0, g_webuiHost, -1, hostN, MAX_PATH, nullptr, nullptr);
        WideCharToMultiByte(CP_UTF8, 0, g_dataDir, -1, dataN, MAX_PATH, nullptr, nullptr);

        n += sprintf_s(def + n, 8192 - n, "sd_server=C:\\AI\\bin\\sd\\sd-server.exe\r\n");
        n += sprintf_s(def + n, 8192 - n, "llama_swap=C:\\AI\\bin\\llama-swap.exe\r\n");
        n += sprintf_s(def + n, 8192 - n, "llama_swap_args=-config config.yaml\r\n");
        n += sprintf_s(def + n, 8192 - n, "llama_swap_port=8100\r\n");
        n += sprintf_s(def + n, 8192 - n, "webui_exe=%s\r\n", exeN);
        n += sprintf_s(def + n, 8192 - n, "webui_host=%s\r\n", hostN);
        n += sprintf_s(def + n, 8192 - n, "webui_port=%d\r\n", g_webuiPort);
        n += sprintf_s(def + n, 8192 - n, "Whisper_Binary=C:\\AI\\Bin\\whisper\\whisper-server.exe\r\n");
        n += sprintf_s(def + n, 8192 - n, "Whisper_Model=G:\\AIModels\\Voice\\STT\\ggml-base.en.bin\r\n");
        n += sprintf_s(def + n, 8192 - n, "Whisper_Port=%d\r\n", g_whisperPort);
        n += sprintf_s(def + n, 8192 - n, "Whisper_Language=en\r\n");
        n += sprintf_s(def + n, 8192 - n, "Whisper_Threads=8\r\n");
        n += sprintf_s(def + n, 8192 - n, "Whisper_NoGpu=true\r\n");
        n += sprintf_s(def + n, 8192 - n, "Whisper_InferencePath=/v1/audio/transcriptions\r\n");
        n += sprintf_s(def + n, 8192 - n, "Whisper_Convert=true\r\n");
        n += sprintf_s(def + n, 8192 - n, "TTS_Piper_Exe=C:\\AI\\Bin\\piper\\piper.exe\r\n");
        n += sprintf_s(def + n, 8192 - n, "TTS_Voices_Dir=G:\\AIModels\\Voice\\TTS\r\n");
        n += sprintf_s(def + n, 8192 - n, "TTS_Default_Telugu=te_IN-padmavathi-medium\r\n");
        n += sprintf_s(def + n, 8192 - n, "TTS_Default_English=en_US-lessac-medium\r\n");
        n += sprintf_s(def + n, 8192 - n, "TTS_Port=%d\r\n", g_ttsPort);
        n += sprintf_s(def + n, 8192 - n, "OPEN_WebUI_Data_dir=%s\r\n", dataN);
        n += sprintf_s(def + n, 8192 - n, "WEBUI_SECRET_KEY_FILE=.webui_secret_key\r\n");
        n += sprintf_s(def + n, 8192 - n, "HF_HOME=hf_cache\r\n");
        n += sprintf_s(def + n, 8192 - n, "TORCH_HOME=torch_cache\r\n");
        n += sprintf_s(def + n, 8192 - n, "TEMP=temp\r\n");
        n += sprintf_s(def + n, 8192 - n, "TMP=temp\r\n");
        n += sprintf_s(def + n, 8192 - n, "ENABLE_OLLAMA_API=False\r\n");
        n += sprintf_s(def + n, 8192 - n, "OPENAI_API_BASE_URL=http://127.0.0.1\r\n");
        n += sprintf_s(def + n, 8192 - n, "OPENAI_API_KEY=sk-local\r\n");
        n += sprintf_s(def + n, 8192 - n, "RAG_EMBEDDING_ENGINE=openai\r\n");
        n += sprintf_s(def + n, 8192 - n, "RAG_OPENAI_API_BASE_URL=http://127.0.0.1\r\n");
        n += sprintf_s(def + n, 8192 - n, "RAG_OPENAI_API_KEY=sk-local\r\n");
        n += sprintf_s(def + n, 8192 - n, "RAG_EMBEDDING_MODEL=granite-embed-r2\r\n");
        n += sprintf_s(def + n, 8192 - n, "AUDIO_STT_ENGINE=openai\r\n");
        n += sprintf_s(def + n, 8192 - n, "AUDIO_STT_MODEL=whisper-1\r\n");
        n += sprintf_s(def + n, 8192 - n, "AUDIO_TTS_ENGINE=openai\r\n");
        n += sprintf_s(def + n, 8192 - n, "AUDIO_TTS_MODEL=tts-1\r\n");
        n += sprintf_s(def + n, 8192 - n, "AUDIO_TTS_VOICE=auto\r\n");
        n += sprintf_s(def + n, 8192 - n, "ENABLE_IMAGE_GENERATION=True\r\n");
        n += sprintf_s(def + n, 8192 - n, "IMAGE_GENERATION_ENGINE=openai\r\n");
        n += sprintf_s(def + n, 8192 - n, "IMAGE_GENERATION_MODEL=flux3-klein-8gb\r\n");
        n += sprintf_s(def + n, 8192 - n, "SCARF_NO_ANALYTICS=True\r\n");
        n += sprintf_s(def + n, 8192 - n, "DO_NOT_TRACK=True\r\n");
        n += sprintf_s(def + n, 8192 - n, "ANONYMIZED_TELEMETRY=False\r\n");
        n += sprintf_s(def + n, 8192 - n, "PYTHONUTF8=1\r\n");
        n += sprintf_s(def + n, 8192 - n, "PYTHONIOENCODING=utf-8\r\n");

        HANDLE h = CreateFileW(cfgPath, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE)
        {
            DWORD w;
            WriteFile(h, def, (DWORD)strlen(def), &w, nullptr);
            CloseHandle(h);
        }
    }

    char buf[8192] = {};
    HANDLE h = CreateFileW(cfgPath, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE)
    {
        DWORD r;
        ReadFile(h, buf, sizeof(buf) - 1, &r, nullptr);
        buf[r] = 0;
        CloseHandle(h);
    }
    char *ctx = nullptr;
    char *line = strtok_s(buf, "\r\n", &ctx);
    while (line)
    {
        char *eq = strchr(line, '=');
        if (eq)
        {
            *eq = 0;
            char *key = line;
            char *val = eq + 1;
            wchar_t wkey[MAX_PATH], wval[MAX_PATH];
            MultiByteToWideChar(CP_UTF8, 0, key, -1, wkey, MAX_PATH);
            MultiByteToWideChar(CP_UTF8, 0, val, -1, wval, MAX_PATH);
            if (wcscmp(wkey, L"llama_swap") == 0)
                wcscpy_s(g_llamaSwapPath, wval);
            else if (wcscmp(wkey, L"llama_swap_args") == 0)
                wcscpy_s(g_llamaSwapArgs, wval);
            else if (wcscmp(wkey, L"llama_swap_port") == 0)
                g_serverPort = _wtoi(wval);
            else if (wcscmp(wkey, L"webui_exe") == 0)
                wcscpy_s(g_webuiExe, wval);
            else if (wcscmp(wkey, L"webui_host") == 0)
                wcscpy_s(g_webuiHost, wval);
            else if (wcscmp(wkey, L"webui_port") == 0)
                g_webuiPort = _wtoi(wval);
            else if (wcscmp(wkey, L"Whisper_Binary") == 0)
                wcscpy_s(g_whisperExe, wval);
            else if (wcscmp(wkey, L"Whisper_Model") == 0)
                wcscpy_s(g_whisperModel, wval);
            else if (wcscmp(wkey, L"Whisper_Port") == 0)
                g_whisperPort = _wtoi(wval);
            else if (wcscmp(wkey, L"Whisper_Language") == 0)
                wcscpy_s(g_whisperLang, wval);
            else if (wcscmp(wkey, L"Whisper_Threads") == 0)
                g_whisperThreads = _wtoi(wval);
            else if (wcscmp(wkey, L"Whisper_NoGpu") == 0)
                g_whisperNoGpu = (_wcsicmp(wval, L"true") == 0);
            else if (wcscmp(wkey, L"Whisper_InferencePath") == 0)
                wcscpy_s(g_whisperInferencePath, wval);
            else if (wcscmp(wkey, L"Whisper_Convert") == 0)
                g_whisperConvert = (_wcsicmp(wval, L"true") == 0);
            else if (wcscmp(wkey, L"TTS_Piper_Exe") == 0)
                wcscpy_s(g_ttsPiperExe, wval);
            else if (wcscmp(wkey, L"TTS_Voices_Dir") == 0)
                wcscpy_s(g_ttsVoicesDir, wval);
            else if (wcscmp(wkey, L"TTS_Default_Telugu") == 0)
                wcscpy_s(g_ttsDefaultTelugu, wval);
            else if (wcscmp(wkey, L"TTS_Default_English") == 0)
                wcscpy_s(g_ttsDefaultEnglish, wval);
            else if (wcscmp(wkey, L"TTS_Port") == 0)
                g_ttsPort = _wtoi(wval);
            else if (wcscmp(wkey, L"OPEN_WebUI_Data_dir") == 0)
                wcscpy_s(g_dataDir, wval);
            else
            {
                g_envVars.push_back({wkey, wval});
            }
        }
        line = strtok_s(nullptr, "\r\n", &ctx);
    }

    static const wchar_t *g_envKeys[] = {
        L"HF_HOME", L"TORCH_HOME", L"TEMP", L"TMP",
        L"ENABLE_OLLAMA_API", L"OPENAI_API_BASE_URL", L"OPENAI_API_KEY",
        L"RAG_EMBEDDING_ENGINE", L"RAG_OPENAI_API_BASE_URL", L"RAG_OPENAI_API_KEY", L"RAG_EMBEDDING_MODEL",
        L"AUDIO_STT_ENGINE", L"AUDIO_STT_MODEL", L"AUDIO_TTS_ENGINE", L"AUDIO_TTS_MODEL", L"AUDIO_TTS_VOICE",
        L"ENABLE_IMAGE_GENERATION", L"IMAGE_GENERATION_ENGINE", L"IMAGE_GENERATION_MODEL",
        L"SCARF_NO_ANALYTICS", L"DO_NOT_TRACK", L"ANONYMIZED_TELEMETRY", L"WEBUI_SECRET_KEY_FILE",
        L"PYTHONUTF8", L"PYTHONIOENCODING"};
    for (const wchar_t *ek : g_envKeys)
    {
        bool found = false;
        for (auto &kv : g_envVars)
        {
            if (kv.first == ek)
            {
                found = true;
                break;
            }
        }
        if (!found)
        {
            wchar_t defVal[MAX_PATH];
            if (GetEnvDefault(ek, defVal, MAX_PATH))
                g_envVars.push_back({ek, defVal});
        }
    }
}

const char *DEFAULT_CONFIG_YAML = R"(# ==============================================================================
# LLAMA-SWAP MASTER CONFIGURATION
# Hardware Target : NVIDIA RTX 5060 (8GB VRAM) | Windows 11 | 32GB System RAM
# Entrypoint      : http://127.0.0.1:8100 (All clients: Open WebUI, SurfSense, Kilo Code)
# ==============================================================================

healthCheckTimeout: 120

macros:
  # llama.cpp base command (dynamic port managed by llama-swap)
  "llama-srv": >
    C:\AI\Bin\llama\llama-server.exe --port ${PORT} --jinja -fa on --fit on

  # stable-diffusion.cpp base command (dynamic port managed by llama-swap)
  "sd-srv": >
    C:\AI\Bin\sd\sd-server.exe --listen-port ${PORT} --diffusion-fa

  # Basalt Blackwell runner (internal port 8103, lazy-loads requested MoE model)
  "basalt-srv": >
    C:\AI\Bin\basalt\bin\basalt.exe serve --config C:\AI\bin\basalt\basalt_config.json

  # Kills Basalt's full Windows process tree (basalt.exe + child python.exe on 8103)
  # so CUDA VRAM and pinned host RAM are released before switching runners.
  "basalt-stop": >
    powershell.exe -NoProfile -ExecutionPolicy Bypass -File C:\AI\Bin\Basalt\stop-basalt.ps1 -TargetPid ${PID}

  # Gemma 4 E4B multimodal base (weights + vision projector)
  "m-gemma4-e4b-vis": >
    -m G:\AIModels\Chat\gemma-4-E4B-it-qat-UD-Q4_K_XL.gguf
    --mmproj G:\AIModels\Chat\mmproj-gemma4-F16.gguf --no-mmproj-offload

  # Qwen 3.5 9B multimodal base (weights + vision projector + DeepSeek reasoning parser)
  "m-qwen35-9b-vis": >
    -m G:\AIModels\Chat\Qwen3.5-9B-Q4_K_M.gguf
    --mmproj G:\AIModels\Chat\mmproj-qwen3.5-F16.gguf --no-mmproj-offload
    --chat-template-file G:\AIModels\Chat\chat_template.jinja
    --reasoning-format deepseek
    

models:
  # ----------------------------------------------------------------------------
  # 1. GEMMA 4 E4B (llama.cpp | 100% 8GB VRAM | 128K Context with Vision)
  # - Fits entirely on GPU for instant responses without PCIe expert streaming.
  # ----------------------------------------------------------------------------
  "gemma-4-e4b-128k":
    aliases: ["gemma-4-e4b", "gemma-4-e4b-128k-vis"]
    cmd: ${llama-srv} ${m-gemma4-e4b-vis} -ngl 99 -c 131072 -ctk q4_0 -ctv q4_0 -n -1

  # ----------------------------------------------------------------------------
  # 2. QWEN 3.5 9B (llama.cpp | 100% 8GB VRAM | 128K Context with Vision)
  # - Dense 9B multimodal reasoning model; Q4 KV cache keeps 128K inside 8GB VRAM.
  # ----------------------------------------------------------------------------
  "qwen3.5-9b-98k":
    aliases: ["qwen3.5-9b", "qwen3.5-9b-98k-vis"]
    cmd: ${llama-srv} ${m-qwen35-9b-vis} -ngl 99 -c 98304 -ctk q4_0 -ctv q4_0 -n -1

  # ----------------------------------------------------------------------------
  # 3. GEMMA 4 26B-A4B MoE (Basalt | Internal Port 8103 -> Exposed on 8100)
  # - Uses NVFP4 weights + FP8 KV cache at 64K context so the GPU expert tier
  #   fits inside 8GB VRAM alongside dynamic vision.
  # ----------------------------------------------------------------------------
  "gemma-4-26b":
    aliases: ["gemma4"]
    proxy: "http://127.0.0.1:8103"
    checkEndpoint: /health
    cmd: ${basalt-srv}
    cmdStop: ${basalt-stop}
    unloadTimeout: 10

  # ----------------------------------------------------------------------------
  # 4. QWEN4 35B-A3B MoE (Basalt | Internal Port 8103 -> Exposed on 8100)
  # - Primary ~40-60 tk/s coding, planning, and vision model (256K NVFP4 KV cache).
  # - Aliased to claude-sonnet-4-6 & claude-opus-4-6 for Kilo Code profiles.
  # ----------------------------------------------------------------------------
  "qwen4-35b":
    aliases: ["qwen4", "claude-sonnet-4-6", "claude-opus-4-6"]
    proxy: "http://127.0.0.1:8103"
    checkEndpoint: /health
    cmd: ${basalt-srv}
    cmdStop: ${basalt-stop}
    unloadTimeout: 10

  # ----------------------------------------------------------------------------
  # 5. GRANITE EMBEDDINGS (llama.cpp | Dedicated CPU Runner)
  # - Runs on CPU (-ngl 0) outside `gpu-models` so SurfSense can index files
  #   concurrently without unloading Basalt or llama.cpp from your 8GB GPU.
  # ----------------------------------------------------------------------------
  "granite-embed-r2":
    aliases: ["text-embedding-3-small", "embeddings"]
    ttl: 600
    cmd: >
      C:\AI\Bin\llama\llama-server.exe
      -m G:\AIModels\Embeddings\granite-embedding-311m-multilingual-r2-q8_0.gguf
      --port ${PORT} --embeddings -ngl 0 -c 32768 -b 8192 -ub 8192 -np 4 -cb

  # ----------------------------------------------------------------------------
  # 6. IMAGE GEN & EDIT (sd.cpp | Exclusive 8GB GPU Runner)
  # ----------------------------------------------------------------------------
  "flux3-klein-8gb":
    aliases: ["gpt-image-1", "dall-e-3"]
    checkEndpoint: /
    cmd: >
      ${sd-srv}
      --diffusion-model G:\AIModels\SD\flux-3-image-klein-UD-Q3_K_XL.gguf 
      --llm G:\AIModels\SD\Qwen3VL-4B-Instruct-Q4_K_M.gguf
      --vae G:\AIModels\SD\flux2-vae.safetensors
      --steps 4 --cfg-scale 1.0

  "qwen-image-2.1-hybrid":
    checkEndpoint: /
    cmd: >
      ${sd-srv}
      --diffusion-model G:\AIModels\SD\qwen-image-2.1-Q4_K_M.gguf
      --llm G:\AIModels\SD\Qwen3VL-8B-Instruct-Q4_K_M.gguf
      --llm_vision G:\AIModels\SD\mmproj-Qwen3VL-8B-Instruct-Q8_0.gguf
      --vae G:\AIModels\SD\qwen_image_2.1_vae_bf16.safetensors
      --steps 20 --cfg-scale 2.5 --offload-to-cpu

# ==============================================================================
# GPU EXCLUSION GROUP (8GB VRAM Protection)
# ==============================================================================
groups:
  "gpu-models":
    swap: true
    exclusive: false
    members:
      - "gemma-4-e4b-128k"
      - "qwen3.5-9b-98k"
      - "gemma-4-26b"
      - "qwen4-35b"
      - "flux3-klein-8gb"
      - "qwen-image-2.1-hybrid"
)";

void GetExeDir(wchar_t *out, size_t sz)
{
    GetModuleFileNameW(nullptr, out, (DWORD)sz);
    wchar_t *slash = wcsrchr(out, L'\\');
    if (slash)
        *slash = 0;
}

void EnsureConfigYaml()
{
    wchar_t exeDir[MAX_PATH];
    GetExeDir(exeDir, MAX_PATH);
    wchar_t cfgPath[MAX_PATH];
    swprintf_s(cfgPath, L"%s\\config.yaml", exeDir);

    if (!GetFileAttributesW(cfgPath) || GetFileAttributesW(cfgPath) == INVALID_FILE_ATTRIBUTES)
    {
        HANDLE h = CreateFileW(cfgPath, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE)
        {
            DWORD w;
            WriteFile(h, DEFAULT_CONFIG_YAML, (DWORD)strlen(DEFAULT_CONFIG_YAML), &w, nullptr);
            CloseHandle(h);
        }
    }
}

void GetLogPath(wchar_t *out, size_t sz)
{
    GetExeDir(out, sz);
    wcscat_s(out, sz, L"\\LocalAIStackUtility.log");
}

void WriteLogLine(const wchar_t *msg)
{
    wchar_t path[MAX_PATH];
    GetLogPath(path, MAX_PATH);
    FILE *f = nullptr;
    _wfopen_s(&f, path, L"a");
    if (!f)
        return;
    time_t now = time(nullptr);
    struct tm t;
    localtime_s(&t, &now);
    wchar_t ts[64];
    wcsftime(ts, 64, L"%Y-%m-%d %H:%M:%S", &t);
    fwprintf(f, L"[%s] %s\n", ts, msg);
    fflush(f);
    fclose(f);
}
