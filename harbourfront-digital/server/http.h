#ifndef HTTP_H
#define HTTP_H

#include <stdbool.h>

typedef struct {
  char method[10];
  char path[255];
} HttpRequest;


typedef struct HttpResponse HttpResponse;

struct HttpResponse {
  int client_socket;
  void (*send_file)(HttpResponse* self, char* path, char* content_type);
};

bool areStringsEqual(const char* str1, const char* str2);
void server_init(int port, const char* ip);
void server_start(void (*handler)(HttpRequest*, HttpResponse*));

#endif