import asyncio
from utils.logger import setup_logging, get_logger
from core.websocket_server import WebSocketServer

setup_logging()
logger = get_logger("App")

import os
os.environ["MODELSCOPE_CACHE"] = "."

async def main():
    server = WebSocketServer()
    try:
        await server.start()
    except KeyboardInterrupt:
        logger.info("收到 Ctrl+C，关闭服务")
    
if __name__ == "__main__":
    asyncio.run(main())
