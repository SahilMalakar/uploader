import asyncio
import os


class UploadProtocol(asyncio.Protocol):
    def __init__(self):
        self.transport = None
        self.file = None
        self.first_chunk = True

    def connection_made(self, transport):
        self.transport = transport
        print(f"New connection!")

    def data_received(self, data: bytes):
        if self.first_chunk:
            self.first_chunk = False
            self.transport.pause_reading()  # pause receiving data from the client

            divider_idx = data.find(b"-------")
            file_name = data[10:divider_idx].decode("utf-8")

            os.makedirs("storage", exist_ok=True)
            self.file = open(f"storage/{file_name}", "wb")
            self.file.write(data[divider_idx + 7:])

            self.transport.resume_reading()  # resume receiving data from the client
        else:
            self.file.write(data)

    def connection_lost(self, exc):
        if self.file:
            self.file.close()
            self.file = None
        print("Connection ended!")


async def main():
    loop = asyncio.get_running_loop()
    server = await loop.create_server(UploadProtocol, "0.0.0.0", 5050)
    addr = server.sockets[0].getsockname()
    print(f"Uploader server opened on {addr}")
    async with server:
        await server.serve_forever()


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        pass