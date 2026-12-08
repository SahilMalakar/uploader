#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include "http.h"

void handler(HttpRequest* req, HttpResponse* res) {
  printf("Received request: %s %s\n", req->method, req->path);

  if (!areStringsEqual(req->method, "GET")) {
    char* err = "HTTP/1.1 405 Method Not Allowed\r\n\r\n";
    send(res->client_socket, err, strlen(err), 0);
    return;
  }

  if (areStringsEqual(req->path, "/")) {
    res->send_file(res, "./public/index.html", "text/html");
  }
  else if (areStringsEqual(req->path, "/styles.css")) {
    res->send_file(res, "./public/styles.css", "text/css");
  }
  else if (areStringsEqual(req->path, "/main.js")) {
    res->send_file(res, "./public/main.js", "application/javascript");
  }
  else {
    char* err = "HTTP/1.1 404 Not Found\r\n\r\n";
    send(res->client_socket, err, strlen(err), 0);
  }
}

int main() {
  server_init(8030, "0.0.0.0");
  server_start(handler);
  return 0;
}