import java.io.*;
import java.net.*;

public class Server {
    private static final int PORT = 5050;
    private static final String IP_ADDRESS = "0.0.0.0";

    public static void main(String[] args) throws IOException {
        new File("storage").mkdirs();
        ServerSocket server = new ServerSocket(PORT, 50, InetAddress.getByName(IP_ADDRESS));
        System.out.println("Uploader server opened on " + IP_ADDRESS + ":" + PORT);

        while (true) {
            Socket socket = server.accept();
            new Thread(() -> handle(socket)).start();
        }
    }

    static void handle(Socket socket) {
        System.out.println("New connection!");
        try (socket) {
            InputStream in = socket.getInputStream();
            byte[] buf = new byte[65536];
            int n = in.read(buf);
            if (n < 0)
                return;

            byte[] first = new byte[n];
            System.arraycopy(buf, 0, first, 0, n);

            int divider = indexOf(first, "-------".getBytes());
            String fileName = new String(first, 10, divider - 10, "UTF-8");

            try (FileOutputStream fos = new FileOutputStream("storage/" + fileName)) {
                fos.write(first, divider + 7, first.length - divider - 7);
                while ((n = in.read(buf)) != -1) {
                    fos.write(buf, 0, n);
                }
            }
        } catch (IOException e) {
            e.printStackTrace();
        }
        System.out.println("Connection ended!");
    }

    static int indexOf(byte[] data, byte[] target) {
        outer: for (int i = 0; i <= data.length - target.length; i++) {
            for (int j = 0; j < target.length; j++) {
                if (data[i + j] != target[j])
                    continue outer;
            }
            return i;
        }
        return -1;
    }
}