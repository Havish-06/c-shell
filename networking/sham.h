#ifndef SHAM_H
#define SHAM_H

#include <stdint.h>

#define SHAM_MSS 1024        // Max payload per packet
#define SHAM_WIN 10          // Sliding window size (packets)
#define SHAM_TIMEOUT_MS 500  // Retransmission timeout in ms

struct sham_header {
    uint32_t seq_num;      // Sequence number (byte offset; first byte = 1)
    uint32_t ack_num;      // Acknowledgment number (next expected byte)
    uint16_t flags;        // Control flags
    uint16_t window_size;  // Flow control (bytes receiver can accept)
};

#define SHAM_SYN  0x1
#define SHAM_ACK  0x2
#define SHAM_FIN  0x4
#define SHAM_DATA 0x8
#define SHAM_META 0x10  // new flag to indicate meta info (like output filename)

struct sham_packet {
    struct sham_header hdr;
    char data[SHAM_MSS];
};

typedef struct sham_packet sham_packet_t;
typedef struct sham_header sham_header_t;

#endif // SHAM_H
