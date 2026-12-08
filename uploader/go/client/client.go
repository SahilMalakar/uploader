package main

import (
	"fmt"
	"io"
	"net"
	"os"
	"path/filepath"
)

func main() {
	// go run client.go  ./videos/movie.mp4

	// 1. Get the filename
	filePath := os.Args[1] // ./videos/movie.mp4
	fileName := filepath.Base(filePath)

	// 2. get the file stat to determine the file size
	info, err := os.Stat(filePath)
	if err != nil {
		fmt.Fprintln(os.Stderr, err)
		os.Exit(1)
	}
	fileSize := info.Size()

	// 3. Establish a TCP connection to the server
	conn, err := net.Dial("tcp", "13.211.178.244:5050")
	if err != nil {
		fmt.Fprintln(os.Stderr, err)
		os.Exit(1)
	}
	defer conn.Close() // This ensures the TCP connection is closed when main() finishes

	// 4. Send the filename metadata to the server
	conn.Write([]byte("fileName: " + fileName + "-------"))

	fmt.Println()

	// 5. Open the actual file for reading
	file, err := os.Open(filePath)
	if err != nil {
		fmt.Fprintln(os.Stderr, err)
		os.Exit(1)
	}
	defer file.Close()

	// 6. we're allocating a buffer of 64KB to read the file in chunks and send it over the TCP connection
	buf := make([]byte, 65536)
	var bytesUploaded int64
	uploadedPercentage := 0

	// 7. Read the file in chunks and send it over the TCP connection
	for {
		n, err := file.Read(buf)
		if n > 0 {
			conn.Write(buf[:n])
			bytesUploaded += int64(n)
			newPercentage := int(bytesUploaded * 100 / fileSize)

			if newPercentage != uploadedPercentage {
				uploadedPercentage = newPercentage
				fmt.Printf("\033[1A\033[2K\rUploading... %d%%\n", uploadedPercentage)
			}
		}
		if err == io.EOF {
			break
		}
	}

	fmt.Println("The file was successfully uploaded!")
}
