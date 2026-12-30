markdown
# Local Multimodal AI Stack (Windows 11 + RTX 5060 8GB + i5 10th Gen + 32GB RAM)

* **Routing & VRAM Manager:** `llama-swap` (`127.0.0.1:8100`) — enforces strict 1-at-a-time GPU exclusivity (`8GB VRAM`) across all LLMs, embeddings, and diffusion models.
* **Standalone Native C++ Voice Servers:** External OpenAI-compatible C++ Whisper STT (`127.0.0.1:8101`) and Piper TTS (`127.0.0.1:8102`) servers (`0 VRAM`), managed independently outside `llama-swap`.
* **Web UI:** Open WebUI (`0.0.0.0:8200`, LAN-restricted) — isolated on `G:\OpenWebUI` with all databases/caches pinned to `F:\WebUIData`.
* **Storage Layout:** Binaries & Config on `C:\AI\` (NVMe) | Models & WebUI App on `G:\` (High-Speed SSD) | WebUI Data & Caches on `F:\` (High-Capacity HDD).

> **Storage Tiering & Performance Architecture:**
> * **`C:\` (NVMe SSD — Windows OS & Binaries):** Houses the Windows installation alongside lightweight inference binaries and configuration files (`C:\AI\`) for instant server startup without consuming OS drive space with multi-gigabyte weights.
> * **`G:\` (High-Speed SSD — Limited Capacity, Fast Read/Write):** Dedicated to active model weights (`G:\AIModels\`) and the Open WebUI runtime (`G:\OpenWebUI\`). Placing models here delivers optimal throughput for rapid model swapping and `mmap` streaming (such as Qwen4-35B-A3B's 20B N-gram embedding table), where high sequential and random read speeds are essential.
> * **`F:\` (High-Capacity HDD — Large Storage, Slower Read/Write):** Offloads bulk application data, SQLite databases, vector embeddings, Hugging Face download caches, and temporary files (`F:\WebUIData\`), preserving scarce high-speed SSD capacity on `G:\` while keeping `C:\` completely free of storage bloat.

---

## 1. Directory Setup & Server Binary Downloads (`C:\AI\Bin\`)

Create all directories first. Keep each binary in its own subfolder and **never** add them to your global Windows `PATH` so CUDA 13.5 and CUDA 12 DLLs remain isolated:

```powershell
New-Item -ItemType Directory -Force -Path `
  "C:\AI\Bin\llama", "C:\AI\Bin\sd", "C:\AI\Bin\basalt", "C:\AI\Bin\piper", "C:\AI\Bin\whisper", `
  "G:\AIModels\Chat", "G:\AIModels\Embeddings", "G:\AIModels\SD", "G:\AIModels\Voice\STT", "G:\AIModels\Voice\TTS", `
  "G:\OpenWebUI", "F:\WebUIData\hf_cache", "F:\WebUIData\torch_cache", "F:\WebUIData\temp"
```

### Official Download URLs for Server Binaries (Windows x64)

