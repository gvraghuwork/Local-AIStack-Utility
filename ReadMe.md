# Local AI Stack Utility - Help

**Author:** Raghavendra Prasad
**Version:** 1.0
**Platform:** Windows 11 (x64)
**Build:** 

---

## Overview

### What It Is

Local AI Stack Utility is a Windows desktop application that launches and manages a complete, offline-first local AI stack from a single window. Every service it controls exposes an OpenAI-compatible API, so browsers, VS Code extensions, CLI coding agents, and Open WebUI can all talk to the same local models. All telemetry is disabled, and nothing leaves your machine.

The application runs in the system tray and exposes each service through dedicated Start/Stop buttons with live LED status indicators.

### Services

| # | Service | Default Port | Description |
|---|---------|--------------|-------------|
| 1 | llama-swap | 8100 | Core model router and VRAM manager. Launches and hot-swaps between text/chat, vision, embedding, and diffusion runners on demand, exposing one OpenAI-compatible endpoint at `http://localhost:8100` (bound to 127.0.0.1, with a built-in chat interface). |
| 2 | Open WebUI | 8200 | Browser-based chat interface for the local models. Supports completely offline operation, built-in Retrieval-Augmented Generation (RAG), Python tool extensions, voice input/output, and image generation. Serves on 0.0.0.0 for authenticated LAN access. |
| 3 | Whisper | 8101 | Speech-to-text (STT) transcription server (standalone native C++ server, 0 VRAM impact). |
| 4 | TTS (Piper) | 8102 | Text-to-speech server embedded in the utility, supporting English and Telugu voices with automatic language detection. |

### Model Runners (managed by llama-swap)

llama-swap is the umbrella that swaps between several inference backends on a single OpenAI-compatible port:

| Runner | Role | Models served |
|--------|------|---------------|
| **llama.cpp** | Generic text/chat/vision GGUF runner | `gemma-4-e4b-128k`, `qwen3.5-9b-98k` (100% VRAM, vision via mmproj) |
| **basalt** | Chat-optimized runner, highly tuned for NVIDIA Blackwell architecture. Lazy-loads the requested MoE model on an internal port (8103) and is proxied through llama-swap; a stop script kills its full process tree so VRAM and pinned RAM are released before the next swap. Delivers ~40–60 tok/s on Qwen4-35B and ~20 tok/s on Gemma-4-26B MoE within 8GB VRAM. | `qwen4-35b`, `gemma-4-26b` |
| **sd.cpp** | Generic diffusion model runner (image generation and editing) | `flux3-klein-8gb`, `qwen-image-2.1-hybrid` |
| **llama.cpp (CPU)** | Dedicated embeddings runner outside the GPU group, so RAG indexing runs concurrently without unloading GPU models | `granite-embed-r2` |

### Model Catalog & Swapping

- Models are selected by name at request time; llama-swap unloads the current runner and starts the requested one automatically.
- Friendly aliases map popular client model IDs to local models: `claude-sonnet-4-6` / `claude-opus-4-6` → `qwen4-35b`, `gpt-image-1` / `dall-e-3` → `flux3-klein-8gb`, `text-embedding-3-small` / `embeddings` → `granite-embed-r2`.
- The `gpu-models` group (`swap: true`) enforces one-at-a-time GPU exclusivity to protect the 8GB VRAM budget across LLMs, diffusion models, and embeddings.
- Voice servers (Whisper :8101, TTS :8102) run outside llama-swap with zero VRAM impact.

### Target Hardware & Experience

Tuned for Windows 11 with an NVIDIA RTX 5060 (8GB VRAM), 10th-gen Intel i5, and 32GB system RAM, using tiered storage: binaries on the NVMe system drive, model weights on a high-speed SSD, and WebUI data/caches on a high-capacity HDD. On this hardware the full stack runs seamlessly alongside a browser, VS Code, and Open WebUI.

### Key Features

- System tray app with per-service Start/Stop buttons, LED indicators, and aggregate status.
- Automatic first-run creation of `LocalAIStackUtility.cfg`, `config.yaml`, and a fresh log file.
- Embedded OpenAI-compatible TTS server with English/Telugu auto-detection.
- Open WebUI launched with full environment wiring for RAG, STT, TTS, and image generation.
- Central timestamped logging of all server output.
- Safe exit: the application only allows quitting when all four services are stopped.

### Architecture

