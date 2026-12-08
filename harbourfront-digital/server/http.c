#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <signal.h>
#include <sys/wait.h>
#include "http.h"

static int server_fd;

// Send a file as the HTTP response
static void res_send_file(HttpResponse* self, char* path, char* content_type) {
  FILE* file = fopen(path, "rb");
  if (!file) {
    perror("Error opening file");
    char* err = "HTTP/1.1 404 Not Found\r\n\r\n";
    send(self->client_socket, err, strlen(err), 0);
    return;
  }

  char header[512];
  sprintf(header, "HTTP/1.1 200 OK\r\nContent-Type: %s\r\n\r\n", content_type);
  send(self->client_socket, header, strlen(header), 0);

  char buffer[1024];
  int bytes;
  while ((bytes = fread(buffer, 1, sizeof(buffer), file)) > 0) {
    send(self->client_socket, buffer, bytes, 0);
  }
  fclose(file);
}

// Simple string comparison function
bool areStringsEqual(const char* str1, const char* str2) {
  return strcmp(str1, str2) == 0;
}

void server_init(int port, const char* ip) {
  server_fd = socket(AF_INET, SOCK_STREAM, 0);

  struct sockaddr_in addr;
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  addr.sin_addr.s_addr = inet_addr(ip); // Converts "0.0.0.0" to network byte order

  int opt = 1;
  setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

  if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
    perror("Bind failed");
    exit(1);
  }

  listen(server_fd, 128);
  printf("Server listening on http://%s:%d\n", ip, port);
}

void server_start(void (*handler)(HttpRequest*, HttpResponse*)) {
  signal(SIGCHLD, SIG_IGN);

  while (1) {
    int client = accept(server_fd, NULL, NULL);
    if (client < 0) continue;

    pid_t pid = fork();
    if (pid < 0) {
      close(client);
      continue;
    }

    if (pid == 0) {
      close(server_fd);

      char buffer[2048] = { 0 };
      read(client, buffer, sizeof(buffer) - 1);

      HttpRequest req;
      sscanf(buffer, "%9s %254s", req.method, req.path);

      HttpResponse res;
      res.client_socket = client;
      res.send_file = res_send_file;

      handler(&req, &res);
      close(client);
      exit(0);
    }

    close(client);
  }
}