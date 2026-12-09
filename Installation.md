markdown
# Local Multimodal AI Stack (Windows 11 + RTX 5060 8GB + i5 10th Gen + 32GB RAM)

* **Routing & VRAM Manager:** `llama-swap` (`127.0.0.1:8100`) — enforces strict 1-at-a-time GPU exclusivity (`8GB VRAM`) across all LLMs, embeddings, and diffusion models.
* **Standalone Native C++ Voice Servers:** External OpenAI-compatible C++ Whisper STT (`127.0.0.1:8101`) and Piper TTS (`127.0.0.1:8102`) servers (`0 VRAM`), managed independently outside `llama-swap`.
* **Web UI:** Open WebUI (`0.0.0.0:8200`, LAN-restricted) — isolated on `G:\OpenWebUI` with all databases/caches pinned to `I:\WebUIData`.
* **Storage Layout:** Binaries & Config on `C:\AI\` (NVMe) | Models & WebUI App on `G:\` (High-Speed SSD) | WebUI Data & Caches on `I:\` (High-Capacity HDD).

> **Storage Tiering & Performance Architecture:**
> * **`C:\` (NVMe SSD — Windows OS & Binaries):** Houses the Windows installation alongside lightweight inference binaries and configuration files (`C:\AI\`) for instant server startup without consuming OS drive space with multi-gigabyte weights.
> * **`G:\` (High-Speed SSD — Limited Capacity, Fast Read/Write):** Dedicated to active model weights (`G:\AIModels\`) and the Open WebUI runtime (`G:\OpenWebUI\`). Placing models here delivers optimal throughput for rapid model swapping and `mmap` streaming (such as Qwen4-35B-A3B's 20B N-gram embedding table), where high sequential and random read speeds are essential.
> * **`I:\` (High-Capacity HDD — Large Storage, Slower Read/Write):** Offloads bulk application data, SQLite databases, vector embeddings, Hugging Face download caches, and temporary files (`I:\WebUIData\`), preserving scarce high-speed SSD capacity on `G:\` while keeping `C:\` completely free of storage bloat.

---

## 1. Directory Setup & Server Binary Downloads (`C:\AI\Bin\`)

Create all directories first. Keep each binary in its own subfolder and **never** add them to your global Windows `PATH` so CUDA 13.5 and CUDA 12 DLLs remain isolated:

```powershell
New-Item -ItemType Directory -Force -Path `
  "C:\AI\Bin\llama", "C:\AI\Bin\sd", `
  "G:\AIModels\Chat", "G:\AIModels\Embeddings", "G:\AIModels\SD", `
  "G:\OpenWebUI", "I:\WebUIData\hf_cache", "I:\WebUIData\torch_cache", "I:\WebUIData\temp"
```

### Official Download URLs for Server Binaries (Windows x64)

| Binary | Target Folder | Official Release Page & Asset to Download |
| :--- | :--- | :--- |
| **`llama-swap.exe`** | `C:\AI\Bin\` | [mostlygeek/llama-swap Releases](https://github.com) -> `llama-swap_..._windows_amd64.zip` (extract `llama-swap.exe` into `C:\AI\Bin\`) |
| **`llama-server.exe`** | `C:\AI\Bin\llama\` | [ggml-org/llama.cpp Releases](https://github.com) -> `llama-...-bin-win-cuda-13.5-x64.zip` (`b12973+` / PR `#33626+` required for Qwen4-35B-A3B + `cudart-llama-bin-win-cuda-13.x-x64.zip`) |
| **`sd-server.exe`** | `C:\AI\Bin\sd\` | [leejet/stable-diffusion.cpp Releases](https://github.com) -> `sd-master-...-bin-win-cuda12-x64.zip` (extract `sd-server.exe` + CUDA 12 DLLs) |

*(Note: Native C++ Whisper STT on `:8101` and Piper TTS on `:8102` are already deployed on your standalone voice server.)*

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

## 3. Download Models & Flatten Subdirectories (`G:\AIModels\`)

Because `hf download` preserves repository subfolder paths (such as `UD-IQ4_XS/...`), the final commands move all downloaded `.gguf` and `.safetensors` files directly into the root of each target model folder on your high-speed `G:\` SSD and remove empty subfolders:

```powershell
$env:HF_HOME = "I:\WebUIData\hf_cache"
$hf = "G:\OpenWebUI\venv\Scripts\hf.exe"

