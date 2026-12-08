"""A fake relay for exit_test: takes any WebSocket and prints how it closed.

    python plugin/tests/exit_relay.py [port]      (8099)

"closed 1000 'host left'" is a clean close from the client; "dropped" means the
TCP connection ended without a close frame.
"""

import asyncio
import sys

import websockets


async def handler(ws):
    print(f"open {ws.request.path}", flush=True)
    try:
        async for _ in ws:
            pass
    except websockets.ConnectionClosed:
        pass
    rcvd = ws.close_code is not None and getattr(ws.protocol, "close_rcvd", None) is not None
    if rcvd:
        print(f"closed {ws.close_code} {ws.close_reason!r}", flush=True)
    else:
        print(f"dropped (code {ws.close_code})", flush=True)


async def main(port: int) -> None:
    async with websockets.serve(handler, "127.0.0.1", port):
        print(f"exit relay on ws://127.0.0.1:{port}", flush=True)
        await asyncio.Future()


if __name__ == "__main__":
    asyncio.run(main(int(sys.argv[1]) if len(sys.argv) > 1 else 8099))