![Local AI Stack Architecture](Res/architecture_layout.jpg)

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
OPEN_WebUI_Data_dir=F:\WebUIData
WEBUI_SECRET_KEY_FILE=.webui_secret_key
HF_HOME=hf_cache
TORCH_HOME=torch_cache
TEMP=temp
TMP=temp
ENABLE_OLLAMA_API=False
OPENAI_API_BASE_URL=http://127.0.0.1
OPENAI_API_KEY=sk-local
RAG_EMBEDDING_ENGINE=openai
RAG_OPENAI_API_BASE_URL=http://127.0.0.1
RAG_OPENAI_API_KEY=sk-local
RAG_EMBEDDING_MODEL=granite-embed-r2
AUDIO_STT_ENGINE=openai
AUDIO_STT_MODEL=whisper-1
AUDIO_TTS_ENGINE=openai
AUDIO_TTS_MODEL=tts-1
AUDIO_TTS_VOICE=auto
ENABLE_IMAGE_GENERATION=True
IMAGE_GENERATION_ENGINE=openai
IMAGE_GENERATION_MODEL=flux3-klein-8gb
SCARF_NO_ANALYTICS=True
DO_NOT_TRACK=True
ANONYMIZED_TELEMETRY=False
PYTHONUTF8=1
PYTHONIOENCODING=utf-8
```

Edit paths to match your local installation of llama-swap, Open WebUI, whisper-server, Piper, and model/voice directories. Restart the utility after saving changes. The RAG/Audio/Image keys wire Open WebUI to the local llama-swap endpoint (`granite-embed-r2` for embeddings, `whisper-1` for STT, `tts-1` for TTS, `flux3-klein-8gb` for image generation), and the telemetry keys keep the stack fully offline.

### Server Configuration — `config.yaml`

Located at `release\config.yaml`. Open it from the tray menu via **Config Llama-Swap Server**.

Defines macros and model commands consumed by llama-swap:

- **macros** — reusable command templates: `llama-srv` (llama.cpp `llama-server.exe`), `sd-srv` (stable-diffusion.cpp `sd-server.exe`), `basalt-srv` (basalt.exe on internal port 8103), and `basalt-stop` (PowerShell script that kills basalt's full process tree so VRAM and pinned RAM are released before a runner swap). Model argument sets (`m-gemma4-e4b-vis`, `m-qwen35-9b-vis`, etc.) attach weights, vision projectors, and sampling options.
- **models** — named entries with full command lines:
  - `gemma-4-e4b-128k` and `qwen3.5-9b-98k` run on llama.cpp with 100% VRAM offload and vision support.
  - `gemma-4-26b` and `qwen4-35b` run on basalt via `proxy: http://127.0.0.1:8103` with `cmdStop` tree-kill and a 10s unload timeout. Aliases include `claude-sonnet-4-6` and `claude-opus-4-6` (for Claude Code / Kilo Code profiles).
  - `granite-embed-r2` runs as a dedicated CPU embeddings server (`-ngl 0`, TTL 600s) outside the GPU group so RAG indexing never unloads a GPU model.
  - `flux3-klein-8gb` and `qwen-image-2.1-hybrid` use the `sd-srv` macro for image generation/editing (aliases `gpt-image-1`, `dall-e-3`).
- **groups** — the `gpu-models` group (`swap: true`) lists the six mutually exclusive GPU runners to protect the 8GB VRAM budget.

---

## Server Start/Stop Behavior

| Server | Start Action | Stop Action |
|--------|--------------|-------------|
| llama-swap (idx 0) | Launches `llama-swap.exe` with `-config config.yaml -listen 127.0.0.1:8100`; logs stdout/stderr to the log file and captures the selected model name from `<...>` tags. | Terminates the process. |
| WebUI (idx 1) | Sets environment variables, creates WebUI data directories, launches `open-webui.exe serve --host 0.0.0.0 --port 8200`. | Terminates the process. |
| Whisper (idx 2) | Launches `whisper-server.exe` with model, language, threads, port, and inference path options. | Terminates the process. |
| TTS (idx 3) | Starts an embedded Piper HTTP server on port 8102. | Stops the embedded server. |

Only one instance of each server runs at a time; clicking Start on an already-running server is a no-op.

When a basalt-served model (`qwen4-35b`, `gemma-4-26b`) is active, llama-swap manages basalt's lifecycle itself: it lazily starts `basalt.exe serve` on internal port 8103 and, on model swap or unload, runs the `basalt-stop` macro (`stop-basalt.ps1 -TargetPid <pid>`) to kill basalt's entire Windows process tree, releasing CUDA VRAM and pinned host RAM before the next runner starts.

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

# Recent Updates & Improvements

## Performance Optimizations

### 1. Model and Runner Updates
- Updated models and runners for better performance on RTX5060 8GB VRAM systems with 32GB RAM
- Implemented **Basalt runner** which provides significantly better performance for MoE models (Qwen4-35b and Gemma4-26b) compared to llama-serve
- Integrated **llama-swap** to dynamically swap between llama-server and Basalt server
- All models are exposed to upstream applications from a single unified endpoint

### 2. Basalt Local Runner Capabilities
- **Qwen4-35b**: 
  - Decode speed: 40-60 tokens/second
  - Prefill speed: 1k tokens/second
  - Context: 256k tokens
- **Gemma4-26b**:
  - Decode speed: 25 tokens/second
  - Context: 128k tokens

### 3. Context Management Optimization
- Removed redundant multiple contexts for the same model
- Current performance at full context:
  - **Qwen3.5-9b** (with vision): 60 tokens/second at 128k context
  - **Gemma4-e4b**: 80-90 tokens/second
- Additional context sizes deemed unnecessary

### 4. Vision Model (mmproj) Loading
- Updated `config.yaml` to load mmproj (vision capability) on-demand for Qwen3.5 and Gemma4
- Loading time: 1-2 seconds
- Improved performance by not keeping vision models permanently in VRAM

### 5. Quantization Improvements
- Updated models with 4-bit quantization variants
- Optimized for Blackwell architecture
- Achieves the decode speeds mentioned above

## Documentation Updates

### 6. Documentation Sync
- Updated `README.md` to reflect all changes
- Updated `installation.md` with current configuration details

### 7. Link Fixes
- Fixed multiple broken links in `installation.md`
- All documentation links are now functional

## Application Behavior

### 8. Window Management
- Updated close behavior: **"Close app window to tray only when a server is running; exit otherwise"**
- Smooth performance while multitasking:
  - Browsing in Chrome
  - Coding in VSCode
  - Running WebUI

### 9. Architecture Documentation
- Updated architecture diagram showing:
  - All local runners
  - Process management flow

### 10. Licensing
- **Added**: LICENSE file (Apache 2.0)