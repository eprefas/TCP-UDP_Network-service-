# TCP-UDP Network-service

This repository is an educational testbed for experimenting with simple network protocols. It demonstrates a minimal link layer (L2) and a basic stop-and-wait 
transport layer (L4) built on top of UDP. The project is intended to help understand how framing, checksums, and reliable data transfer can be implemented from scratch.

The code includes logic for packet framing and checksum validation, as well as a small reliable transport protocol using two sequence numbers and retransmissions. 
To make the behavior easier to observe, the repository also contains several small test programs: server binaries that simulate simple services, and client programs 
that communicate with them using the custom protocol. One of the examples is a maze application that visualizes the protocol in action.

Build and run instructions are included in the project. The typical workflow is to build the code using CMake in precode/build, start one of the test servers 
(for example ./test_servers/maze-server 5002), and then run the corresponding client (./precode/build/maze-client 127.0.0.1 5002 <seed>). Running the maze example 
allows you to observe packet framing, retransmission behavior, and application-level output such as the ASCII maze and solver markings.

