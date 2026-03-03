#ifndef L4SAP_H
#define L4SAP_H

#include <sys/socket.h>
#include <netinet/in.h>

#include "l2sap.h"

#define L4Framesize   (int)L2Payloadsize
#define L4Headersize  (int)(sizeof(L4Header))
#define L4Payloadsize (int)(L4Framesize-L4Headersize)

/* The 3 types of packet that exist in this L4 layer. */
#define L4_RESET    0x1 << 0
#define L4_DATA     0x1 << 1
#define L4_ACK      0x1 << 2

/* Special error codes that L5 expects with exactly these
 * values.
 */
#define L4_TIMEOUT          0
#define L4_QUIT             -100

#define L4_SEND_FAILED      -101
#define L4_ACK_RECEIVED     -102

#define L4_DATA_RECEIVED    -103
#define L4_NODATA_RECEIVED  -104


/* Simple L4 stop-and-wait layer.
 * Provides a minimal reliable datagram service using only
 * two sequence numbers (0 and 1). The implementation assumes
 * a single client-server pair and treats unexpected sources as undefined.
 */

/*
/* Packet header used for L4 frames. */
typedef struct L4Header L4Header;
struct L4Header
{
    uint8_t type;
    uint8_t seqno;
    uint8_t ackno;
    uint8_t mbz;
};

/*
 * You can add any number of data structures that are convenient for you.
 */

/* L4 entity data structure. */
typedef struct L4SAP L4SAP;

/*
/* Management data for an L4 endpoint. Typically contains the L2SAP
 * instance and sequence tracking state. */
struct L4SAP
{
    L2SAP* l2sap;
    uint8_t expected_seq;
    uint8_t last_seq; 
};


/* Create an L4 client connected to server_ip:server_port. Returns NULL on error. */
L4SAP* l4sap_create( const char* server_ip, int server_port );

/* Send data reliably to the peer. Blocks until ACK or error.
 * Returns number of bytes sent or a negative L4 error code.
 */
int l4sap_send( L4SAP* l4, const uint8_t* data, int len );

/* Receive data from the peer. Blocks until a DATA packet with the
 * expected sequence number is received and copied into the buffer.
 * Returns number of bytes copied or a negative L4 error code.
 */
int l4sap_recv( L4SAP* l4, uint8_t* data, int len );

/* Tear down the L4 entity: send RESETs to peer, destroy L2 and free memory. */
void l4sap_destroy( L4SAP* l4 );

#endif

