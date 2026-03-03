#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

#include "l4sap.h"
#include "l2sap.h"


/* Create and initialize an L4 endpoint that communicates with the
 * given server address. This sets up sequence counters and creates
 * the underlying L2SAP instance used for frame transport.
 */
L4SAP* l4sap_create( const char* server_ip, int server_port )
{
    if (!server_ip || server_port < 1025 || server_port > 65535) {
        fprintf(stderr, "Ugyldige input verdier\n");
        return NULL;
    }
    
    struct L4SAP* client = calloc(1, sizeof(struct L4SAP));
    if (client == NULL) {
        fprintf(stderr, "Kunne ikke allokere minne for L4SAP\n");
        return NULL;
    }
    client->expected_seq = 0;
    client->last_seq = 0;
    
    /* Create the L2 layer used to actually send/receive frames. */
    client->l2sap = l2sap_create(server_ip, server_port);
    if (client->l2sap == NULL) {
        fprintf(stderr, "Dannelse av L2 lag feilet\n");
        return NULL;
    }

    return client;
}


/* Send data reliably to the peer using a stop-and-wait protocol.
 * This function blocks until the data is acknowledged or retries
 * are exhausted. Returns the number of bytes sent or a negative
 * L4 error code on failure.
 */
int l4sap_send( L4SAP* l4, const uint8_t* data, int len )
{
    if (!l4 || !data) {
        fprintf(stderr, "Ugyldige input verdier, l4_send\n");
        return -1;
    }
    if (len > L4Payloadsize) { 
        len = L4Payloadsize;
    }

    uint8_t packet[L4Framesize] = {0};
    L4Header* header = (L4Header*)packet;
    header->type = L4_DATA;         
    header->seqno = l4->last_seq; 
    header->ackno = 0;          
    header->mbz = 0;   

    size_t max_copy = len;
    size_t dlen = strnlen((char*)data, len);
    if (dlen + 1 <= (size_t)len) {
        /* If the provided data contains a NUL within len bytes,
         * include the terminating NUL when copying. This preserves
         * string semantics for textual payloads while allowing binary
         * payloads when no NUL is present. */
        max_copy = dlen + 1;
    }

    memcpy(packet + L4Headersize, data, max_copy);                    

    /* Attempt to send and wait for a corresponding ACK. The loop
     * implements a simple retransmit strategy: send, wait up to 1s
     * for a reply, and retry up to 4 times on timeout or invalid reply.
     */
    int attempts = 0;
    int ack_received = 0;
    while (attempts < 4 && !ack_received) {

        int sent = l2sap_sendto(l4->l2sap, packet, L4Headersize + max_copy);
        if (sent == -1) {
            perror("Kunne ikke sende packet via l2sap_sendto\n");
            return -1;
        }        

        uint8_t recv_packet[L4Framesize] = {0};
        struct timeval timeout = {.tv_sec = 1, .tv_usec = 0};
        int recv_rc = l2sap_recvfrom_timeout(l4->l2sap, recv_packet, L4Framesize, &timeout);
        if (recv_rc == -1) {
            /* I/O error while waiting for reply; count as an attempt. */
            attempts++;
            continue;
        }

        if (recv_rc == L2_TIMEOUT) {
            /* No response within timeout; retransmit. */
            attempts++;
            continue;
        }

        L4Header* ack_header = (L4Header*)recv_packet;
        /* Expected ACK contains the toggled sequence number. */
        uint8_t expected_ack = header->seqno ^ 1;
        if (ack_header->type == L4_RESET) {
            return L4_QUIT;
        }
        if (ack_header->type != L4_ACK) { 
            continue;
        }

        /* Accept ACK only if ackno matches the expected toggled seq. */
        if (ack_header->ackno == expected_ack) {
            ack_received = 1;
        } else {
            attempts++;
        }
    }

    if (!ack_received) {
        fprintf(stderr, "Ingen gyldig ACK mottatt etter %d forsøk\n", attempts);
        return L4_SEND_FAILED;
    }

    /* Advance the last_seq bit so the next packet uses the alternate
     * sequence number (stop-and-wait with seq numbers 0 and 1). */
    l4->last_seq ^= 1;
    return len;
}


/* Receive a data payload from the peer.
 * This function blocks until a new DATA packet with the expected
 * sequence number arrives. It sends an ACK for every DATA packet
 * it processes. Returns number of bytes copied or an L4 error code.
 */
int l4sap_recv( L4SAP* l4, uint8_t* data, int len )
{
    if (!l4 || !data) {
        fprintf(stderr, "Ugyldige input verdier, l4_recv\n");
        return -1;
    }
    uint8_t packet[L4Framesize] = {0};
    L4Header* header;
    
    while (1) {
        /* Wait for frames with a short timeout so the receiver can
         * periodically check for control conditions. */
        struct timeval timeout = {.tv_sec = 1, .tv_usec = 0};
        int rc = l2sap_recvfrom_timeout(l4->l2sap, packet, L4Framesize, &timeout);
        if (rc == -1) {
            return rc;
        }
        if (rc == L2_TIMEOUT) {
            continue;     
        }   

        header = (L4Header*)packet;
        if (header->type == L4_RESET) {
            return L4_QUIT;
        }

        if (header->type != L4_DATA) {
            continue;
        }

        uint8_t seqno = header->seqno;
        uint8_t ack_packet[L4Framesize] = {0};
        L4Header* ack_header = (L4Header*)ack_packet;
        ack_header->type = L4_ACK;
        ack_header->seqno = 0;
        /* Construct ACK indicating the next expected sequence number
         * (seq^1). ACK is sent immediately for every DATA frame to
         * support the stop-and-wait semantics of the peer. */
        ack_header->ackno = seqno ^ 1;
        ack_header->mbz = 0;

        l2sap_sendto(l4->l2sap, ack_packet, L4Headersize);

        /* If this is the packet we expected, deliver its payload to
         * the caller. Retransmissions (duplicate seq) are acknowledged
         * above but not returned — we keep waiting for a new DATA. */
        if (seqno == l4->expected_seq) {
            int copy_len;
            int payload_len = rc - L4Headersize;
            if (payload_len < len) copy_len = payload_len;
            else copy_len = len - 1;

            memcpy(data, packet + L4Headersize, copy_len);
            data[copy_len] = '\0';
            
            /* Advance expected sequence for next receive. */
            l4->expected_seq ^= 1;
            return copy_len;
        }
    }
}

/* Send an L4_RESET control packet to the peer. Used during teardown. */
static int send_reset_packet( L4SAP* l4) {
    if (!l4 || !l4->l2sap) {
        fprintf(stderr, "Ugyldig input verdier l4_send_packet_reset\n");
        return -1;
    }

    uint8_t packet[L4Framesize] = {0};    

    L4Header* header = (L4Header*)packet;
    header->type = L4_RESET;
    header->seqno = 0;   
    header->ackno = 0;
    header->mbz = 0;
    
    int sent = l2sap_sendto(l4->l2sap, packet, L4Headersize);
    if (sent == -1) {
        perror("Kunne ikke sende l4-reset-pakken\n");
    }
    
    return sent;
}

void l4sap_destroy( L4SAP* l4) 
{
    if (!l4) {
        return;
    }
    /* Send a few RESET packets to ensure peer notices shutdown. */
    for (int i = 0; i < 4; i++) {
        send_reset_packet(l4);
        usleep(10000);
    }

    if (l4->l2sap) {
        l2sap_destroy(l4->l2sap);
    }
    free(l4);
}