# 1. Chat, Vision & Coding Models -> G:\AIModels\Chat
& $hf download unsloth/gemma-4-E4B-it-GGUF google_gemma-4-E4B-it-Q4_K_M.gguf mmproj-google_gemma-4-E4B-it-f16.gguf --local-dir "G:\AIModels\Chat"
& $hf download unsloth/Qwen3.5-9B-GGUF Qwen3.5-9B-IQ4_XS.gguf mmproj-Qwen3.5-9B-BF16.gguf --local-dir "G:\AIModels\Chat"
& $hf download unsloth/gemma-4-26B-A4B-it-GGUF gemma-4-26B-A4B-it-UD-IQ4_XS.gguf mmproj-gemma-4-26B-A4B-it-BF16.gguf --local-dir "G:\AIModels\Chat"
& $hf download unsloth/Qwen3-Coder-30B-A3B-Instruct-GGUF Qwen3-Coder-30B-A3B-Instruct-IQ4_XS.gguf --local-dir "G:\AIModels\Chat"
& $hf download unsloth/Qwen3.6-35B-A3B-GGUF Qwen3.6-35B-A3B-UD-IQ4_XS.gguf mmproj-BF16.gguf --local-dir "G:\AIModels\Chat"
& $hf download unsloth/Qwen4-35B-A3B-GGUF --include "UD-IQ4_XS/*" --local-dir "G:\AIModels\Chat"

# 2. Embeddings -> G:\AIModels\Embeddings
& $hf download ibm-granite/granite-embedding-311m-multilingual-r2-GGUF granite-embedding-311m-multilingual-r2-q8_0.gguf --local-dir "G:\AIModels\Embeddings"

# 3. Image Generation & Editing -> G:\AIModels\SD
& $hf download unsloth/FLUX.3-Image-Klein-GGUF FLUX.3-Image-Klein-UD-Q3_K_XL.gguf --local-dir "G:\AIModels\SD"
& $hf download black-forest-labs/FLUX.2-dev flux2-vae.safetensors --local-dir "G:\AIModels\SD"
& $hf download Qwen/Qwen3-VL-4B-Instruct-GGUF Qwen3-VL-4B-Instruct-Q4_K_M.gguf --local-dir "G:\AIModels\SD"
& $hf download Qwen/Qwen-Image-2.1-GGUF qwen-image-2.1-Q4_K_M.gguf qwen_image_2.1_vae_bf16.safetensors --local-dir "G:\AIModels\SD"
& $hf download Qwen/Qwen3-VL-8B-Instruct-GGUF Qwen3-VL-8B-Instruct-Q4_K_M.gguf mmproj-Qwen3-VL-8B-Instruct-Q8_0.gguf --local-dir "G:\AIModels\SD"