| Binary | Target Folder | Official Release Page & Asset to Download |
| :--- | :--- | :--- |
| **`llama-swap.exe`** | `C:\AI\Bin\` | [mostlygeek/llama-swap Releases](https://github.com/mostlygeek/llama-swap/releases) -> `llama-swap_..._windows_amd64.zip` (extract `llama-swap.exe` into `C:\AI\Bin\`) |
| **`llama-server`** | `C:\AI\Bin\llama\` | [ggml-org/llama.cpp Releases](https://github.com/ggml-org/llama.cpp/releases) -> `llama-...-bin-win-cuda-13.5-x64.zip` (`b12973+` / PR `#33626+`  + `cudart-llama-bin-win-cuda-13.x-x64.zip`) |
| **`sd-server`** | `C:\AI\Bin\sd\` | [leejet/stable-diffusion.cpp Releases](https://github.com/leejet/stable-diffusion.cpp/releases) -> `sd-master-...-bin-win-cuda12-x64.zip` (extract `sd-server.exe` + CUDA 12 DLLs) |
| **`basalt`** | `C:\AI\Bin\Basalt\` | [jesdga95/basalt Releases](https://github.com/jesdga95/basalt/releases) -> `basalt-...-windows-x64.zip` [NVIDIA Cublas](https://developer.download.nvidia.com/compute/cuda/redist/libcublas/windows-x86_64/) (extract `Basalt files` + CUDA 13 DLLs) |
| **`Piper`** | `C:\AI\Bin\piper\` | [rhasspy/piper Releases](https://github.com/rhasspy/piper/releases) -> `piper_windows_amd64.zip` (extract `Piper files` ) |
| **`Whisper`** | `C:\AI\Bin\Whisper\` | [ggml-org/whisper.cpp Releases](https://github.com/ggml-org/whisper.cpp/releases) -> `whisper-bin-x64.zip` (extract `Whisper files`) |


### 1.1 Install Basalt (Blackwell MoE Chat Runner)

Basalt serves the two high-performance MoE models (`qwen4-35b`, `gemma-4-26b`) internally on port **8103**, proxied through llama-swap on port 8100. It requires CUDA 13 cuBLAS and the `uv` Python environment manager.

#### Download & Extract 
Download and extract basalt runtime and cublas mentioned above

#### Install uv (Python Environment Manager)

Download and install `uv` from https://docs.astral.sh/uv/getting-started/installation/. After installation, reopen PowerShell and verify:

```powershell
uv --version
```

#### Setup Python Environment

From the extracted basalt folder:

```powershell
cd C:\AI\Bin\basalt
uv sync
```

This creates a `.venv/` directory with Python 3.12–3.14 and all pinned dependencies. **Leave it in place** — basalt uses it at runtime.

#### Install cuBLAS 13 Runtime (Required)

Basalt requires CUDA 13 cuBLAS libraries. Download from https://developer.download.nvidia.com/compute/cuda/redist/libcublas/windows-x86_64/ and copy these three files **next to `basalt.exe`**:

- `cublas64_13.dll`
- `cublasLt64_13.dll`
- `nvblas64_13.dll`

#### Verify Installation

```powershell
.\bin\basalt.exe doctor
```

This checks driver, GPU, cuBLAS, Python packages, and FFmpeg (for video input). Resolve any failures before proceeding. Common issues:
- **Missing cuBLAS DLL**: Verify `cublas64_13.dll`, `cublasLt64_13.dll`, and `nvblas64_13.dll` are beside `basalt.exe` or on `PATH`.
- **Driver too old**: Basalt requires NVIDIA R580+ (CUDA 13 minimum).

#### Configure Basalt for Local AI Stack

Create the basalt configuration file at `C:\AI\Bin\Basalt\basalt_config.json` with the following content:

```json
{
  "version": 2,
  "models": [
    {
      "model": "G:/AIModels/Chat/Qwen4-35B-A3B-NVFP4.basalt",
      "alias": "qwen4-35b",
      "gpu": 0,
      "kv": "nvfp4",
      "max-context": 262144,
      "prefill": 4096,
      "max-running": 1,
      "spec": 2,
      "vision": "dynamic",
      "reasoning-effort": "high",
      "reasoning-budget-tokens": 65536,
      "answer-room": 65536
    },
    {
      "model": "G:/AIModels/Chat/Gemma-4-26B-A4B-it-NVFP4-F8.basalt",
      "alias": "gemma-4-26b",
      "gpu": 0,
      "kv": "fp8",
      "max-context": 65535,
      "max-running": 1,
      "spec": 2,
      "vision": "dynamic",
      "reasoning-effort": "high",
      "reasoning-budget-tokens": 8192,
      "answer-room": 8192
    }
  ],
  "engine": {
    "vram-reserve-mib": 1000,
    "checkpoint-pool-mib": 256,
    "prompt-cache": 1,
    "resident-budget-gib": 12,
    "ram-reserve-mib": 2096
  },
  "server": {
    "host": "localhost",
    "port": 8103,
    "lazy": true
  }
}
```

**Configuration Details**:
- **Qwen4-35B-A3B**: NVFP4 quantized experts, NVFP4 KV cache, 256K context, dynamic vision, high reasoning effort with 256K token budget.
- **Gemma-4-26B-A4B**: NVFP4-F8 quantized experts, FP8 KV cache, 64K context, dynamic vision, high reasoning effort with 64K token budget.
- **Engine**: 1GB VRAM reserve, 256MB checkpoint pool, 12GB resident budget for experts in system RAM, 2GB RAM reserve.
- **Server**: Lazy loading (starts on first request), port 8103, bound to localhost.

**Note**: Download the basalt model packs (`.basalt` files) from Hugging Face:
- Qwen4-35B-A3B: https://huggingface.co/jesdga/Qwen4-35B-A3B-Basalt (`Qwen4-35B-A3B-NVFP4.basalt`)
- Gemma-4-26B-A4B: https://huggingface.co/jesdga/Gemma-4-Basalt (look for `Gemma-4-26B-A4B-it-NVFP4-F8.basalt`)

Place them in `G:\AIModels\Chat\` and verify the paths match the configuration file.

#### Create Stop Script for llama-swap

Basalt spawns child processes (`python.exe` for the server). Create a PowerShell stop script at `C:\AI\Bin\Basalt\stop-basalt.ps1` with the following content:

```powershell
param([int]$TargetPid)

