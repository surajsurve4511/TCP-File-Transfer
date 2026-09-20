# 📁 TCP File Transfer — Cross-Platform Client-Server Binary Streaming Suite

> Robust, high-throughput C++ TCP/IP client-server file transmission suite implementing 64-bit network byte-order protocols, guaranteed-delivery chunk buffers, and cross-platform Winsock & POSIX socket abstraction.

---

## 📐 System Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                 Sender Application (`client.cpp`)           │
│  ┌───────────────────────────────────────────────────────┐  │
│  │ 1. Open Target Binary File & Compute 64-Bit File Size │  │
│  │ 2. Pack Header: [Filename Length | Filename | Size]   │  │
│  │ 3. Convert Endianness via `htonll` (Host -> Network)  │  │
│  └───────────────────────────┬───────────────────────────┘  │
└──────────────────────────────┼──────────────────────────────┘
                               │ TCP Socket Handshake (Port 8080)
                               ▼
┌─────────────────────────────────────────────────────────────┐
│                 Streaming Network Protocol                  │
│  ┌───────────────────────────────────────────────────────┐  │
│  │ Frame 1: Header Transmission (Metadata & Byte Count)  │  │
│  │ Frame 2..N: Chunked Binary Payload Stream             │  │
│  │ Guaranteed Receive Loop (`recvAll` Frame Validation)   │  │
│  └───────────────────────────┬───────────────────────────┘  │
└──────────────────────────────┼──────────────────────────────┘
                               │
                               ▼
┌─────────────────────────────────────────────────────────────┐
│                Receiver Application (`server.cpp`)          │
│  ┌───────────────────────────────────────────────────────┐  │
│  │ 1. `bind` & `listen` on `INADDR_ANY:8080`             │  │
│  │ 2. Parse Filename & 64-Bit File Size via `ntohll`     │  │
│  │ 3. Stream Chunks to Disk in Binary Mode (`ios::binary`)│ │
│  │ 4. Verify Total Bytes Received == Stated File Size    │  │
│  └───────────────────────────────────────────────────────┘  │
└─────────────────────────────────────────────────────────────┘
```

---

## ✨ Key Features

- **64-Bit Network Byte Order Protocol**: Custom implementation of `htonll` and `ntohll` ensuring architecture-independent transfer of files greater than 4 GB across little-endian and big-endian systems.
- **Guaranteed Byte Reception (`recvAll`)**: Dedicated accumulator loop that shields against TCP packet fragmentation and partial buffer reads.
- **Binary Integrity Preservation**: Opens streams with `std::ios::binary` and direct memory buffers, guaranteeing bit-for-bit fidelity for images, executables, databases, and archives.
- **Cross-Platform Dual Compiles**: Pre-compiled and ready for deployment on both Linux (POSIX sockets) and Windows (Winsock2).
- **Graceful Error Recovery**: Traps socket creation errors, bind conflicts, dropped connections, and IO disk write failures.

---

## 💻 Tech Stack

| Category | Technology | Description |
|---|---|---|
| **Language** | C++ (C++11 / C++17) | Core systems implementation |
| **Networking APIs** | Windows Sockets 2 (Winsock2) / POSIX | Low-level socket APIs (`socket`, `bind`, `listen`, `accept`) |
| **Libraries** | Standard C++ Library (`<iostream>`, `<fstream>`) | High-speed binary file stream I/O |
| **Compilers** | GCC (`g++`), Clang, MinGW-w64 | Native Linux and Windows compilation |

---

## 📋 Prerequisites & System Requirements

- **Operating System**: Windows 10/11 or Linux (Ubuntu, Debian, Fedora, Arch)
- **Compiler**: `g++` (GCC) with C++11 or higher support
- **Network**: Open TCP port (default: `8080`) between client and server machines

---

## 🚀 Installation & Quickstart

### 1. Compilation on Linux
```bash
# Navigate to directory
cd "/home/suraj/Suraj/MY_OS/FIleTransfer"

# Compile server and client using standard POSIX/Winsock abstraction
g++ -O2 -std=c++11 server.cpp -o server
g++ -O2 -std=c++11 client.cpp -o client
```

### 2. Compilation on Windows (MinGW / MSVC)
```cmd
# MinGW
g++ -O2 -std=c++11 server.cpp -o server.exe -lws2_32
g++ -O2 -std=c++11 client.cpp -o client.exe -lws2_32

# MSVC
cl /EHsc server.cpp ws2_32.lib
cl /EHsc client.cpp ws2_32.lib
```

### 3. Execution Workflow
**Step 1: Start the Server**
```bash
# On receiving machine:
./server
# Output: Server listening on port 8080...
```

**Step 2: Connect and Send File with the Client**
```bash
# On transmitting machine:
./client
# Prompt: Enter target server IP (e.g. 127.0.0.1)
# Prompt: Enter path to file to send
```
The server will assemble the incoming stream and save the file with its original name in the current working directory.

---

## 📂 Directory Structure

```
FIleTransfer/
├── client          # Linux x64 compiled client binary
├── client.cpp      # Client transmission and header serialization source
├── client.exe      # Windows x64 compiled client executable
├── server          # Linux x64 compiled server binary
├── server.cpp      # Server listener and chunk deserialization source
└── server.exe      # Windows x64 compiled server executable
```

---

## 👤 Author & Attribution

- **Author**: Suraj Prakash Surve
- **Project**: TCP File Transfer Utility
- **License**: Open-Source under the [MIT License](LICENSE)
