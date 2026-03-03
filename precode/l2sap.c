#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>

#include "l2sap.h"

/* Compute a simple XOR checksum over the provided bytes.
 * Used to detect corrupted frames in the emulated L2 transport.
 */
static uint8_t compute_checksum( const uint8_t* frame, int len ) {
    uint8_t checksum = 0;
    for (int i = 0; i < len; i++) {
        checksum ^= frame[i]; 
    }
    return checksum;
}


/* Create an L2SAP client object.
 * Allocates and initializes a UDP socket and stores the peer
 * IPv4 address/port for use in subsequent send/receive calls.
 */
L2SAP* l2sap_create( const char* server_ip, int server_port )
{
    if (!server_ip || server_port < 1025 || server_port > 65535) {
        fprintf(stderr, "Ugyldige input verdier, l2_create\n");
        return NULL;
    }

    L2SAP* client = (L2SAP*)calloc(1, sizeof(L2SAP));
    if (client == NULL) {
        fprintf(stderr, "Kunne ikke allokere minne for L2SAP\n");
        return NULL;
    }

    /* Create a UDP socket for communicating with the peer. */
    client->socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (client->socket == -1) { 
        perror("socket descpritor ikke opprettet\n");
        free(client);
        return NULL;
    }

    client->peer_addr.sin_family = AF_INET;
    client->peer_addr.sin_port = htons(server_port);

    /* Convert IP address string to network byte order. */
    if (inet_pton(AF_INET, server_ip, &(client->peer_addr.sin_addr)) <= 0) {
        fprintf(stderr, "Ugyldig IP-adresse %s\n", server_ip);
        close(client->socket);
        free(client);
        return NULL;
    }

    return client;
}

void l2sap_destroy( L2SAP* client)
{
    if (!client) {
        return;
    }
    if (client->socket != -1) close(client->socket);
    
    free(client);
}


/* Send a single L2 frame to the configured peer.
 * Builds an L2 header, copies the payload, computes checksum and
 * performs a single UDP send. Returns number of bytes sent or -1.
 */
int l2sap_sendto( L2SAP* client, const uint8_t* data, int len )
{
    if (!client || (len > L2Payloadsize) || !data) {
        fprintf(stderr, "Ugyldige input verdier, l2_sendto\n");
        return -1;
    }
    uint8_t frame[L2Framesize] = {0};

    struct L2Header* header = (struct L2Header*)frame;
    header->dst_addr = client->peer_addr.sin_addr.s_addr; /* IP address in network byte order */
    header->len = htons(L2Headersize + len); 
    header->checksum = 0; 
    header->mbz = 0; 
   
    memcpy(frame+L2Headersize, data, len);
    
    header->checksum = compute_checksum(frame, L2Headersize + len);

    int sent = sendto(client->socket, frame, L2Headersize + len, 0, (struct sockaddr*) &(client->peer_addr), sizeof(client->peer_addr));
    if (sent == -1) {
        perror("Kunne ikke sende frame\n");
        return -1;
    }

    return sent;
}

int l2sap_recvfrom( L2SAP* client, uint8_t* data, int len )
{
    return l2sap_recvfrom_timeout( client, data, len, NULL );
}


/* Receive an L2 frame with optional timeout.
 * Uses select() to implement the timeout. On receipt the frame is
 * validated (length and checksum), the peer address is recorded,
 * and the payload is copied into the caller buffer. The function
 * returns the full payload length even if the caller buffer was
 * smaller (indicating truncation).
 */
int l2sap_recvfrom_timeout( L2SAP* client, uint8_t* data, int len, struct timeval* timeout )
{
    if (!client || !data || len > L2Framesize) { 
        fprintf(stderr, "Ugyldige input verdier client, l2_timeout\n");
        return -1;  
    }  
    
    fd_set readfds; 
    FD_ZERO(&readfds); 
    FD_SET(client->socket, &readfds); 

    int num_fd = select(client->socket + 1, &readfds, NULL, NULL, timeout); 
    if (num_fd == 0) { //tiden har gått ut
        fprintf(stdout, "Ingen data motatt\n"); 
        return L2_TIMEOUT;  
    }
    if (num_fd < 0) {
        perror("select feilet\n");
        return -1;
    } 

    uint8_t frame[L2Framesize] = {0};
    struct sockaddr_in sender;
   
    socklen_t addr_len = sizeof(sender);
    int rc = recvfrom(client->socket, frame, L2Framesize, 0, (struct sockaddr*) &sender, &addr_len); 
    if (rc < L2Headersize) {
        fprintf(stderr, "Pakken var for liten\n");
        return -1;
    } 

    /* Verify checksum of received frame. */
    struct L2Header* header = (struct L2Header*) frame;
    uint8_t rc_checksum = header->checksum;
    header->checksum = 0;
    uint8_t com_checksum = compute_checksum(frame, rc);
    if (com_checksum != rc_checksum) {
        fprintf(stderr, "Checksum matcher ikke, forventet 0x%02x, beregnet 0x%02x\n",
                rc_checksum, com_checksum);
        return -1;
    }

    /* Update client's peer address to the sender of this frame. */
    client->peer_addr = sender;

    /* Check that the length indicated in the header matches received size. */
    int total_len = ntohs(header->len);
    if (total_len != rc) {
        fprintf(stderr, "Payload lengden indikert av header er ikke lik størrelse på motatt data\n");
        return -1;
    }

    int payload_len = total_len - L2Headersize;
    int copy_len;
    if (payload_len < len) copy_len = payload_len;
    else copy_len = len;

    /* Copy the payload from the frame into the caller's buffer. */
    memcpy(data, frame + L2Headersize, copy_len);
    //data[copy_len] = '\0';
    
    return payload_len;
}
