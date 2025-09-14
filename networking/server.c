// server.c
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
    if (argc < 2) {
        printf("Usage:\nFile Transfer: %s <port> [loss_rate]\n", argv[0]);
        printf("Chat: %s <port> --chat [loss_rate]\n", argv[0]);
        return 1;
    }

    int port = atoi(argv[1]);
    int chat_mode = 0;
    float loss_rate = 0.0f;
    char output_file[256] = "received_file";  // default

    if (argc >= 3) {
        if (strcmp(argv[2], "--chat") == 0) {
            chat_mode = 1;
            if (argc >= 4) loss_rate = atof(argv[3]);
        } else {
            loss_rate = atof(argv[2]);
        }
    }

    if (getenv("RUDP_LOG") && strcmp(getenv("RUDP_LOG"), "1") == 0) {
        logging_active = 1;
        log_file = fopen("server_log.txt", "w");
        if (!log_file) { perror("fopen log file"); exit(1); }
    }

    srand(time(NULL));

    int sockfd;
    struct sockaddr_in servaddr, cliaddr;
    socklen_t len = sizeof(cliaddr);
    struct sham_packet pkt, resp;

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) { perror("socket"); exit(1); }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port = htons(port);

    if (bind(sockfd, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
        perror("bind"); exit(1);
    }

    printf("Server: Listening on port %d (chat=%d, loss=%.2f)...\n", port, chat_mode, loss_rate);

    // ---- HANDSHAKE -----
    recvfrom(sockfd, &pkt, BUF_SIZE, 0, (struct sockaddr *)&cliaddr, &len);
    if (ntohs(pkt.hdr.flags) & SHAM_SYN) {
        printf("Server: Received SYN\n");
        log_event("RCV SYN SEQ=%u", ntohl(pkt.hdr.seq_num));
    }

    memset(&resp, 0, sizeof(resp));
    resp.hdr.seq_num = htonl(rand() % 1000);
    resp.hdr.ack_num = htonl(ntohl(pkt.hdr.seq_num) + 1);
    resp.hdr.flags = htons(SHAM_SYN | SHAM_ACK);
    resp.hdr.window_size = htons(SHAM_WIN * SHAM_MSS);
    sendto(sockfd, &resp, sizeof(resp.hdr), 0, (struct sockaddr *)&cliaddr, len);
    printf("Server: Sent SYN+ACK\n");
    log_event("SND SYN-ACK SEQ=%u ACK=%u", ntohl(resp.hdr.seq_num), ntohl(resp.hdr.ack_num));

    recvfrom(sockfd, &pkt, BUF_SIZE, 0, (struct sockaddr *)&cliaddr, &len);
    if (ntohs(pkt.hdr.flags) & SHAM_ACK) {
        printf("Server: Received ACK\nConnection established.\n");
        log_event("RCV ACK FOR SYN");
    }

    // ---- File Meta (if not chat) ------
    if (!chat_mode) {
        recvfrom(sockfd, &pkt, BUF_SIZE, 0, (struct sockaddr *)&cliaddr, &len);
        if (ntohs(pkt.hdr.flags) & SHAM_META) {
            strncpy(output_file, pkt.data, sizeof(output_file)-1);
            output_file[sizeof(output_file)-1] = '\0';
            printf("Server: Will save received file as '%s'\n", output_file);
        }
    }

    // ----- MODE HANDLING -----
    if (chat_mode) {
    printf("Server: Chat mode\n");
    fd_set fds;
    char buffer[SHAM_MSS];
    uint16_t recv_win = SHAM_WIN * SHAM_MSS;
    int running = 1;

    while (running) {
        FD_ZERO(&fds);
        FD_SET(0, &fds);        // stdin
        FD_SET(sockfd, &fds);   // network socket
        int maxfd = sockfd > 0 ? sockfd : 0;
        select(maxfd+1, &fds, NULL, NULL, NULL);

        // input from stdin
        if (FD_ISSET(0, &fds)) {
            fgets(buffer, sizeof(buffer), stdin);
            if (strncmp(buffer, "/quit", 5) == 0) {
                running = 0;
                // send FIN to client
                memset(&pkt, 0, sizeof(pkt));
                pkt.hdr.flags = htons(SHAM_FIN);
                sendto(sockfd, &pkt, sizeof(pkt.hdr), 0, (struct sockaddr *)&cliaddr, len);
                break;
            }

            memset(&pkt, 0, sizeof(pkt));
            pkt.hdr.seq_num = htonl(rand()%1000);
            pkt.hdr.flags = htons(SHAM_DATA);
            pkt.hdr.window_size = htons(recv_win);
            strncpy(pkt.data, buffer, SHAM_MSS);

            if (((float)rand()/RAND_MAX) >= loss_rate) // simulate loss
                sendto(sockfd, &pkt, sizeof(pkt.hdr)+strlen(pkt.data), 0, (struct sockaddr *)&cliaddr, len);
        }

        // input from network
        if (FD_ISSET(sockfd, &fds)) {
            ssize_t rlen = recvfrom(sockfd, &pkt, BUF_SIZE, 0, NULL, NULL);

            if (ntohs(pkt.hdr.flags) & SHAM_DATA) {
                printf("Peer: %s", pkt.data);
            } else if (ntohs(pkt.hdr.flags) & SHAM_FIN) {
                // send ACK for FIN
                memset(&resp, 0, sizeof(resp));
                resp.hdr.flags = htons(SHAM_ACK);
                sendto(sockfd, &resp, sizeof(resp.hdr), 0, (struct sockaddr *)&cliaddr, len);

                // send FIN if server hasn't sent FIN yet
                if (running) {
                    memset(&resp, 0, sizeof(resp));
                    resp.hdr.flags = htons(SHAM_FIN);
                    sendto(sockfd, &resp, sizeof(resp.hdr), 0, (struct sockaddr *)&cliaddr, len);
                }

                running = 0;
                break;
            }
        }
    }
    printf("Server: Chat terminated.\n");
    return 0;
}
 else { // File transfer mode
        FILE *fp = fopen(output_file, "wb");
        if (!fp) { perror("fopen"); exit(1); }

        uint32_t expected_seq = 1;
        uint16_t recv_win = SHAM_WIN * SHAM_MSS;

        while (1) {
            ssize_t recv_len = recvfrom(sockfd, &pkt, BUF_SIZE, 0, (struct sockaddr *)&cliaddr, &len);
            if (((float)rand()/RAND_MAX) < loss_rate) {
                log_event("DROP DATA SEQ=%u", ntohl(pkt.hdr.seq_num));
                continue;
            }

            if (ntohs(pkt.hdr.flags) & SHAM_DATA) {
                uint32_t seq = ntohl(pkt.hdr.seq_num);
                size_t datalen = recv_len - sizeof(pkt.hdr);

                log_event("RCV DATA SEQ=%u LEN=%zu", seq, datalen);

                if (seq == expected_seq) {
                    fwrite(pkt.data, 1, datalen, fp);
                    expected_seq += datalen;
                    recv_win -= datalen;
                }

                // send cumulative ACK
                memset(&resp,0,sizeof(resp));
                resp.hdr.ack_num = htonl(expected_seq);
                resp.hdr.flags = htons(SHAM_ACK);
                resp.hdr.window_size = htons(recv_win);
                sendto(sockfd, &resp, sizeof(resp.hdr), 0, (struct sockaddr *)&cliaddr, len);
                log_event("SND ACK=%u WIN=%u", expected_seq, recv_win);

            } else if (ntohs(pkt.hdr.flags) & SHAM_FIN) break;
        }

        fclose(fp);
        printf("Server: File received.\n");

        // Compute MD5
        unsigned char c[MD5_DIGEST_LENGTH];
        FILE *inFile = fopen(output_file, "rb");
        MD5_CTX mdContext;
        MD5_Init(&mdContext);
        unsigned char data[1024];
        int bytes;
        while ((bytes = fread(data, 1, 1024, inFile)) != 0)
            MD5_Update(&mdContext, data, bytes);
        MD5_Final(c, &mdContext);
        fclose(inFile);

        printf("MD5: ");
        for(int i=0;i<MD5_DIGEST_LENGTH;i++) printf("%02x",c[i]);
        printf("\n");
    }

    // ---- TERMINATION ------
    memset(&resp,0,sizeof(resp));
    resp.hdr.flags = htons(SHAM_ACK);
    sendto(sockfd,&resp,sizeof(resp.hdr),0,(struct sockaddr *)&cliaddr,len);
    memset(&resp,0,sizeof(resp));
    resp.hdr.flags = htons(SHAM_FIN);
    sendto(sockfd,&resp,sizeof(resp.hdr),0,(struct sockaddr *)&cliaddr,len);
    recvfrom(sockfd,&pkt,BUF_SIZE,0,NULL,NULL);
    if (ntohs(pkt.hdr.flags) & SHAM_ACK) printf("Server: Connection closed.\n");

    if (logging_active && log_file) fclose(log_file);
    close(sockfd);
    return 0;
}
