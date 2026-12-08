package main

import (
	"bufio"
	"bytes"
	"fmt"
	"io"
	"net"
	"os"
	"path/filepath"
	"strings"
)

const (
	address   = "0.0.0.0:5050"
	delimiter = "-------"
	maxHeader = 4096
)

func handleConnection(conn net.Conn) {
	defer conn.Close()

	fmt.Println("New connection from:", conn.RemoteAddr())

	reader := bufio.NewReader(conn)

	// 1. Read filename metadata until the delimiter is found.
	var header []byte

	for {
		b, err := reader.ReadByte()
		if err != nil {
			fmt.Println("Error reading metadata:", err)
			return
		}

		header = append(header, b)

		if len(header) > maxHeader {
			fmt.Println("Metadata header too large")
			return
		}

		if bytes.HasSuffix(header, []byte(delimiter)) {
			break
		}
	}

	// 2. Extract and validate the filename.
	header = header[:len(header)-len(delimiter)]

	fileName := strings.TrimPrefix(string(header), "fileName: ")
	fileName = filepath.Base(fileName)

	if fileName == "." || fileName == "" {
		fmt.Println("Invalid filename")
		return
	}

	// 3. Create the storage directory if it doesn't exist.
	if err := os.MkdirAll("storage", 0755); err != nil {
		fmt.Println("Error creating storage directory:", err)
		return
	}

	// 4. Create the destination file.
	filePath := filepath.Join("storage", fileName)

	file, err := os.Create(filePath)
	if err != nil {
		fmt.Println("Error creating file:", err)
		return
	}
	defer file.Close()

	// 5. Copy the remaining TCP stream directly into the file.
	bytesReceived, err := io.Copy(file, reader)
	if err != nil {
		fmt.Println("Error receiving file:", err)
		return
	}

	fmt.Printf("Upload completed: %s (%d bytes)\n", fileName, bytesReceived)
}

func main() {
	listener, err := net.Listen("tcp", address)
	if err != nil {
		panic(err)
	}
	defer listener.Close()

	fmt.Println("Uploader server opened on", listener.Addr())

	for {
		conn, err := listener.Accept()
		if err != nil {
			fmt.Println("Error accepting connection:", err)
			continue
		}

		go handleConnection(conn)
	}
}
