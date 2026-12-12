# AI 小智 · ESP32-S3 语音助手

基于开源「小智」方案的 **ESP32-S3 板级移植与语音链路二次开发**：设备端负责采音、播放、字幕与硬件控制，识别 / 对话 / 合成全部放在自建 Python 服务端，两端用**一条 WebSocket** 打通。

- 唤醒 → 对话 → TTS 播报 → 语音打断 → 语音指令控制硬件，全链路真机跑通
- 板端引入 esp-sr AFE（AEC + NS + VAD），AEC 生效后可在播报过程中直接插话
- 服务端为轻量自建实现（asyncio + websockets），依赖少、易改、适合教学与二次开发

## 系统架构

```
┌──────────────────────── ESP32-S3 (ESP-IDF 5.5) ────────────────────────┐
│  PDM 麦克风 ──► audio_pump_task ──► WebSocket 上行（PCM 16k/16bit/60ms） │
│                                        │                                │
│  I2S 功放 ◄── speaker_task ◄── 128KB PSRAM 环形缓冲 ◄── TTS 下行帧      │
│  ST7789 屏 / FT6336U 触摸 / 按键 ◄── LVGL 9 字幕与交互                  │
└────────────────────────────────┬───────────────────────────────────────┘
                                 │ ws://<server>:8000/xiaozhi/v1
┌────────────────────────────────┴───────────────────────────────────────┐
│  Python 服务端 (server/xiaozhi_mini)                                    │
│  VAD 判停 ─► ASR（SenseVoice / Whisper）─► LLM（OpenAI 兼容，流式）      │
│                    ─► TTS（edge-tts / CosyVoice）─► 切句下发 PCM         │
│  四态状态机：休眠 / 对话 / 播报 / 挽留；支持 abort 打断整条流水线        │
└────────────────────────────────────────────────────────────────────────┘
```

## 目录结构

```
Ai智能小智/
├── firmware/esp32_board/        # ESP32-S3 固件（ESP-IDF 工程，工程名 esp32_audio）
│   ├── main/                    # 入口、板级初始化、LVGL 移植、字幕 UI、中文字库
│   └── components/
│       ├── BSP/                 # 板级驱动：AUDIO/I2C/KEY/LCD/LED/SPIFFS/TOUCH/WIFI/XL9555
│       ├── websocket/           # WebSocket 客户端封装
│       └── xiaozhi/             # 小智协议层 + 板端 MCP Server
├── server/xiaozhi_mini/         # Python 服务端（asyncio + websockets）
│   ├── core/                    # 状态机与流水线、ASR、LLM、TTS、VAD、MCP 桥
│   └── utils/                   # 日志
└── docs/                        # 开发文档、移植手册、实训方案、架构图、代码解析页
```

## 硬件与软件环境

| 项目 | 说明 |
| --- | --- |
| 主控 | ESP32-S3（16MB Flash + 八线 PSRAM） |
| 显示 | ST7789 8080 并口屏（I80）+ FT6336U 电容触摸 |
| 音频 | PDM 数字麦克风 + I2S DAC 功放 |
| IO 扩展 | XL9555（喇叭使能、LCD 复位等） |
| 分区表 | app 5MB / model 4MB（唤醒词）/ littlefs 512KB |
| 固件 | ESP-IDF 5.5 + FreeRTOS + LVGL 9 + esp-sr(AFE) |
| 服务端 | Python 3.10+，websockets / pydantic-settings / silero-vad / funasr / openai |

## 快速开始

### 1. 服务端

```bash
cd server/xiaozhi_mini
python -m venv .venv
.venv\Scripts\activate          # Linux / macOS: source .venv/bin/activate
pip install -r requirements.txt

copy .env.example .env          # 填入 LLM / ASR / TTS 的 API Key
python app.py                   # 默认监听 0.0.0.0:8000
```

浏览器打开 `http://<服务器IP>:8000/`，返回 `Server is running` 即部署成功。
首次使用本地 ASR 会从 ModelScope 下载 SenseVoiceSmall 模型到 `models/`（数百 MB）。

### 2. 固件

```bash
cd firmware/esp32_board
copy main\wifi_credentials.h.example main\wifi_credentials.h   # 填自己的 WiFi
# 修改 components/xiaozhi/xiaozhi.h 里的 XIAOZHI_WS_SERVER 为服务端地址

idf.py set-target esp32s3
idf.py build
idf.py -p COMx flash monitor
```

## 通信协议要点

- **单连接双通道**：一条 WebSocket 同时承载文本帧（JSON 信令 `hello` / `tts` / `abort` / `mcp`）与二进制帧（PCM 音频）。
- **音频参数**：16kHz / 16bit / 单声道 / 60ms 一帧（960 采样、1920 字节），握手时随 `hello` 上报。
- **播放缓冲**：128KB 环形缓冲（优先放 PSRAM，失败回退内部 RAM），解耦 WS 回调与播放任务。
- **打断**：播报中按键上升沿 → 清空播放缓冲 + 发 `abort` + 丢弃 200ms 在途帧；服务端收到 `abort` 取消 ASR→LLM→TTS 流水线。
- **回声消除**：播放 PCM 同帧复制作 AEC 参考信号，与麦克风数据交织送入 AFE，只在人声闸门内上传降噪音频。
- **设备控制**：板端 MCP Server 暴露 LED 等工具，大模型通过 JSON-RPC 调用，实现"说话点灯"。

## 文档

| 文档 | 内容 |
| --- | --- |
| [开发文档](docs/开发文档.md) | 系统架构、协议细节、模块划分 |
| [开发文档 v0.4 · VAD/AEC 方案](docs/开发文档_v0.4_VAD_AEC方案.md) | 引入 esp-sr AFE 的回声消除与降噪方案 |
| [移植实验手册](docs/移植实验手册.md) | 从零把方案移植到自己板子的完整步骤与排错 |
| [一天实训方案](docs/一天实训方案.md) | 教学版：一天完成全链路联调与二次开发 |
| [docs/diagrams](docs/diagrams) | 端到端流程图（drawio） |
| [docs/code-reading](docs/code-reading) | 各模块逐段代码解析页 |

## 说明

- 板端协议与思路参考开源项目 [xiaozhi-esp32](https://github.com/78/xiaozhi-esp32)，BSP 驱动、LVGL 移植、服务端流水线为本项目自行实现与调试。
- 仓库不包含 `.env`、`wifi_credentials.h`、ASR 模型权重与编译产物，按上文模板自行补齐。
- 本项目用于学习与面试展示，模型与第三方服务的使用请遵守各平台条款。
