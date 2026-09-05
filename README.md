# TCP-UDP Network-service

## Description

This repository is an educational project. It implements a small network protocol stack in C on top of UDP. It is organized into three layers, each demonstrating a different networking concept:

- **Link layer (L2)** – `l2sap.c`/`l2sap.h`: handles packet framing and checksum validation, providing basic error detection over raw UDP datagrams.
- **Transport layer (L4)** – `l4sap.c`/`l4sap.h`: builds a reliable transport protocol on top of the link layer using a stop-and-wait protocol with sequence numbers, acknowledgements, and automatic retransmission on packet loss.
- **Application layer** – `maze.c`/`maze.h` together with `maze-client.c`: a maze-solving application that runs over the transport layer, letting you observe the underlying protocol behavior (framing, retransmission) through a concrete, visual example, the client fetches a maze from the server, solves it, and prints the result as ASCII art.

Each layer has its own dedicated client/server pair, so the layers can be tested independently or together as a full stack. The servers additionally support simulating packet loss, which makes it possible to verify that the transport layer's retransmission logic works correctly under unreliable network conditions.

## Running and testing

### 1. Build the project

```bash
cd precode
mkdir -p build && cd build
cmake ..
make
```

This produces three client executables in `precode/build/`: `datalink-test-client`, `transport-test-client`, and `maze-client`. The prebuilt matching servers are located in `test_servers/`.

### 2. Link layer (L2) – `l2sap.c`

Start the server:
```bash
./test_servers/datalink-test-server [-p <lossprob>] [-s <seed>] [-v <verbose>] <port>
```

Start the client (in a separate terminal):
```bash
./precode/build/datalink-test-client <serverip> <port>
```

Example: `./test_servers/datalink-test-server 5000` and `./precode/build/datalink-test-client 127.0.0.1 5000`.

### 3. Transport layer (L4) – `l4sap.c`

Start the server:
```bash
./test_servers/transport-test-server [-p <lossprob>] [-s <seed>] [-v <verbose>] <port>
```

Start the client:
```bash
./precode/build/transport-test-client <serverip> <port>
```

Example: `./test_servers/transport-test-server 5001` and `./precode/build/transport-test-client 127.0.0.1 5001`.

### 4. Application layer – `maze.c`

Start the server:
```bash
./test_servers/maze-server [-p <lossprob>] [-s <seed>] [-v <verbose>] <port>
```

Start the client:
```bash
./precode/build/maze-client <serverip> <port> <maze-seed>
```

Example: `./test_servers/maze-server 5002` and `./precode/build/maze-client 127.0.0.1 5002 42`.

`<maze-seed>` determines which maze is generated. The client prints the maze and marks the solved path while communicating with the server through the transport and link layers.

### Common server parameters

All three servers accept the same optional flags:

| Flag | Description |
|------|-------------|
| `-p <lossprob>` | Simulated packet loss rate, a value between 0 and 1 |
| `-s <seed>` | Seed for the random number generator |
| `-v <verbose>` | Verbose logging bitmask: combine flags 1 (checksum), 2 (L2), 4 (L4), 8 (maze) |

Use `-p` to test the transport layer's retransmission logic under simulated packet loss.
