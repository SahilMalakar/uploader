#include <arpa/inet.h>
#include <cstring>
#include <fstream>
#include <iostream>
#include <netinet/in.h>
#include <string>
#include <string_view>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>
#include <vector>

void handleConnection(int clientFd) {
  std::cout << "New connection!" << std::endl;

  std::ofstream file;
  bool firstChunk = true;
  std::vector<char> buf(32 * 1024);

  while (true) {
    ssize_t n = recv(clientFd, buf.data(), buf.size(), 0);
    if (n <= 0) {
      if (file.is_open()) file.close();
      std::cout << "Connection ended!" << std::endl;
      break;
    }

    std::string_view data(buf.data(), n);

    if (firstChunk) {
      firstChunk = false;
      size_t dividerIdx = data.find("-------");
      std::string fileName(data.substr(10, dividerIdx - 10));

      file.open("storage/" + fileName, std::ios::binary);
      if (!file) {
        std::cerr << "Error opening file" << std::endl;
        break;
      }
      file.write(buf.data() + dividerIdx + 7, n - (ssize_t)(dividerIdx + 7));
    }
    else {
      file.write(buf.data(), n);
    }
  }

  close(clientFd);
}

int main() {
  int serverFd = socket(AF_INET, SOCK_STREAM, 0);
  int opt = 1;
  setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(5050);
  addr.sin_addr.s_addr = INADDR_ANY;

  bind(serverFd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
  listen(serverFd, SOMAXCONN);

  std::cout << "Uploader server opened on 0.0.0.0:5050" << std::endl;

  while (true) {
    int clientFd = accept(serverFd, nullptr, nullptr);
    if (clientFd < 0) continue;
    std::thread(handleConnection, clientFd).detach();
  }

  return 0;
}