# Move all nested HF downloads into top-level model folders & clean empty directories
foreach ($dir in @("G:\AIModels\Chat", "G:\AIModels\Embeddings", "G:\AIModels\SD")) {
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
healthCheckTimeout: 120

macros:
  "llama-srv": >
    C:\AI\Bin\llama\llama-server.exe --port ${PORT} --jinja -fa on --fit on

  "sd-srv": >
    C:\AI\Bin\sd\sd-server.exe --listen-port ${PORT} --diffusion-fa

  "m-gemma4-e4b-vis": >
    -m G:\AIModels\Chat\google_gemma-4-E4B-it-Q4_K_M.gguf
    --mmproj G:\AIModels\Chat\mmproj-google_gemma-4-E4B-it-f16.gguf
  "m-gemma4-e4b-txt": >
    -m G:\AIModels\Chat\google_gemma-4-E4B-it-Q4_K_M.gguf

  "m-qwen35-9b-vis": >
    -m G:\AIModels\Chat\Qwen3.5-9B-IQ4_XS.gguf
    --mmproj G:\AIModels\Chat\mmproj-Qwen3.5-9B-BF16.gguf
    --reasoning-format deepseek
  "m-qwen35-9b-txt": >
    -m G:\AIModels\Chat\Qwen3.5-9B-IQ4_XS.gguf
    --reasoning-format deepseek

  "m-gemma4-26b-vis": >
    -m G:\AIModels\Chat\gemma-4-26B-A4B-it-UD-IQ4_XS.gguf
    --mmproj G:\AIModels\Chat\mmproj-gemma-4-26B-A4B-it-BF16.gguf
  "m-gemma4-26b-txt": >
    -m G:\AIModels\Chat\gemma-4-26B-A4B-it-UD-IQ4_XS.gguf

  "m-qwen3-coder": >
    -m G:\AIModels\Chat\Qwen3-Coder-30B-A3B-Instruct-IQ4_XS.gguf

  "m-qwen36-35b-vis": >
    -m G:\AIModels\Chat\Qwen3.6-35B-A3B-UD-IQ4_XS.gguf
    --mmproj G:\AIModels\Chat\mmproj-BF16.gguf
    --temp 0.7 --top-p 0.95 --top-k 20 --min-p 0.0
  "m-qwen36-35b-txt": >
    -m G:\AIModels\Chat\Qwen3.6-35B-A3B-UD-IQ4_XS.gguf
    --temp 0.7 --top-p 0.95 --top-k 20 --min-p 0.0

  "m-qwen4-35b-txt": >
    -m G:\AIModels\Chat\Qwen4-35B-A3B-UD-IQ4_XS-00001-of-00002.gguf
    --load-mode mmap
    --lazy-mode on
    -ot per_layer_token_embd=CPU
    --spec-type draft-mtp
    --spec-draft-n-max 1
    --temp 0.7 --top-p 0.95 --top-k 20 --min-p 0.0

models:
  # 1. GEMMA 4 E4B (Full 8GB GPU | Max 128K)
  "gemma-4-e4b-8k":
    cmd: ${llama-srv} ${m-gemma4-e4b-vis} -ngl 99 -c 8192 -ctk q8_0 -ctv q8_0
  "gemma-4-e4b-16k":
    cmd: ${llama-srv} ${m-gemma4-e4b-vis} -ngl 99 -c 16384 -ctk q8_0 -ctv q8_0
  "gemma-4-e4b-32k":
    cmd: ${llama-srv} ${m-gemma4-e4b-vis} -ngl 99 -c 32768 -ctk q4_0 -ctv q4_0
  "gemma-4-e4b-64k":
    cmd: ${llama-srv} ${m-gemma4-e4b-txt} -ngl 99 -c 65536 -ctk q4_0 -ctv q4_0
  "gemma-4-e4b-128k":
    cmd: ${llama-srv} ${m-gemma4-e4b-txt} -ngl 99 -c 131072 -ctk q4_0 -ctv q4_0

  # 2. QWEN 3.5 9B (Full 8GB GPU | Max 256K)
  "qwen3.5-9b-8k":
    cmd: ${llama-srv} ${m-qwen35-9b-vis} -ngl 99 -c 8192 -ctk q8_0 -ctv q8_0
  "qwen3.5-9b-16k":
    cmd: ${llama-srv} ${m-qwen35-9b-vis} -ngl 99 -c 16384 -ctk q8_0 -ctv q8_0
  "qwen3.5-9b-32k":
    cmd: ${llama-srv} ${m-qwen35-9b-vis} -ngl 99 -c 32768 -ctk q4_0 -ctv q4_0
  "qwen3.5-9b-64k":
    cmd: ${llama-srv} ${m-qwen35-9b-txt} -ngl 99 -c 65536 -ctk q4_0 -ctv q4_0
  "qwen3.5-9b-128k":
    cmd: ${llama-srv} ${m-qwen35-9b-txt} -ngl 99 -c 131072 -ctk q4_0 -ctv q4_0
  "qwen3.5-9b-256k":
    cmd: ${llama-srv} ${m-qwen35-9b-txt} -ngl 99 -c 262144 -ctk q4_0 -ctv q4_0

  # 3. GEMMA 4 26B-A4B MoE (Attention + KV in 8GB VRAM, Experts in 32GB RAM | Max 256K)
  "gemma-4-26b-8k":
    cmd: ${llama-srv} ${m-gemma4-26b-vis} -ngl 99 -ot "exps=CPU" -c 8192 -ctk q8_0 -ctv q8_0
  "gemma-4-26b-32k":
    cmd: ${llama-srv} ${m-gemma4-26b-vis} -ngl 99 -ot "exps=CPU" -c 32768 -ctk q4_0 -ctv q4_0
  "gemma-4-26b-64k":
    cmd: ${llama-srv} ${m-gemma4-26b-txt} -ngl 99 -ot "exps=CPU" -c 65536 -ctk q4_0 -ctv q4_0
  "gemma-4-26b-128k":
    cmd: ${llama-srv} ${m-gemma4-26b-txt} -ngl 99 -ot "exps=CPU" -c 131072 -ctk q4_0 -ctv q4_0
  "gemma-4-26b-256k":
    cmd: ${llama-srv} ${m-gemma4-26b-txt} -ngl 99 -ot "exps=CPU" -c 262144 -ctk q4_0 -ctv q4_0

  # 4. QWEN3-CODER 30B-A3B MoE (Attention + KV in 8GB VRAM, Experts in 32GB RAM | Max 256K)
  "qwen3-coder-30b-16k":
    cmd: ${llama-srv} ${m-qwen3-coder} -ngl 99 -ot "exps=CPU" -c 16384 -ctk q8_0 -ctv q8_0
  "qwen3-coder-30b-32k":
    cmd: ${llama-srv} ${m-qwen3-coder} -ngl 99 -ot "exps=CPU" -c 32768 -ctk q4_0 -ctv q4_0
  "qwen3-coder-30b-64k":
    cmd: ${llama-srv} ${m-qwen3-coder} -ngl 99 -ot "exps=CPU" -c 65536 -ctk q4_0 -ctv q4_0
  "qwen3-coder-30b-128k":
    cmd: ${llama-srv} ${m-qwen3-coder} -ngl 99 -ot "exps=CPU" -c 131072 -ctk q4_0 -ctv q4_0
  "qwen3-coder-30b-256k":
    cmd: ${llama-srv} ${m-qwen3-coder} -ngl 99 -ot "exps=CPU" -c 262144 -ctk q4_0 -ctv q4_0

  # 5. QWEN3.6 35B-A3B MoE (Attention + KV in 8GB VRAM, Experts in 32GB RAM | Max 256K)
  "qwen3.6-35b-16k":
    cmd: ${llama-srv} ${m-qwen36-35b-vis} -ngl 99 -ot "exps=CPU" -c 16384 -ctk q8_0 -ctv q8_0
  "qwen3.6-35b-32k":
    cmd: ${llama-srv} ${m-qwen36-35b-vis} -ngl 99 -ot "exps=CPU" -c 32768 -ctk q8_0 -ctv q8_0
  "qwen3.6-35b-64k":
    cmd: ${llama-srv} ${m-qwen36-35b-txt} -ngl 99 -ot "exps=CPU" -c 65536 -ctk q8_0 -ctv q8_0
  "qwen3.6-35b-128k":
    cmd: ${llama-srv} ${m-qwen36-35b-txt} -ngl 99 -ot "exps=CPU" -c 131072 -ctk q4_0 -ctv q4_0
  "qwen3.6-35b-256k":
    cmd: ${llama-srv} ${m-qwen36-35b-txt} -ngl 99 -ot "exps=CPU" -c 262144 -ctk q4_0 -ctv q4_0

  # 6. QWEN4 35B-A3B MoE (Attention + Hot MoE Cache in 8GB VRAM, Experts in 32GB RAM, N-gram on SSD G:\ | Max 128K)
  "qwen4-35b-32k":
    cmd: ${llama-srv} ${m-qwen4-35b-txt} --moe-cache-mib 2560 -c 32768 -ctk q8_0 -ctv q8_0
  "qwen4-35b-64k":
    aliases: ["claude-sonnet-4-6"]
    cmd: ${llama-srv} ${m-qwen4-35b-txt} --moe-cache-mib 2048 -c 65536 -ctk q8_0 -ctv q8_0
  "qwen4-35b-128k":
    cmd: ${llama-srv} ${m-qwen4-35b-txt} --moe-cache-mib 1024 -c 131072 -ctk q8_0 -ctv q8_0

  # 7. GPU EMBEDDINGS (32K Batch Buffer)
  "granite-embed-r2":
    aliases: ["text-embedding-3-small", "embeddings"]
    cmd: >
      C:\AI\Bin\llama\llama-server.exe
      -m G:\AIModels\Embeddings\granite-embedding-311m-multilingual-r2-q8_0.gguf
      --port ${PORT} --embeddings -ngl 99 -fa on -c 32768 -b 32768 -ub 32768 -np 4 -cb

  # 8. IMAGE GEN & EDIT (CUDA 12 sd-server)
  "flux3-klein-8gb":
    aliases: ["gpt-image-1", "dall-e-3"]
    checkEndpoint: /
    cmd: >
      ${sd-srv}
      --diffusion-model G:\AIModels\SD\FLUX.3-Image-Klein-UD-Q3_K_XL.gguf
      --llm G:\AIModels\SD\Qwen3-VL-4B-Instruct-Q4_K_M.gguf
      --vae G:\AIModels\SD\flux2-vae.safetensors
      --steps 4 --cfg-scale 1.0

  "qwen-image-2.1-hybrid":
    checkEndpoint: /
    cmd: >
      ${sd-srv}
      --diffusion-model G:\AIModels\SD\qwen-image-2.1-Q4_K_M.gguf
      --llm G:\AIModels\SD\Qwen3-VL-8B-Instruct-Q4_K_M.gguf
      --mmproj G:\AIModels\SD\mmproj-Qwen3-VL-8B-Instruct-Q8_0.gguf
      --vae G:\AIModels\SD\qwen_image_2.1_vae_bf16.safetensors
      --steps 20 --cfg-scale 2.5 --offload-to-cpu

groups:
  "gpu-models":
    swap: true
    exclusive: false
    members:
      - "gemma-4-e4b-8k"
      - "gemma-4-e4b-16k"
      - "gemma-4-e4b-32k"
      - "gemma-4-e4b-64k"
      - "gemma-4-e4b-128k"
      - "qwen3.5-9b-8k"
      - "qwen3.5-9b-16k"
      - "qwen3.5-9b-32k"
      - "qwen3.5-9b-64k"
      - "qwen3.5-9b-128k"
      - "qwen3.5-9b-256k"
      - "gemma-4-26b-8k"
      - "gemma-4-26b-32k"
      - "gemma-4-26b-64k"
      - "gemma-4-26b-128k"
      - "gemma-4-26b-256k"
      - "qwen3-coder-30b-16k"
      - "qwen3-coder-30b-32k"
      - "qwen3-coder-30b-64k"
      - "qwen3-coder-30b-128k"
      - "qwen3-coder-30b-256k"
      - "qwen3.6-35b-16k"
      - "qwen3.6-35b-32k"
      - "qwen3.6-35b-64k"
      - "qwen3.6-35b-128k"
      - "qwen3.6-35b-256k"
      - "qwen4-35b-32k"
      - "qwen4-35b-64k"
      - "qwen4-35b-128k"
      - "granite-embed-r2"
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


### 4.2 Session-Isolated Startup Script (`G:\OpenWebUI\start_ai.bat`)

#### Script Code
```bat
@echo off
setlocal
chcp 65001 >nul
set PYTHONUTF8=1
set PYTHONIOENCODING=utf-8

title Local AI Stack (llama-swap :8100 + Open WebUI :8200)

set DATA_DIR=I:\WebUIData
set HF_HOME=I:\WebUIData\hf_cache
set TORCH_HOME=I:\WebUIData\torch_cache
set TEMP=I:\WebUIData\temp
set TMP=I:\WebUIData\temp
if not exist "I:\WebUIData\temp" mkdir "I:\WebUIData\temp"

set ENABLE_OLLAMA_API=False
set OPENAI_API_BASE_URL=http://127.0.0
set OPENAI_API_KEY=sk-local

set RAG_EMBEDDING_ENGINE=openai
set RAG_OPENAI_API_BASE_URL=http://127.0.0
set RAG_OPENAI_API_KEY=sk-local
set RAG_EMBEDDING_MODEL=granite-embed-r2
set RAG_EMBEDDING_BATCH_SIZE=16
set CHUNK_SIZE=2000
set CHUNK_OVERLAP=200

set AUDIO_STT_ENGINE=openai
set AUDIO_STT_OPENAI_API_BASE_URL=http://127.0.0
set AUDIO_STT_OPENAI_API_KEY=sk-local
set AUDIO_STT_MODEL=whisper-1

set AUDIO_TTS_ENGINE=openai
set AUDIO_TTS_OPENAI_API_BASE_URL=http://127.0.0
set AUDIO_TTS_OPENAI_API_KEY=sk-local
set AUDIO_TTS_MODEL=tts-1
set AUDIO_TTS_VOICE=auto

set ENABLE_IMAGE_GENERATION=True
set IMAGE_GENERATION_ENGINE=openai
set IMAGES_OPENAI_API_BASE_URL=http://127.0.0
set IMAGES_OPENAI_API_KEY=sk-local
set IMAGE_GENERATION_MODEL=flux3-klein-8gb

set ENABLE_TITLE_GENERATION=False
set ENABLE_TAGS_GENERATION=False
set ENABLE_FOLLOW_UP_GENERATION=False
set ENABLE_AUTOCOMPLETE_GENERATION=False

set SCARF_NO_ANALYTICS=True
set DO_NOT_TRACK=True
set ANONYMIZED_TELEMETRY=False

start "llama-swap (8100)" /min cmd /k "C:\AI\Bin\llama-swap.exe -config C:\AI\config.yaml -listen 127.0.0.1:8100"
timeout /t 3 /nobreak >nul
cmd /c "G:\OpenWebUI\venv\Scripts\open-webui.exe serve --host 0.0.0.0 --port 8200"
exit
```

#### Detailed Explanation
* **Strict Process Isolation (`setlocal`):** Scopes every `set` variable exclusively to this batch session—nothing is ever written to the Windows Registry or global System/User Environment Variables.
* **Windows UTF-8 Mode (`chcp 65001`, `PYTHONUTF8=1`):** Forces Python on Windows to use UTF-8 instead of legacy `cp1252` for all file I/O, preventing `UnicodeEncodeError` crashes when processing Telugu scripts and PDFs.
* **Zero `C:` NVMe & `G:` SSD Bloat (`DATA_DIR`, `HF_HOME`, `TORCH_HOME`, `TEMP`):** Pins Open WebUI's SQLite database (`webui.db`), vector embeddings, uploaded documents, Hugging Face download caches, and temp files strictly to your high-capacity `I:\WebUIData` HDD, leaving `C:\` (Windows NVMe) and `G:\` (high-speed model SSD) clean.
* **Split GPU (`:8100`) & External Native C++ Voice (`:8101` / `:8102`) Endpoints:** Pre-wires Chat (`OPENAI_API_BASE_URL`), RAG Embeddings (`RAG_OPENAI_API_BASE_URL`), and Image Generation (`IMAGES_OPENAI_API_BASE_URL`) to `http://127.0.0` (`llama-swap`), while routing Speech-to-Text (`AUDIO_STT_OPENAI_API_BASE_URL`) directly to `http://127.0.0` (Whisper) and Text-to-Speech (`AUDIO_TTS_OPENAI_API_BASE_URL`) directly to `http://127.0.0` (Piper TTS).
* **Eliminates Post-Reply GPU Spikes (`ENABLE_*_GENERATION=False`):** Disables Open WebUI's hidden background title, tag, follow-up, and autocomplete prompts so your RTX 5060 drops to idle immediately after completing each response.
* **LAN & Localhost Port Split:** Keeps `llama-swap` bound strictly to localhost (`127.0.0.1:8100`) while serving Open WebUI on `0.0.0.0:8200` for authenticated LAN access, and closes its shell cleanly (`exit`) when stopped.


### 4.3 Clean Port-Targeted Shutdown Script (`G:\OpenWebUI\stop_ai.bat`)

#### Script Code
```bat
@echo off
title Stopping Local AI Stack...
powershell -NoProfile -Command "Get-NetTCPConnection -LocalPort 8200 -State Listen -ErrorAction SilentlyContinue | ForEach-Object { $p = Get-CimInstance Win32_Process -Filter \"ProcessId=$($_.OwningProcess)\"; if ($p.ParentProcessId) { Stop-Process -Id $p.ParentProcessId -Force -ErrorAction SilentlyContinue }; Stop-Process -Id $_.OwningProcess -Force -ErrorAction SilentlyContinue }"
powershell -NoProfile -Command "Get-NetTCPConnection -LocalPort 8100 -State Listen -ErrorAction SilentlyContinue | ForEach-Object { $p = Get-CimInstance Win32_Process -Filter \"ProcessId=$($_.OwningProcess)\"; if ($p.ParentProcessId) { Stop-Process -Id $p.ParentProcessId -Force -ErrorAction SilentlyContinue }; Stop-Process -Id $_.OwningProcess -Force -ErrorAction SilentlyContinue }"
timeout /t 2 /nobreak >nul
taskkill /F /IM open-webui.exe >nul 2>&1
taskkill /F /IM llama-swap.exe >nul 2>&1
taskkill /F /IM llama-server.exe >nul 2>&1
taskkill /F /IM sd-server.exe >nul 2>&1
```

#### Detailed Explanation
* **Exact Port & Parent-Shell Termination (`Get-NetTCPConnection` + `Win32_Process`):** Queries Windows for the exact Process IDs (`OwningProcess`) bound to TCP ports `8200` (Open WebUI) and `8100` (`llama-swap`), closes both the server process and its hosting `cmd.exe` shell (`ParentProcessId`), and works reliably in both classic Command Prompt and Windows Terminal.
* **Complete VRAM & RAM Sweep (`taskkill /F`):** Ensures zero orphaned child GPU inference servers (`llama-server.exe`, `sd-server.exe`) remain in memory after a 2-second grace pause, freeing 100% of your 8GB VRAM on the RTX 5060 without touching your standalone C++ Whisper (`:8101`) or Piper (`:8102`) servers.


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
   * **OpenAI API URL:** `http://127.0.0` | **Key:** `sk-local` | **Model IDs:** *(leave blank to auto-discover all models)* -> click **Verify (refresh icon)** -> **Save**.
2. **Models (Clean Up Chat Dropdown):**
   * Toggle visibility **OFF** for non-chat backends (`granite-embed-r2`, `flux3-klein-8gb`, `qwen-image-2.1-hybrid`) so only your chat and coding models appear in the chat selector.
3. **Documents (GPU PDF & Text RAG):**
   * **Embedding Model Engine:** `OpenAI`
   * **OpenAI API Base URL:** `http://127.0.0` | **API Key:** `sk-local`
   * **Embedding Model:** `granite-embed-r2`
   * **Embedding Batch Size:** `16` | **Chunk Size:** `2000` | **Chunk Overlap:** `200` -> click **Save**.
4. **Audio (External Native C++ Whisper `:8101` + Piper `:8102`):**
   * **Speech-to-Text:** Engine `OpenAI` | URL `http://127.0.0` | Key `sk-local` | STT Model `whisper-1` | Request Format `Multipart Upload`.
   * **Text-to-Speech:** Engine `OpenAI` | URL `http://127.0.0` | Key `sk-local` | TTS Model `tts-1` | TTS Voice `auto` -> click **Save**.
5. **Images (Exclusive VRAM Image Gen & Edit):**
   * Master Toggle: **ON** | **Image Generation Engine:** `OpenAI`
   * **OpenAI API Base URL:** `http://127.0.0` | **API Key:** `sk-local`
   * **Model:** `flux3-klein-8gb` *(switch to `qwen-image-2.1-hybrid` anytime for higher text/typography accuracy)* -> click **Save**.


## 6. Complete Verification Checklist

Run through these checks once to confirm every modality works seamlessly:

| # | Test Area | Exact Action | Expected Result |
| :--- | :--- | :--- | :--- |
| **1** | **Chat & Speed** | Select **`gemma-4-e4b-16k`** (or **`qwen3.5-9b-16k`**) in a New Chat and send a prompt. | Streams at **~90–100+ t/s** on your RTX 5060 with immediate GPU idle drop after completion. |
| **2** | **Vision / OCR** | On any `8k`–`32k` preset (including **`qwen3.6-35b-32k`**), click **`+` -> Upload Files**, attach a screenshot/photo, and ask `"Describe this image."` | Reads image text and visual details accurately via `--mmproj`. |
| **3** | **English STT (Mic)** | Click the **Microphone** icon, speak an English sentence, and click the checkmark. | Mic opens immediately (`<0.5s`) and transcribes accurately via your standalone C++ Whisper server on `:8101` (`0 MB VRAM`). |
| **4** | **Auto Telugu & English TTS** | Click the **Speaker** icon under an English reply, then ask `"Write a short proverb in Telugu script"` and click **Speaker** on the Telugu reply. | Speaks English and Telugu audio seamlessly through your standalone C++ Piper TTS server on `:8102`. |
| **5** | **GPU PDF RAG** | Attach a multi-megabyte PDF (`+` -> Upload Files) and ask a question about its contents. | `llama-swap` briefly swaps to `granite-embed-r2`, indexes the PDF in seconds with zero `400` errors, and answers from the document. |
| **6** | **Image Generation** | Keep **`gemma-4-e4b-16k`** selected, click **`+` -> Image** (so the blue *Image* badge appears), and send `"A futuristic street in Hyderabad at night, 4k"`. | `llama-swap` unloads the LLM, runs `flux3-klein-8gb` via `sd-server.exe`, and renders the image in chat. |
| **7** | **Kilo Code (VS Code)** | Set Provider to **`OpenAI Compatible`**, Base URL `http://127.0.0`, Key `sk-local`, Model **`qwen4-35b-64k`** (or **`qwen3.6-35b-64k`**), and Reasoning Effort to **`low`** or **`high`** (never `medium`). | Reads files, proposes diffs, and executes tool calls cleanly at ~35–45+ t/s. |
| **8** | **Claude Code (CLI)** | In terminal, set `ANTHROPIC_BASE_URL=http://127.0.0.1:8100`, `ANTHROPIC_AUTH_TOKEN=sk-local`, `ANTHROPIC_API_KEY=""`, `ANTHROPIC_MODEL=qwen4-35b-64k`, then run `claude`. | Connects to `qwen4-35b-64k` via the `claude-sonnet-4-6` alias with full tool use. |
| **9** | **Graceful Shutdown** | Double-click **`G:\OpenWebUI\stop_ai.bat`**. | Both `:8200` and `:8100` terminals close cleanly and Task Manager shows **0.0 / 8.0 GB** Dedicated GPU Memory used. |

