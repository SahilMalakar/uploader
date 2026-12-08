#include <arpa/inet.h>
#include <fstream>
#include <iostream>
#include <netinet/in.h>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

// Define port number and IP address
const int PORT = 5050;
const char* IP_ADDRESS = "3.74.152.114";

int main(int argc, char* argv[]) {
  std::string filePath = argv[1];
  std::string fileName = filePath.substr(filePath.find_last_of("/\\") + 1);

  std::ifstream file(filePath, std::ios::binary | std::ios::ate);
  long fileSize = file.tellg();
  file.seekg(0);

  int sock = socket(AF_INET, SOCK_STREAM, 0);

  if (sock < 0) {
    std::cerr << "Failed to create socket\n";
    return 1;
  }

  sockaddr_in addr{};

  addr.sin_family = AF_INET;
  addr.sin_port = htons(PORT);
  inet_pton(AF_INET, IP_ADDRESS, &addr.sin_addr);

  if (connect(sock, (sockaddr*)&addr, sizeof(addr)) < 0) {
    std::cerr << "Connection failed: " << strerror(errno) << "\n";
    close(sock);
    return 1;
  }

  std::string header = "fileName: " + fileName + "-------";
  send(sock, header.c_str(), header.size(), 0);

  std::cout << "\n";

  char buffer[65536];
  long bytesUploaded = 0;
  int uploadedPercentage = 0;

  while (file.read(buffer, sizeof(buffer)) || file.gcount() > 0) {
    int n = file.gcount();
    send(sock, buffer, n, 0);
    bytesUploaded += n;
    int newPercentage = (int)((bytesUploaded * 100) / fileSize);

    if (newPercentage != uploadedPercentage) {
      uploadedPercentage = newPercentage;
      std::cout << "\033[1A\033[2K\rUploading... " << uploadedPercentage << "%\n";
    }
  }

  std::cout << "The file was successfully uploaded!\n";
  close(sock);
  return 0;
}