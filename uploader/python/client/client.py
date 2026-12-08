import os
import socket
import sys

PORT = 5050
IP = "34.9.173.155"

def main():
    file_path = sys.argv[1]
    file_name = os.path.basename(file_path)
    file_size = os.path.getsize(file_path)

    with socket.create_connection((IP, PORT)) as sock:
        sock.sendall(f"fileName: {file_name}-------".encode())

        print()

        bytes_uploaded = 0
        uploaded_percentage = 0

        with open(file_path, "rb") as f:
            while chunk := f.read(65536):
                sock.sendall(chunk)
                bytes_uploaded += len(chunk)
                new_percentage = int((bytes_uploaded / file_size) * 100)

                if new_percentage != uploaded_percentage:
                    uploaded_percentage = new_percentage
                    print(f"\033[1A\033[2K\rUploading... {uploaded_percentage}%")

        print("The file was successfully uploaded!")

if __name__ == "__main__":
    main()