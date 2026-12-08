import java.io.*;
import java.net.*;
import java.nio.file.*;

public class Client {
  public static void main(String[] args) throws Exception {
    String filePath = args[0];
    String fileName = Paths.get(filePath).getFileName().toString();
    long fileSize = Files.size(Paths.get(filePath));

    try (Socket socket = new Socket("0.0.0.0", 5050);
        OutputStream out = socket.getOutputStream();
        FileInputStream fis = new FileInputStream(filePath)) {

      out.write(("fileName: " + fileName + "-------").getBytes());

      System.out.println();

      byte[] buffer = new byte[65536];
      int bytesRead;
      long bytesUploaded = 0;
      int uploadedPercentage = 0;

      while ((bytesRead = fis.read(buffer)) != -1) {
        out.write(buffer, 0, bytesRead);
        bytesUploaded += bytesRead;
        int newPercentage = (int) ((bytesUploaded * 100) / fileSize);

        if (newPercentage != uploadedPercentage) {
          uploadedPercentage = newPercentage;
          System.out.print("\033[1A\033[2K\rUploading... " + uploadedPercentage + "%\n");
        }
      }

      System.out.println("The file was successfully uploaded!");
    }
  }
}