if ($TargetPid -gt 0) {
    taskkill /F /T /PID $TargetPid 2>$null | Out-Null
}

# Catch any orphaned Basalt Python child still bound to port 8103
$orphans = Get-NetTCPConnection -LocalPort 8103 -ErrorAction SilentlyContinue | Select-Object -ExpandProperty OwningProcess -Unique
foreach ($procId in $orphans) {
    if ($procId -gt 0) {
        taskkill /F /T /PID $procId 2>$null | Out-Null
    }
}

# Give Windows 500ms to finish unmapping CUDA VRAM and VirtualLock host RAM
Start-Sleep -Milliseconds 500
```

**Script Behavior**:
- Kills the target process tree (basalt.exe and all children) with `taskkill /F /T`.
- Scans port 8103 for any orphaned processes (Basalt's Python child server) and terminates them.
- Waits 500ms for Windows to release CUDA VRAM and pinned host RAM before llama-swap proceeds with the next runner.

This script is referenced by llama-swap's `basalt-stop` macro (in `config.yaml`) to ensure complete VRAM/RAM cleanup before swapping runners.

#### Validate Basalt Configuration

```powershell
cd C:\AI\Bin\Basalt
.\bin\basalt.exe config check basalt_config.json
```

Fix any errors before starting the server. Common issues:
- **Model file not found**: Verify `.basalt` file paths in `basalt_config.json` (`G:/AIModels/Chat/Qwen4-35B-A3B-NVFP4.basalt` and `G:/AIModels/Chat/Gemma-4-26B-A4B-it-NVFP4-F8.basalt`).
- **Port already in use**: Ensure port 8103 is free (llama-swap will manage basalt's lifecycle with lazy loading).
- **Insufficient VRAM/RAM**: Check engine settings (`vram-reserve-mib`, `resident-budget-gib`, `ram-reserve-mib`) against your 8GB VRAM and 32GB system RAM.

---

## 2. Install Open WebUI & Patch Windows `/tmp` Bug

```powershell
python -m venv G:\OpenWebUI\venv
G:\OpenWebUI\venv\Scripts\activate
pip install --upgrade pip
pip install open-webui

# Fix hardcoded Linux '/tmp' path in Open WebUI's managed.py on Windows
$file = "G:\OpenWebUI\venv\Lib\site-packages\open_webui\utils\machines\managed.py"
(Get-Content $file) -replace "dir='/tmp'", "dir=None" | Set-Content $file
```

---
**Note**: OpenWebUI requires strictly python3.11 at the time of writing this manual, if not python3.11 installed use embeddable python3.11 instructions to avoid conflicts with existing python installation.

download [python 3.11.9 embeddable Version](https://www.python.org/ftp/python/3.11.9/python-3.11.9-embed-amd64.zip)  extract into "G:\OpenWebUI\Python\".  
download [get-pip.py](https://bootstrap.pypa.io/get-pip.py) and copy into "G:\OpenWebUI\Python\".
Open your extracted Python folder and find the python311._pth file, Open it in Notepad, find the line #import site, and remove the #

```
cd G:\OpenWebUI\Python\
.\python.exe get-pip.py
.\python.exe -m pip install virtualenv
.\python.exe -m virtualenv --copies G:\OpenWebUI\venv
cd G:\OpenWebUI
.\venv\Scripts\activate
pip install --upgrade pip
pip install open-webui

