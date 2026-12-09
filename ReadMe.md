# Local AI Stack Utility - Help

**Author:** Raghavendra Prasad
**Version:** 1.0
**Platform:** Windows 11 (x64)
**Build:** 

---

## Overview

Local AI Stack Utility is a Windows desktop application that launches and manages four local AI services from a single window:

| # | Service | Default Port | Description |
|---|---------|--------------|-------------|
| 1 | llama-swap | 8100 | LLM inference server to launch various text and vision models with context-window model swapping (Gemma, Qwen, etc.).  The server can be accessed in browser from http://localhost:8100  has chat interface|
| 2 | Open WebUI | 8200 |  a user-friendly, browser-based interface for interacting with large language models. It supports completely offline operation with local models, while also connecting to remote cloud models via OpenAI-compatible APIs. Built for privacy and customization, it features built-in Retrieval-Augmented Generation (RAG), Python tool extensions, and multi-user access controls |
| 3 | Whisper | 8101 | Speech-to-text (STT) transcription server |
| 4 | TTS (Piper) | 8102 | Text-to-speech server supporting English and Telugu voices |

The application runs in the system tray and exposes each service through dedicated Start/Stop buttons.

---

## Getting Started

### 1. Setup Local AI Stack and Open WebUi, 
refer Installation.md for complete Local Stack installation to run with this utility.

### 2. Run the Application

Execute `release\LocalAIStackUtility.exe` by double click. A window titled **Local AI Stack Utility** appears with four server rows, each showing a Start button, an LED status indicator, and a status label. The application also adds an icon to the system tray.

### 3. First Launch

On first start, the utility:
- Creates `LocalAIStackUtility.cfg` (application configuration) if missing.
- Creates `config.yaml` (llama-swap server model definitions) if missing.
- Clears and initializes `LocalAIStackUtility.log`.
---

## User Interface

### Main Window

Each server row contains:
- **Start / Stop button** — toggles the corresponding service.
- **LED indicator** — green when running, red when stopped.
- **Status label** — shows the current state (e.g., "llama-swap Server running on port 8100").

A status bar at the bottom shows the aggregate state: `All Stopped`, `All Running`, or `N/4 Running`.

### System Tray

Right-click the tray icon to open a context menu with:
- **Show Window / Hide Window** — toggle the main window.
- **Start / Stop** entries for each of the four servers.
- **Exit** — closes the application (only available when no servers are running; stop all servers first).

Double-click the tray icon to show/hide the window.

Closing the window (via the X button) minimizes to the tray rather than exiting.

---

## Configuration

### Application Configuration — `LocalAIStackUtility.cfg`

Located next to the executable (`LocalAIStackUtility.cfg`). Open it from the tray menu via **Config App** (opens in Notepad).

Key settings:

```
sd_server=C:\AI\bin\sd\sd-server.exe
llama_swap=C:\AI\bin\llama-swap.exe
llama_swap_args=-config config.yaml
llama_swap_port=8100

webui_exe=G:\OpenWebUI\venv\Scripts\open-webui.exe
webui_host=0.0.0.0
webui_port=8200

Whisper_Binary=C:\AI\Bin\whisper\whisper-server.exe
Whisper_Model=G:\AIModels\Voice\STT\ggml-base.en.bin
Whisper_Port=8101
Whisper_Language=en
Whisper_Threads=8
Whisper_NoGpu=true
Whisper_InferencePath=/v1/audio/transcriptions
Whisper_Convert=true

TTS_Piper_Exe=C:\AI\Bin\piper\piper.exe
TTS_Voices_Dir=G:\AIModels\Voice\TTS
TTS_Default_Telugu=te_IN-padmavathi-medium
TTS_Default_English=en_US-lessac-medium
TTS_Port=8102

OPEN_WebUI_Data_dir=I:\WebUIData
```

Edit paths to match your local installation of llama-swap, Open WebUI, whisper-server, Piper, and model/voice directories. Restart the utility after saving changes.

### Server Configuration — `config.yaml`

Located at `release\config.yaml`. Open it from the tray menu via **Config Llama-Swap Server**.

Defines macros and model commands consumed by llama-swap:

- **macros** — reusable command templates (`llama-srv`, `sd-srv`) and model argument sets (`m-gemma4-e4b-vis`, etc.).
- **models** — named model entries (e.g., `gemma-4-e4b-8k`, `qwen3.5-9b-128k`, `qwen3-coder-30b-64k`) with full llama-server command lines. Some entries declare `aliases` (e.g., `claude-sonnet-4-6`).
- **groups** — the `gpu-models` group lists swappable models (`swap: true`, `exclusive: false`).

