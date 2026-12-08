#!/bin/bash

BINARY_NAME="client"
CMD=$1

# If no command is given, show usage
if [ -z "$CMD" ]; then
  echo "Usage: $0 [-build]"
  exit 1
fi

if [ "$CMD" == "build" ]; then
  g++ -std=c++17 client.cpp -o $BINARY_NAME 
  # gcc ./server/app.c ./server/http.c -o $BINARY_NAME
  echo "Build complete. Now you can run the server with: ./$BINARY_NAME <path-to-file>"
fi


# if [ "$CMD" == "run" ]; then
#   # g++ -std=c++17 -pthread server.cpp -o server && ./server
#   g++ -std=c++17 client.cpp -o $BINARY_NAME && ./$BINARY_NAME
# fi