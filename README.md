# First Deployment Lab

A hands-on deployment project for learning how to transfer files from a Windows development machine to an Ubuntu AWS EC2 instance, run services on Linux, deploy a C-based web application, and observe server resources and network activity.

This repository currently contains:

- A **Go TCP file uploader**, with a local client and an EC2-hosted server.
- **Harbourfront Digital**, a C-based HTTP server that serves a static frontend built with HTML, CSS and JavaScript.
- Additional TCP uploader implementations in C++, Java, Node.js and Python for future experiments.

> **Project status:** The Go uploader has been tested end-to-end: the server runs on EC2 and the client runs locally on Windows/Git Bash. The local Go client was also used to upload `harbourfront-digital.zip` to EC2. The ZIP was extracted on EC2, and the Harbourfront Digital C server was compiled and launched with `./do.sh run`, serving the static frontend. The other language uploader implementations are present in the repository but are not documented here as completed deployments.

> **Security warning:** This is a learning environment, not a production deployment. During this exercise, inbound access to the EC2 instance was left broadly open to all source IP addresses rather than restricted to trusted clients. Do not use that configuration in production. See [EC2 security group configuration](#ec2-security-group-configuration) before exposing any service.

## Contents

- [Repository structure](#repository-structure)
- [Lab environment](#lab-environment)
- [Deployment architecture](#deployment-architecture)
- [1. Connect to EC2 with SSH](#1-connect-to-ec2-with-ssh)
- [2. Prepare the Ubuntu server](#2-prepare-the-ubuntu-server)
- [3. Deploy and run the Go TCP uploader](#3-deploy-and-run-the-go-tcp-uploader)
- [4. Upload the Harbourfront Digital ZIP](#4-upload-the-harbourfront-digital-zip)
- [5. Deploy Harbourfront Digital](#5-deploy-harbourfront-digital)
- [6. Verify uploaded file integrity](#6-verify-uploaded-file-integrity)
- [7. Monitor EC2 resources and network activity](#7-monitor-ec2-resources-and-network-activity)
- [8. Other uploader implementations](#8-other-uploader-implementations)
- [Security and production-hardening notes](#security-and-production-hardening-notes)
- [Troubleshooting](#troubleshooting)
- [Learning outcomes](#learning-outcomes)

## Repository structure

```text
first-deployment/
├── harbourfront-digital/          # C-based HTTP server and static frontend
│   ├── public/                    # index.html, styles.css, main.js
│   ├── server/                    # app.c, http.c, http.h
│   └── do.sh                      # Build/run helper
├── uploader/
│   ├── cpp/
│   │   ├── client/
│   │   └── server/
│   ├── go/
│   │   ├── client/
│   │   │   └── client.go
│   │   └── server/
│   │       └── server.go
│   ├── java/
│   │   ├── client/
│   │   └── server/
│   ├── nodejs/
│   │   ├── client/
│   │   └── server/
│   └── python/
│       ├── client/
│       └── server/
├── bashrc.sh                      # Bash configuration used during the lab
├── commands.sh                    # Command reference / helper script
├── do.sh                          # Project-level helper script
├── harbourfront-digital.zip       # Archive uploaded to EC2 for deployment
└── README.md
```

The uploader implementations are organized into separate client and server programs. The Go implementation is the one tested in this deployment. Runtime requirements and helper commands for the other language variants may differ.

## Lab environment

| Component | Configuration used in the lab |
|---|---|
| Local machine | Windows with Git Bash; Ubuntu on WSL used for SSH key handling |
| Cloud provider | AWS EC2 |
| EC2 operating system | Ubuntu 24.04 LTS |
| EC2 architecture | ARM64 (`aarch64`) |
| SSH account | `ubuntu` |
| EC2 network interface | `ens5` |
| Go uploader port | TCP `5050` |
| Go uploader destination | EC2 public IPv4 address `13.211.178.244:5050` |
| Harbourfront application | C HTTP server serving static HTML, CSS and JavaScript files |

The EC2 public IP and public DNS name can change when an instance is stopped and started unless an Elastic IP is assigned. The address above records the one used during this lab; confirm the current address in the EC2 console before connecting.

## Deployment architecture

```text
                    LOCAL WINDOWS MACHINE
                  (Git Bash / Go TCP client)
                              |
                              | TCP :5050
                              | EC2 public IPv4
                              v
                    AWS EC2 - UBUNTU 24.04
                    Go TCP upload server
                              |
                              | writes uploaded bytes
                              v
                    Uploaded ZIP on EC2
                              |
                              | unzip
                              v
                    harbourfront-digital/
                              |
                              | ./do.sh run
                              v
                   C HTTP server (c-server)
                              |
                              | serves static assets
                              v
                 public/index.html, styles.css,
                         main.js
```

The Go uploader and Harbourfront HTTP server are separate processes with separate responsibilities. The Go server accepts the file transfer. The C server handles HTTP requests and serves the frontend assets from the Harbourfront application's `public/` directory.

## 1. Connect to EC2 with SSH

Keep the private SSH key on your local machine. Do not commit `test.pem` to Git or copy it into a public location.

In Ubuntu on WSL, the key used in this lab was stored at `~/.ssh/test.pem`. Restrict its permissions:

```bash
chmod 400 ~/.ssh/test.pem
```

Connect using the instance's public DNS name:

```bash
ssh -i ~/.ssh/test.pem ubuntu@ec2-13-211-178-244.ap-southeast-2.compute.amazonaws.com
```

Alternatively, connect using the current public IPv4 address:

```bash
ssh -i ~/.ssh/test.pem ubuntu@13.211.178.244
```

Use the current public DNS name or address shown in the EC2 console if it has changed.

## 2. Prepare the Ubuntu server

Update Ubuntu and install the tools used for compiling, extracting and monitoring applications:

```bash
sudo apt update
sudo apt install -y build-essential curl vim unzip sysstat iotop nload ifstat
```

`build-essential` provides GCC and related build tools for Harbourfront Digital. `unzip` extracts the application archive. The monitoring utilities are optional but useful during deployment tests.

Confirm the architecture and network interface:

```bash
uname -m
ip -br address
```

The instance used in this lab reported `aarch64`; its primary network interface was `ens5` with private IP `172.31.44.2`.

### Install Go (ARM64)

The Go uploader server requires Go. The ARM64 archive used in this lab was installed as follows:

```bash
curl -fLO https://go.dev/dl/go1.27.4.linux-arm64.tar.gz
sudo tar -C /usr/local -xzf go1.27.4.linux-arm64.tar.gz
```

Add Go to `PATH` once:

```bash
echo 'export PATH="/usr/local/go/bin:$HOME/go/bin:$PATH"' >> ~/.bashrc
source ~/.bashrc
go version
```

If installing another release, select the archive matching the EC2 architecture from the [official Go downloads page](https://go.dev/dl/). Avoid appending duplicate Go `PATH` entries to `.bashrc`.

## 3. Deploy and run the Go TCP uploader

The Go uploader has a client and a server:

```text
uploader/go/
├── client/client.go     # Runs locally on Windows
└── server/server.go     # Runs on EC2
```

### Start the Go server on EC2

The server used in the lab was deployed to EC2 and listened on TCP port `5050`. Run it from the directory containing `server.go` (the server's `storage/` directory is relative to its working directory):

```bash
cd ~/uploader
mkdir -p storage
go run server.go
```

The listener should be bound to `0.0.0.0:5050` so it can accept connections arriving at the instance's network interface. Keep this process running while uploading files.

> `0.0.0.0` is the server's bind address, not the address the client should dial. The local client connects to the EC2 instance's public IP address.

### Run the Go client locally on Windows

Open Git Bash on the Windows machine. From the repository root, enter the client directory:

```bash
cd /d/scaling1To100M/first-deployment/uploader/go/client
```

Upload a file by passing its local path as the first argument. For example, upload the Harbourfront ZIP:

```bash
go run client.go /d/scaling1To100M/first-deployment/harbourfront-digital.zip
```

Or upload the test image stored in the Go uploader directory:

```bash
go run client.go ../1399535.jpg
```

The client used in this lab was configured with the EC2 destination `13.211.178.244:5050`. Update the hardcoded address in `client.go` if the instance's public IP changes.

### Confirm the upload on EC2

The Go server writes files into a `storage/` directory relative to its working directory. Check that location on EC2:

```bash
ls -lh ~/uploader/storage/
```

Confirm the exact location from the server's working directory if you launched it from a different directory. During the Harbourfront deployment exercise, the uploaded archive was available at `~/harbourfront-digital.zip` for extraction.

## 4. Upload the Harbourfront Digital ZIP

The Harbourfront application archive was transferred from the local Windows machine using the same Go client. No separate file-transfer utility was used for this upload.

On the local Windows machine, from Git Bash:

```bash
cd /d/scaling1To100M/first-deployment/uploader/go/client
go run client.go /d/scaling1To100M/first-deployment/harbourfront-digital.zip
```

After the transfer, the archive was present in the EC2 user's home directory as `~/harbourfront-digital.zip`. Verify that it exists before extracting it:

```bash
ls -lh ~/harbourfront-digital.zip
```

## 5. Deploy Harbourfront Digital

Harbourfront Digital is a small C-based HTTP server with a static frontend. The frontend files are plain HTML, CSS and JavaScript, located in `public/`. The C server source is in `server/`.

On EC2, extract the ZIP into the home directory and enter the application directory:

```bash
cd ~
unzip -o harbourfront-digital.zip
cd ~/harbourfront-digital
```

The archive should produce this application layout:

```text
harbourfront-digital/
├── do.sh
├── public/
│   ├── index.html
│   ├── main.js
│   └── styles.css
└── server/
    ├── app.c
    ├── http.c
    └── http.h
```

The deployment helper script compiles the C source files into the `c-server` executable and runs it. Its build command is equivalent to:

```bash
gcc ./server/app.c ./server/http.c -o c-server
```

Make the script executable and start the server:

```bash
chmod +x do.sh
./do.sh run
```

The `run` command in `do.sh` compiles the C files and launches `./c-server`. The running C server serves the static frontend assets from `public/`.

You can also run the script through Bash without changing its executable permission:

```bash
bash do.sh run
```

Keep the process running in the foreground while testing. Use `Ctrl+C` to stop it. Check `server/app.c` or the server's startup output to confirm the HTTP listen address and port; the HTTP port is defined by the C application and should not be assumed to be the Go uploader's TCP port `5050`.

To access the web application from a browser, use the EC2 public IPv4 address and the HTTP port configured by the C server, for example `http://<EC2-PUBLIC-IP>:<HTTP-PORT>`. This will only work if the server is listening on a reachable interface and the corresponding inbound port is allowed by the EC2 security group.

## 6. Verify uploaded file integrity

A client message saying that an upload completed is not, by itself, proof that the destination file is identical to the source. Compare SHA-256 checksums on both machines.

On Windows Git Bash, calculate the hash of the original ZIP:

```bash
sha256sum /d/scaling1To100M/first-deployment/harbourfront-digital.zip
```

On EC2, calculate the hash of the uploaded ZIP (adjust the path if its location differs):

```bash
sha256sum ~/harbourfront-digital.zip
```

The two hexadecimal hashes must match exactly. Matching SHA-256 hashes provide strong evidence that the files are byte-for-byte identical.

For other uploaded files, substitute the relevant filename. For example:

```bash
sha256sum 1399535.jpg
```

## 7. Monitor EC2 resources and network activity

Useful commands during an upload or application test:

| What to inspect | Command | Description |
|---|---|---|
| RAM | `free -h` | Total, used, free and available memory |
| Disk capacity | `df -h` | Filesystem usage and free space |
| Directory size | `du -sh <directory>` | Disk space used by a directory |
| CPU activity | `mpstat 1` | CPU statistics refreshed every second |
| Processes | `top` | Live process and resource view |
| Listening ports | `sudo ss -lntp` | TCP listeners and associated processes |
| Network throughput | `ifstat -i ens5 1` | Incoming and outgoing interface rates |
| Network graph | `nload -u H -U H ens5` | Live bandwidth graph for `ens5` |
| Network interfaces | `ip -br address` | Compact interface and IP overview |
| File size | `ls -lh <file>` | Human-readable file size |

`free -h` reports RAM, not EBS capacity. Use `df -h` to inspect the mounted filesystem backed by EBS. In this lab, the root filesystem appeared as approximately 29 GB, with roughly 26 GB available at the time of inspection.

### Optional Speedtest CLI

Ubuntu's `speedtest-cli` package can be installed with:

```bash
sudo apt update
sudo apt install -y speedtest-cli
speedtest-cli --version
speedtest-cli
```

This is the community-maintained Python `speedtest-cli` package, not Ookla's official Speedtest CLI.

### Useful Bash aliases

The `.bashrc` configuration used in the lab includes aliases for resource and network monitoring. Add these to `~/.bashrc` if the corresponding packages are installed and the network interface is `ens5`:

```bash
alias cpu-usage='mpstat 1'
alias memory-usage='free -h'
alias disk-free='df -h'
alias net-usage='ifstat -i ens5 1'
alias net-usage-graph='nload -u H -U H ens5'
alias folder-size='du -sh'
```

Reload the configuration after editing:

```bash
source ~/.bashrc
```

Inspect an alias if it is not behaving as expected:

```bash
type net-usage
alias | grep net-usage
```

## 8. Other uploader implementations

The repository also includes C++ (`cpp`), Java (`java`), Node.js (`nodejs`) and Python (`python`) uploader folders. Each contains separate client and server source files, plus `do.sh` helper scripts.

These implementations are included for future comparison and practice. Their end-to-end deployment status has not been established in this lab documentation. Before running one, inspect its helper script and source code to confirm dependencies, run commands, destination address, port and storage path. Do not assume the Go implementation's settings apply to the other languages.

## EC2 security group configuration

An EC2 instance is associated with a security group, which acts as a virtual firewall. In this learning exercise, inbound access was left broadly open to all source IP addresses instead of being restricted to a known client IP. This made connectivity testing easier, but it is **not a safe production configuration**.

For production, change the inbound rules to follow least privilege:

| Purpose | Protocol | Port | Appropriate source |
|---|---|---:|---|
| SSH administration | TCP | 22 | Your trusted public IP `/32`, VPN or bastion host only |
| Go file uploader | TCP | 5050 | Only trusted client IP ranges or a private network; do not expose publicly without authentication and transport security |
| Harbourfront web application | TCP | The HTTP port configured in `server/app.c` | Public internet only if the site is intended to be public; preferably expose HTTPS through a reverse proxy |
| HTTPS (recommended for public web access) | TCP | 443 | `0.0.0.0/0` and `::/0` only when the application is intentionally public and properly secured |

Production checklist:

- Remove broad inbound rules such as **All traffic from `0.0.0.0/0`** or **All traffic from `::/0`**. If such rules are present, they can expose every service listening on the instance to the internet.
- Do not expose SSH (`22`) to the whole internet. Restrict it to trusted IP addresses or use a VPN/bastion/managed access method.
- Open only the specific application ports that are required. Restrict the Go uploader port to trusted clients or move the transfer service to a private network.
- Remember that binding a server to `0.0.0.0` makes it listen on all local IPv4 interfaces; the security group determines which external traffic is allowed through the EC2 network boundary.
- Use TLS for data sent over the public internet. Plain TCP on port `5050` is not encrypted automatically.
- Review both IPv4 and IPv6 inbound rules. A restrictive IPv4 rule does not help if an equivalent unrestricted IPv6 rule remains.

The security group settings used for this learning run should be treated as temporary. Before any production deployment, inspect the actual inbound rules in the EC2 console and replace broad access with the least-privilege rules above.

## Security and production-hardening notes

This repository is a deployment and networking exercise. Before accepting real users or untrusted public uploads, address at least the following:

- **Transport security:** The Go uploader connection is plain TCP. SSH access to EC2 does not automatically encrypt a separate connection to port `5050`. Use TLS or an SSH tunnel for protected transfers.
- **Access control:** The example uploader does not provide user authentication. Add authentication and authorization, and restrict access at the security-group level.
- **Protocol framing:** TCP is a byte stream and does not preserve application message boundaries. The Go server reads the filename metadata through its delimiter before streaming the remaining bytes. A length-prefixed, versioned protocol is more robust.
- **Input validation:** Validate filenames and paths, reject path traversal, and define allowed file types where appropriate.
- **Resource limits:** Add maximum file sizes, upload timeouts, concurrency limits, disk-space checks and rate limits.
- **File safety:** Avoid overwriting existing files unintentionally. Consider writing to a temporary file and renaming it only after the upload completes.
- **Acknowledgements:** Add a server response after the file is fully written and closed. The client should wait for and validate that acknowledgement rather than relying only on local write success.
- **Operational management:** For a long-running service, use `systemd` or another process manager, configure logs and restart policies, and monitor disk usage.
- **Secrets:** Never commit `test.pem`, private keys, passwords, tokens or other credentials. Rotate any credential that has been exposed.

## Troubleshooting

### `Permission denied` when running `do.sh`

```bash
chmod +x do.sh
./do.sh run
```

Or run it with Bash:

```bash
bash do.sh run
```

### `go: command not found`

Check that Go is installed and its binary directory is on `PATH`:

```bash
/usr/local/go/bin/go version
source ~/.bashrc
go version
```

### Client cannot connect to EC2 on port 5050

1. Confirm the Go server is running and listening on `0.0.0.0:5050`.
2. On EC2, check the listener with `sudo ss -lntp | grep 5050`.
3. Check that the security group allows inbound TCP `5050` from the client machine's current public IP (or an appropriately restricted network range).
4. Confirm the client uses the instance's current public IP, not its private IP (`172.31.44.2`) or `0.0.0.0`.
5. Confirm the instance has a public IPv4 address and a route that permits the intended traffic.

### Harbourfront page cannot be reached

1. Confirm `./do.sh run` completed compilation and that `c-server` is running.
2. Check the HTTP listen port in `server/app.c` or the server's startup output.
3. Confirm the C server is listening on a reachable interface, not only `127.0.0.1`.
4. Confirm the EC2 security group allows inbound traffic on the configured HTTP port.
5. Use the EC2 public IPv4 address and the correct HTTP port in the browser.

### Uploaded file is not in the expected directory

The Go server writes to `storage/` relative to its current working directory. Check where the server was launched and inspect that directory's `storage/` folder. For the Harbourfront deployment, confirm that `~/harbourfront-digital.zip` exists before extracting it.

### SHA-256 values differ

Confirm that you are comparing the same original and destination file, that the upload finished, and that the destination file size is correct. A mismatched checksum means the transfer should not be treated as successful.

---

## Learning outcomes

By working through this repository, you practise:

- SSH key-based access to a cloud virtual machine.
- Linux package installation, permissions, shell configuration and process execution.
- Deploying a Go TCP server to EC2 and running its client locally on Windows.
- Uploading application archives from a local machine to a cloud server.
- Extracting an uploaded ZIP and deploying a compiled C application on Ubuntu.
- Serving a static frontend built with HTML, CSS and JavaScript from a C HTTP server.
- Comparing source and uploaded files with SHA-256.
- Understanding the difference between RAM and persistent EBS-backed storage.
- Observing CPU, memory, disk and network utilisation during transfers and application execution.
- Configuring EC2 security groups and understanding why unrestricted inbound access must not be used in production.