Context windows range from 8k to 256k depending on the model. Image-generation models (`flux3-klein-8gb`, `qwen-image-2.1-hybrid`) use the `sd-srv` macro with Stable Diffusion.

---

## Server Start/Stop Behavior

| Server | Start Action | Stop Action |
|--------|--------------|-------------|
| llama-swap (idx 0) | Launches `llama-swap.exe` with `-config config.yaml -listen 127.0.0.1:8100`; logs stdout/stderr to the log file and captures the selected model name from `<...>` tags. | Terminates the process. |
| WebUI (idx 1) | Sets environment variables, creates WebUI data directories, launches `open-webui.exe serve --host 0.0.0.0 --port 8200`. | Terminates the process. |
| Whisper (idx 2) | Launches `whisper-server.exe` with model, language, threads, port, and inference path options. | Terminates the process. |
| TTS (idx 3) | Starts an embedded Piper HTTP server on port 8102. | Stops the embedded server. |

Only one instance of each server runs at a time; clicking Start on an already-running server is a no-op.

---

## TTS (Text-to-Speech)

The embedded TTS server exposes two OpenAI-compatible endpoints on `http://127.0.0.1:8102`:

- `POST /api/tts` — form parameters: `text`, `voice`, `language`. Returns `audio/wav`.
- `POST /v1/audio/speech` — JSON body: `{ "input": "...", "voice": "..." }`. Returns `audio/wav`.
- `GET /health` — returns `OK`.
- `GET /v1/models` — lists the `tts-1` model.

Voice selection logic:
1. If a valid `voice` model file exists in `TTS_Voices_Dir`, it is used.
2. Otherwise, if the text contains Telugu UTF-8 characters, the Telugu default voice (`te_IN-padmavathi-medium`) is used.
3. Otherwise, the English default voice (`en_US-lessac-medium`) is used.

Voice name placeholders (`auto`, `default`, `alloy`, `echo`, `fable`, `onyx`, `nova`, `shimmer`) fall back to the language-based default.

Audio is generated by piping text to `piper.exe` and streaming the resulting WAV back to the caller.

---

## Logging

All server output and application events are written to `release\LocalAIStackUtility.log` with timestamps in the format `[YYYY-MM-DD HH:MM:SS]`. The log is cleared on each application start.

The selected model name (captured from llama-swap output between `<` and `>` brackets) is displayed in the model status label in the main window.

---

## Environment Variables

The utility sets the following environment variables for child processes (values sourced from `LocalAIStackUtility.cfg`):

`DATA_DIR`, `WEBUI_SECRET_KEY`, `WEBUI_SECRET_KEY_FILE`, `HF_HOME`, `TORCH_HOME`, `TEMP`, `TMP`, plus fixed defaults such as `OPENAI_API_BASE_URL=http://127.0.0.1`, `OPENAI_API_KEY=sk-local`, `PYTHONUTF8=1`, `PYTHONIOENCODING=utf-8`, and various Open WebUI RAG/Audio/Image settings.

---

## Troubleshooting

| Issue | Likely Cause | Fix |
|-------|--------------|-----|
| Server fails to start | Incorrect executable path in `.cfg` | Verify paths in `LocalAIStackUtility.cfg` and restart. |
| Port already in use | Another process bound to the port | Change the port in `.cfg` or free the port. |
| TTS returns "Voice model not found" | Missing `.onnx` file in `TTS_Voices_Dir` | Place the voice model file in the configured voices directory. |
| WebUI fails | Missing Python venv or secret key file | Verify `webui_exe` path and that `.webui_secret_key` exists in the data dir. |
| Cannot exit from tray | Servers still running | Stop all four servers from the UI or tray menu, then Exit. |

Check `release\LocalAIStackUtility.log` for detailed error messages including Windows error codes.

---

## Build Details

- **Compiler:** MSVC cl.exe (Visual Studio 2022, x64)
- **Flags:** `/W4 /WX /EHsc /DUNICODE /D_UNICODE /O2 /GL`
- **Subsystem:** WINDOWS (GUI application, no console)
- **Libraries:** user32, shell32, gdi32, gdiplus, comctl32, kernel32
- **Third-party:** cpp-httplib, nlohmann/json, GDI+

Output layout:
```
release/
  LocalAIStackUtility.exe
  LocalAIStackUtility.cfg
  config.yaml
  LocalAIStackUtility.log
build/
  *.obj
  LocalAIStackUtility.res
```

---

## Menu Reference

Accessible via the application icon (top-left of the window title bar) or the system tray:

- **Config App** — Open `LocalAIStackUtility.cfg` in Notepad.
- **Config Llama-Swap Server** — Open `config.yaml` in Notepad.
- **Help** — Show this help information.
- **About** — Show author, version, and build date.

---