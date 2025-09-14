// client.c
#include "sham.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <time.h>
#include <sys/select.h>
#include <sys/time.h>
#include <openssl/md5.h>
#include <stdarg.h>

#define BUF_SIZE sizeof(struct sham_packet)
#define TIMEOUT_MS 500

FILE *log_file = NULL;
int logging_active = 0;

void log_event(const char *fmt, ...) {
    if (!logging_active) return;

    struct timeval tv;
    gettimeofday(&tv, NULL);
    char time_buffer[30];
    time_t curtime = tv.tv_sec;
    strftime(time_buffer, sizeof(time_buffer), "%Y-%m-%d %H:%M:%S", localtime(&curtime));

    fprintf(log_file, "[%s.%06ld] [LOG] ", time_buffer, tv.tv_usec);

    va_list args;
    va_start(args, fmt);
    vfprintf(log_file, fmt, args);
    va_end(args);

    fprintf(log_file, "\n");
    fflush(log_file);
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        printf("Usage:\nFile Transfer: %s <server_ip> <port> <input_file> <output_file> [loss_rate]\n", argv[0]);
        printf("Chat: %s <server_ip> <port> --chat [loss_rate]\n", argv[0]);
        return 1;
    }

    char *server_ip = argv[1];
    int port = atoi(argv[2]);
    int chat_mode = 0;
    float loss_rate = 0.0f;
    char input_file[256] = {0};
    char output_file[256] = "received_file";

    if (strcmp(argv[3], "--chat") == 0) {
        chat_mode = 1;
        if (argc >= 5) loss_rate = atof(argv[4]);
    } else {
        strcpy(input_file, argv[3]);
        strcpy(output_file, argv[4]);
        if (argc >= 6) loss_rate = atof(argv[5]);
    }

    if (getenv("RUDP_LOG") && strcmp(getenv("RUDP_LOG"), "1") == 0) {
        logging_active = 1;
        log_file = fopen("client_log.txt", "w");
        if (!log_file) { perror("fopen log file"); exit(1); }
    }

    srand(time(NULL));

    int sockfd;
    struct sockaddr_in servaddr;
    socklen_t len = sizeof(servaddr);
    socklen_t addrlen = sizeof(servaddr);
    struct sham_packet pkt, resp;

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) { perror("socket"); exit(1); }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(port);
    inet_pton(AF_INET, server_ip, &servaddr.sin_addr);

    // ---- HANDSHAKE ------
    memset(&pkt, 0, sizeof(pkt));
    pkt.hdr.seq_num = htonl(rand()%1000);
    pkt.hdr.flags = htons(SHAM_SYN);
    sendto(sockfd, &pkt, sizeof(pkt.hdr), 0, (struct sockaddr *)&servaddr, len);
    log_event("SND SYN SEQ=%u", ntohl(pkt.hdr.seq_num));

    recvfrom(sockfd, &resp, BUF_SIZE, 0, NULL, NULL);
    if (ntohs(resp.hdr.flags) & (SHAM_SYN | SHAM_ACK)) {
        log_event("RCV SYN-ACK SEQ=%u ACK=%u", ntohl(resp.hdr.seq_num), ntohl(resp.hdr.ack_num));
    }

    memset(&pkt, 0, sizeof(pkt));
    pkt.hdr.seq_num = htonl(rand()%1000);
    pkt.hdr.ack_num = resp.hdr.seq_num + 1;
    pkt.hdr.flags = htons(SHAM_ACK);
    sendto(sockfd, &pkt, sizeof(pkt.hdr), 0, (struct sockaddr *)&servaddr, len);
    log_event("SND ACK FOR SYN");

    // ---- MODE HANDLING ----
    if (!chat_mode) {
        // send filename to server
        memset(&pkt, 0, sizeof(pkt));
        pkt.hdr.seq_num = htonl(rand()%1000);
        pkt.hdr.flags = htons(SHAM_META);
        strncpy(pkt.data, output_file, sizeof(pkt.data)-1);
        sendto(sockfd, &pkt, sizeof(pkt.hdr)+strlen(pkt.data), 0, (struct sockaddr *)&servaddr, len);
        log_event("SND META FILENAME=%s", output_file);

        FILE *fp = fopen(input_file, "rb");
        if (!fp) { perror("fopen"); exit(1); }

        uint32_t base_seq = 1;
        uint32_t next_seq = 1;
        uint16_t recv_win = SHAM_WIN * SHAM_MSS;
        char buffer[SHAM_MSS];
        size_t read_bytes;
        while ((read_bytes = fread(buffer, 1, SHAM_MSS, fp)) > 0) {
            memset(&pkt, 0, sizeof(pkt));
            pkt.hdr.seq_num = htonl(next_seq);
            pkt.hdr.flags = htons(SHAM_DATA);
            pkt.hdr.window_size = htons(recv_win);
            memcpy(pkt.data, buffer, read_bytes);

            if (((float)rand()/RAND_MAX) >= loss_rate) {
                sendto(sockfd, &pkt, sizeof(pkt.hdr)+read_bytes, 0, (struct sockaddr *)&servaddr, len);
                log_event("SND DATA SEQ=%u LEN=%zu", next_seq, read_bytes);
            } else {
                log_event("DROP DATA SEQ=%u", next_seq);
            }

            next_seq += read_bytes;
        }
        fclose(fp);

        // send FIN
        memset(&pkt,0,sizeof(pkt));
        pkt.hdr.flags = htons(SHAM_FIN);
        sendto(sockfd, &pkt, sizeof(pkt.hdr), 0, (struct sockaddr *)&servaddr, len);
    } else {
        printf("Client: Chat mode\n");
        fd_set fds;
        char buffer[SHAM_MSS];
        int running = 1;

        while (running) {
            FD_ZERO(&fds);
            FD_SET(0, &fds);      // stdin
            FD_SET(sockfd, &fds); // socket
            int maxfd = sockfd > 0 ? sockfd : 0;
            select(maxfd+1, &fds, NULL, NULL, NULL);

            // input from stdin
            if (FD_ISSET(0, &fds)) {
                fgets(buffer, sizeof(buffer), stdin);
                if (strncmp(buffer, "/quit", 5) == 0) {
                    running = 0;
                    // send FIN to server
                    memset(&pkt, 0, sizeof(pkt));
                    pkt.hdr.flags = htons(SHAM_FIN);
                    sendto(sockfd, &pkt, sizeof(pkt.hdr), 0, (struct sockaddr *)&servaddr, addrlen);
                    break;
                }

                memset(&pkt, 0, sizeof(pkt));
                pkt.hdr.seq_num = htonl(rand()%1000);
                pkt.hdr.flags = htons(SHAM_DATA);
                strncpy(pkt.data, buffer, SHAM_MSS);
                sendto(sockfd, &pkt, sizeof(pkt.hdr)+strlen(pkt.data), 0, (struct sockaddr *)&servaddr, addrlen);
            }

            // input from network
            if (FD_ISSET(sockfd, &fds)) {
                recvfrom(sockfd, &pkt, BUF_SIZE, 0, NULL, NULL);

                if (ntohs(pkt.hdr.flags) & SHAM_DATA) {
                    printf("Peer: %s", pkt.data);
                } else if (ntohs(pkt.hdr.flags) & SHAM_FIN) {
                    // send ACK for FIN
                    memset(&resp, 0, sizeof(resp));
                    resp.hdr.flags = htons(SHAM_ACK);
                    sendto(sockfd, &resp, sizeof(resp.hdr), 0, (struct sockaddr *)&servaddr, addrlen);

                    // send FIN if client hasn't sent FIN yet
                    if (running) {
                        memset(&resp, 0, sizeof(resp));
                        resp.hdr.flags = htons(SHAM_FIN);
                        sendto(sockfd, &resp, sizeof(resp.hdr), 0, (struct sockaddr *)&servaddr, addrlen);
                    }

                    running = 0;
                    break;
                }
            }
        }
        printf("Client: Chat terminated.\n");
        exit(0);
    }

    if (logging_active && log_file) fclose(log_file);
    close(sockfd);
    return 0;
}
