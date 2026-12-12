"""小智最简化服务端配置"""
from pydantic_settings import BaseSettings, SettingsConfigDict
from functools import lru_cache

class Config(BaseSettings):
    model_config = SettingsConfigDict(env_file=".env", env_prefix="", extra="ignore")
    
    # Server
    server_ip: str = "0.0.0.0"
    server_port: int = 8000
    auth_enabled: bool = False
    auth_token: str = ""

    # VAD
    vad_type: str = "silero"
    vad_threshold: float = 0.5

    # ASR
    asr_model_type: str = "openai"          # "openai"(线上Whisper) 或 "fun_local"(本地FunASR)
    asr_base_url: str = "https://api.openai.com/v1"
    asr_api_key: str = ""
    asr_model: str = "whisper-1"
    asr_local_model_id: str = "iic/SenseVoiceSmall"        # fun_local 模式下传给 funasr 的模型ID(ModelScope), 触发完整下载
    
    # LLM
    llm_type: str = "openai"
    llm_base_url: str = "https://api.openai.com/v1"
    llm_api_key: str = ""
    llm_model: str = "gpt-4o-mini"
    llm_system_prompt: str = (
        "你是一个简洁的小智助手，运行在ESP32开发板上。\n"
        "设备操作规则(必须严格遵守):\n"
        "1. 用户要求操作设备(开关LED、查询状态等)时, 必须先调用对应工具, "
        "拿到工具返回结果后再回复用户;\n"
        "2. 严禁在没有调用工具的情况下声称已完成任何设备操作, 哪怕你认为知道结果;\n"
        "3. 即使上一轮刚操作过同一设备, 每一次新的操作要求都必须重新调用工具;\n"
        "4. 示例:\n"
        "   用户: 关闭LED灯\n"
        "   正确: 先调用 self.led_control(power='off'), 收到结果后再回复\n"
        "   错误: 不调工具直接回复'已关闭LED灯'\n"
        "5. 回复保持简短口语化, 适合语音播报。"
    )

    # TTS
    tts_type: str = "edge"                    # "edge"(微软免费,首句1~3s) 或 "cosyvoice"(阿里百炼,首音~0.5s)
    tts_voice: str = "zh-CN-XiaoxiaoNeural"
    cosyvoice_api_key: str = ""               # 阿里百炼 API Key(TTS_TYPE=cosyvoice 时必填)
    cosyvoice_model: str = "cosyvoice-v2"
    cosyvoice_voice: str = "longxiaochun_v2"  # 音色: 龙小淳

    # MCP
    mcp_enabled: bool = True
    mcp_settings_file: str = "mcp/mcp_server_settings.json"

@lru_cache(maxsize=1)
def get_config():
    return Config()
config = get_config()