# Fix hardcoded Linux '/tmp' path in Open WebUI's managed.py on Windows (execute the following command in powershell)
$file = "G:\OpenWebUI\venv\Lib\site-packages\open_webui\utils\machines\managed.py"
(Get-Content $file) -replace "dir='/tmp'", "dir=None" | Set-Content $file
```
Note: The openWebUI requires a secret key to start.  Create a 32 random Characters in notepad and save .webui_secret_key in F:\WebUIData.
## 3. Download Models & Flatten Subdirectories (`G:\AIModels\`)

Because `hf download` preserves repository subfolder paths (such as `UD-IQ4_XS/...`), the final commands move all downloaded `.gguf` and `.safetensors` files directly into the root of each target model folder on your high-speed `G:\` SSD and remove empty subfolders:
  
  Note: if using embedded python3.11.9 download [python 3.11.9 Nuget package](https://www.nuget.org/api/v2/package/python/3.11.9) and extract, copy venv folder from  tools\Lib into G:\OpenWebUI\venv\Lib\ to enable hf downloads.
```powershell
$env:HF_HOME = "F:\WebUIData\hf_cache"
$hf = "G:\OpenWebUI\venv\Scripts\hf.exe"

# 1. Chat, Vision & Coding Models -> G:\AIModels\Chat
& hf download unsloth/gemma-4-E4B-it-qat-GGUF gemma-4-E4B-it-qat-UD-Q4_K_XL.gguf mmproj-F16.gguf --local-dir "G:\AIModels\Chat"
& move /Y G:\AIModels\Chat\mmproj-F16.gguf G:\AIModels\Chat\mmproj-gemma4-F16.gguf
& hf download unsloth/Qwen3.5-9B-GGUF Qwen3.5-9B-Q4_K_M.gguf mmproj-F16.gguf --local-dir "G:\AIModels\Chat"
& hf download Qwen/Qwen3.5-9B chat_template.jinja --local-dir "G:\AIModels\Chat"
& move /Y G:\AIModels\Chat\mmproj-F16.gguf G:\AIModels\Chat\mmproj-qwen3.5-F16.gguf
> **Note**: For Basalt-served MoE models (`qwen4-35b`, `gemma-4-26b`), download the `.basalt` packs (not GGUF) from the Hugging Face repositories listed in Section 1.1 and place them in `G:\AIModels\Chat\`. Specifically:
& hf download jesdga/Qwen4-35B-A3B-Basalt Qwen4-35B-A3B-NVFP4.basalt --local-dir "G:\AIModels\Chat"
& hf download jesdga/Gemma-4-Basalt Gemma-4-26B-A4B-it-NVFP4-F8.basalt --local-dir "G:\AIModels\Chat"

> The GGUF downloads above are used by llama.cpp for dense models and vision-enabled smaller models.

# 2. Embeddings -> G:\AIModels\Embeddings
& hf download fisher046/granite-embedding-311m-multilingual-r2-Q8_0-GGUF granite-embedding-311m-multilingual-r2-q8_0.gguf --local-dir "G:\AIModels\Embeddings"

# 3. Image Generation & Editing -> G:\AIModels\SD
& hf download unsloth/flux-3-image-klein-GGUF flux-3-image-klein-UD-Q3_K_XL.gguf --local-dir "G:\AIModels\SD"
& hf download unsloth/FLUX.2-VAE split_files/vae/flux2-vae.safetensors --local-dir "G:\AIModels\SD"
& hf download Qwen/Qwen3-VL-4B-Instruct-GGUF Qwen3VL-4B-Instruct-Q4_K_M.gguf --local-dir "G:\AIModels\SD"
& hf download unsloth/Qwen-Image-2.1-GGUF qwen-image-2.1-Q4_K_M.gguf --local-dir "G:\AIModels\SD"
& hf download Comfy-Org/Qwen-Image-2.1 vae/qwen_image_2.1_vae_bf16.safetensors --local-dir "G:\AIModels\SD"
& hf download Qwen/Qwen3-VL-8B-Instruct-GGUF Qwen3VL-8B-Instruct-Q4_K_M.gguf mmproj-Qwen3VL-8B-Instruct-Q8_0.gguf --local-dir "G:\AIModels\SD"

# 4. Speech to Text Models (STT - Whisper) -> G:\AIModels\Voice\STT
& hf download ggerganov/whisper.cpp ggml-base.en.bin --local-dir "G:\AIModels\Voice\STT"

# 5. Text to Speech Models (TTS - Piper) -> G:\AIModels\Voice\TTS
& hf download rhasspy/piper-voices te/te_IN/padmavathi/medium/te_IN-padmavathi-medium.onnx te/te_IN/padmavathi/medium/te_IN-padmavathi-medium.onnx.json --local-dir "G:\AIModels\Voice\TTS"
& hf download rhasspy/piper-voices te/te_IN/venkatesh/medium/te_IN-venkatesh-medium.onnx te/te_IN/venkatesh/medium/te_IN-venkatesh-medium.onnx.json --local-dir "G:\AIModels\Voice\TTS"
& hf download rhasspy/piper-voices en/en_US/lessac/medium/en_US-lessac-medium.onnx en/en_US/lessac/medium/en_US-lessac-medium.onnx.json --local-dir "G:\AIModels\Voice\TTS"

# Move all nested HF downloads into top-level model folders & clean empty directories
foreach ($dir in @("G:\AIModels\Chat", "G:\AIModels\Embeddings", "G:\AIModels\SD", "G:\AIModels\Voice\TTS","G:\AIModels\Voice\STT")) {
    Get-ChildItem $dir -Recurse -File | Where-Object { $_.DirectoryName -ne $dir } | Move-Item -Destination $dir -Force
    Get-ChildItem $dir -Recurse -Directory | Sort-Object { $_.FullName.Length } -Descending | Remove-Item -Force -ErrorAction SilentlyContinue
}
```
*(Note: Keeping `G:\AIModels\Chat` on your high-speed `G:\` SSD ensures `Qwen4-35B-A3B`'s 20B N-gram embedding table streams smoothly via `mmap` without bottlenecking your i5 10th Gen CPU.)*

---

## 4. Configuration & Startup Files (Code & Detailed Explanation)

### 4.1 Dynamic VRAM & Model Router (`C:\AI\config.yaml`)

#### Configuration Code
```yaml
# ==============================================================================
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
      --mmproj G:\AIModels\SD\mmproj-Qwen3VL-8B-Instruct-Q8_0.gguf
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
```
#### Detailed Explanation
* **Automatic VRAM Fitting (`-ngl 99 --fit on`):**
  * `-ngl 99` offloads all dense transformer layers to your RTX 5060 for full ~90–100+ t/s speed.
  * `--fit on` inspects free VRAM at startup and packs the maximum possible layers and context into your 8GB GPU without spilling into slow system RAM.
* **Vision vs. Text Macros (`-vis` vs. `-txt`):**
  * `8k`–`32k` presets attach `--mmproj` (~0.9–1.0 GB) so you can analyze images and screenshots in chat.
  * `64k`–`256k` presets omit `--mmproj` (`-txt`), freeing ~1 GB of VRAM so large codebases and long PDFs fit 100% inside GPU memory.
* **Tiered KV Cache Compression (`-ctk` / `-ctv`):**
  * `8k`–`16k` (and `32k`–`128k` on Qwen4's sparse attention) use **`q8_0`** (cuts conversation memory in half vs. `F16` with near-lossless precision for coding).
  * `32k`–`256k` on dense/full-attention models switch to **`q4_0`** (cuts KV cache memory by 75% so 128K–256K contexts fit inside 8GB VRAM). Both require `-fa on` (Flash Attention).
* **Hybrid MoE Offloading (`-ot "exps=CPU"` for Gemma 4 / Qwen3 / Qwen3.6):**
  * Keeps all dense/attention layers and KV cache of Gemma 4 26B-A4B, Qwen3-Coder 30B-A3B, and Qwen3.6 35B-A3B inside your 8GB VRAM, while keeping only the routed Mixture-of-Experts weights in your 32GB system RAM.
* **3-Tier Memory Split & MTP Acceleration for Qwen4-35B-A3B (`--load-mode mmap` + `--moe-cache-mib` + `--spec-type draft-mtp`):**
  * `-ot per_layer_token_embd=CPU` with `--load-mode mmap --lazy-mode on` streams Qwen4's 20B N-gram table directly from your high-speed `G:\` SSD instead of filling your 32GB RAM or 8GB VRAM.
  * `--moe-cache-mib` (`2560` at 32K, `2048` at 64K, `1024` at 128K) pins hot routed MoE experts directly in your RTX 5060 VRAM so your i5 10th Gen CPU (DDR4 bandwidth) is not bottlenecked by repeated RAM reads.
  * `--spec-type draft-mtp --spec-draft-n-max 1` enables Qwen4's native Multi-Token Prediction speculative head for ~1.3x faster generation, while `--temp 0.7` prevents agentic tool-calling loops in Kilo Code.
* **Client Aliases (`aliases`):**
  * Maps `claude-sonnet-4-6` -> `qwen4-35b-64k`, `text-embedding-3-small` -> `granite-embed-r2`, and `gpt-image-1` / `dall-e-3` -> `flux3-klein-8gb` so Claude Code, Kilo Code, and Open WebUI work seamlessly.
* **High-Speed PDF Embeddings (`granite-embed-r2`):**
  * Uses `-c 32768 -b 32768 -ub 32768 -np 4 -cb` (32K token batch buffer across 4 parallel GPU slots) so multi-megabyte PDFs index in seconds without `400 Bad Request` batch overflows.
* **Diffusion Health Probe (`checkEndpoint: /`):**
  * Points `llama-swap` to `sd-server.exe`'s root web interface (`/`) instead of `/health` so FLUX.3 and Qwen-Image 2.1 pass readiness checks immediately.
* **Exclusive GPU Group (`groups:`):**
  * `gpu-models` (`swap: true`) enforces strict 1-at-a-time VRAM exclusivity across all LLMs, embeddings, and diffusion models. Voice STT (`:8101`) and TTS (`:8102`) run on your separate external C++ servers with `0 MB` local VRAM impact.

## 5. One-Time Windows, Browser & Admin UI Tuning

### 5.1 Windows Firewall (LAN-Only Access for Open WebUI `:8200`)
Allow phones, tablets, and laptops on your local Wi-Fi/LAN to reach Open WebUI (`http://<YOUR-PC-IP>:8200`) while keeping `llama-swap` (`127.0.0.1:8100`) locked strictly to your PC and blocking all public/WAN traffic:

```powershell
# Run in Administrator PowerShell
New-NetFirewallRule `
  -DisplayName "OpenWebUI-LAN" `
  -Direction Inbound `
  -Protocol TCP `
  -LocalPort 8200 `
  -Profile Private `
  -RemoteAddress LocalSubnet `
  -Action Allow
```
* **Why:** Restricts inbound port `8200` strictly to `Private` network profiles and your local home subnet (`LocalSubnet`). Always create your Open WebUI **Admin account** immediately on first launch so LAN devices require login credentials.

---

### 5.2 NVIDIA Control Panel Tuning (RTX 5060 8GB VRAM)
1. Right-click your Windows Desktop -> **NVIDIA Control Panel** -> **Manage 3D Settings** -> **Global Settings**.
2. Configure these two settings and click **Apply**:
   * **CUDA - Sysmem Fallback Policy** -> **`Prefer No Sysmem Fallback`**
     * *Why:* Prevents Windows from silently spilling VRAM into slow DDR4 system RAM over PCIe (which drops token generation speed on your i5 10th Gen + RTX 5060 from ~100 t/s to ~20 t/s with high CPU load).
   * **Shader Cache Size** -> **`10 GB`** (or **`Unlimited`**)
     * *Why:* Prevents CUDA 13.5 (`llama.cpp`) and CUDA 12 (`sd.cpp`) kernels from overwriting each other's compiled shader cache on your RTX 5060.
3. **Monitoring Tip (Windows Task Manager):**
   * Open **Task Manager -> Performance -> GPU**, click any graph dropdown (such as *3D* or *Copy*), and switch it to **`CUDA`** (or **`Compute`**) to see true 95–100% tensor core utilization during inference.

---

### 5.3 Windows Audio & Browser Microphone Optimization
1. **Disable Exclusive Mode & Audio APO Enhancements (Windows):**
   * Press **`Win + R`**, type **`mmsys.cpl`**, and press **Enter**.
   * Go to the **Recording** tab -> double-click your active **Microphone** -> **Advanced** tab.
   * **Uncheck** *Allow applications to take exclusive control of this device*, *Give exclusive mode applications priority*, and *Enable audio enhancements* -> click **Apply** -> **OK**.
   * *Why:* Eliminates driver lockups and 5-second Realtek/NVIDIA APO spin-up delays across consecutive microphone clicks.
2. **Pin Your Physical Microphone in Chrome / Edge:**
   * Open **`chrome://settings/content/microphone`** (or **`edge://settings/content/microphone`**) and select your exact physical microphone instead of *Default*.
3. **Eliminate Chrome/Edge Audio Sandbox Startup Lag:**
   * Right-click your **Chrome** (or **Edge**) shortcut -> **Properties** -> append a space and `--disable-features=AudioServiceOutOfProcess` to the **Target** path:
     ```text
     "C:\Program Files\Google\Chrome\Application\chrome.exe" --disable-features=AudioServiceOutOfProcess
     ```
   * Click **Apply** -> **OK**, close all browser windows completely, and reopen.

---

### 5.4 Open WebUI Admin Panel Configuration (`http://localhost:8200`)
Ensure your standalone native C++ Whisper (`:8101`) and Piper (`:8102`) servers are running, launch your AI stack via **`G:\OpenWebUI\start_ai.bat`**, open **`http://localhost:8200`**, create your Admin account, and verify these five tabs under **Profile Icon (bottom left) -> Admin Panel -> Settings**:

1. **Connections:**
   * **OpenAI API URL:** `http://127.0.0.1:8100/v1` | **Key:** `sk-local` | **Model IDs:** *(leave blank to auto-discover all models)* -> click **Verify (refresh icon)** -> **Save**.
2. **Models (Clean Up Chat Dropdown):**
   * Toggle visibility **OFF** for non-chat backends (`granite-embed-r2`, `flux3-klein-8gb`, `qwen-image-2.1-hybrid`) so only your chat and coding models appear in the chat selector.
3. **Documents (GPU PDF & Text RAG):**
   * **Embedding Model Engine:** `OpenAI`
   * **OpenAI API Base URL:** `http://127.0.0.1:8100/v1` | **API Key:** `sk-local`
   * **Embedding Model:** `granite-embed-r2`
   * **Embedding Batch Size:** `16` | **Chunk Size:** `2000` | **Chunk Overlap:** `200` -> click **Save**.
4. **Audio (External Native C++ Whisper `:8101` + Piper `:8102`):**
   * **Speech-to-Text:** Engine `OpenAI` | URL `http://127.0.0.1:8101/v1` | Key `sk-local` | STT Model `whisper-1` | Request Format `Multipart Upload`.
   * **Text-to-Speech:** Engine `OpenAI` | URL `http://127.0.0.1:8102/v1` | Key `sk-local` | TTS Model `tts-1` | TTS Voice `auto` -> click **Save**.
5. **Images (Exclusive VRAM Image Gen & Edit):**
   * Master Toggle: **ON** | **Image Generation Engine:** `OpenAI`
   * **OpenAI API Base URL:** `http://127.0.0.1:8100/v1` | **API Key:** `sk-local`
   * **Model:** `flux3-klein-8gb` *(switch to `qwen-image-2.1-hybrid` anytime for higher text/typography accuracy)* -> click **Save**.


## 6. Complete Verification Checklist

Run through these checks once to confirm every modality works seamlessly:

| # | Test Area | Exact Action | Expected Result |
| :--- | :--- | :--- | :--- |
| **1** | **Chat & Speed** | Select **`gemma-4-e4b-16k`** (or **`qwen3.5-9b-16k`**) in a New Chat and send a prompt. | Streams at **~60–80+ t/s** on your RTX 5060 with immediate GPU idle drop after completion. |
| **2** | **Vision / OCR** | On any Model, click **`+` -> Upload Files**, attach a screenshot/photo, and ask `"Describe this image."` | Reads image text and visual details accurately via `--mmproj`. |
| **3** | **English STT (Mic)** | Click the **Microphone** icon, speak an English sentence, and click the checkmark. | Mic opens immediately (`<0.5s`) and transcribes accurately via your standalone C++ Whisper server on `:8101` (`0 MB VRAM`). |
| **4** | **Auto Telugu & English TTS** | Click the **Speaker** icon under an English reply, then ask `"Write a short proverb in Telugu script"` and click **Speaker** on the Telugu reply. | Speaks English and Telugu audio seamlessly through your standalone C++ Piper TTS server on `:8102`. |
| **5** | **GPU PDF RAG** | Attach a multi-megabyte PDF (`+` -> Upload Files) and ask a question about its contents. | `llama-swap` briefly swaps to `granite-embed-r2`, indexes the PDF in seconds with zero `400` errors, and answers from the document. |
| **6** | **Image Generation** | Keep **Any Model Selected** selected, click **`+` -> Image** (so the blue *Image* badge appears), and send `"A futuristic street in Hyderabad at night, 4k"`. | `llama-swap` unloads the LLM, runs `flux3-klein-8gb` via `sd-server.exe`, and renders the image in chat. |
| **7** | **Kilo Code (VS Code)** | Set Provider to **`OpenAI Compatible`**, Base URL `http://127.0.0.1:8100/v1`, Key `sk-local`, Model **`qwen4-35b-64k`** (or **`qwen3.6-35b-64k`**), and Reasoning Effort to **`low`** or **`high`** (never `medium`). | Reads files, proposes diffs, and executes tool calls cleanly at ~35–45+ t/s. |
| **8** | **Claude Code (CLI)** | In terminal, set `ANTHROPIC_BASE_URL=http://127.0.0.1:8100`, `ANTHROPIC_AUTH_TOKEN=sk-local`, `ANTHROPIC_API_KEY=""`, `ANTHROPIC_MODEL=qwen4-35b-64k`, then run `claude`. | Connects to `qwen4-35b-64k` via the `claude-sonnet-4-6` alias with full tool use. |
| **9** | **Graceful Shutdown** | Double-click **`G:\OpenWebUI\stop_ai.bat`**. | Both `:8200` and `:8100` terminals close cleanly and Task Manager shows **0.0 / 8.0 GB** Dedicated GPU Memory used. |
| **10** | **Basalt MoE Chat** | In a New Chat, select **`qwen4-35b`** (or **`gemma-4-26b`**) and send a prompt. | Basalt lazily loads on port 8103, proxied through llama-swap on 8100. Qwen4-35B streams at **~40–60 tok/s**, Gemma-4-26B at **~20 tok/s** within 8GB VRAM. Check `stop-basalt.ps1` kills the process tree on model swap. |

---

## 7. Troubleshooting

| Issue | Likely Cause | Fix |
|-------|--------------|-----|
| Basalt fails with "cuBLAS not found" | Missing `cublas64_13.dll`, `cublasLt64_13.dll`, or `nvblas64_13.dll` | Download cuBLAS 13 runtime from NVIDIA and copy all three DLLs beside `basalt.exe` or add to `PATH`. |
| Basalt model pack not found | `.basalt` file missing or wrong path | Verify `Qwen4-35B-A3B-NVFP4.basalt` and `Gemma-4-26B-A4B-it-NVFP4-F8.basalt` are in `G:\AIModels\Chat\` and paths in `basalt_config.json` match. |
| Basalt VRAM allocation failed | Insufficient VRAM reserve or experts don't fit | Adjust `vram-reserve-mib`, `resident-budget-gib`, and `ram-reserve-mib` in `basalt_config.json` engine section. |
| Basalt process tree won't terminate | Stop script failing or port 8103 locked | Manually run `stop-basalt.ps1 -TargetPid <pid>` or check port 8103 with `netstat -ano | findstr :8103`. |

