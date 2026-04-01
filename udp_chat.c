#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <fcntl.h>

#define BUFFER_SIZE 1024

void set_nonblocking(int sock) {
    fcntl(sock, F_SETFL, O_NONBLOCK);
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        printf("Usage: %s port_s ip_d port_d\n", argv[0]);
        return 1;
    }

    int port_s = atoi(argv[1]);
    char *ip_d = argv[2];
    int port_d = atoi(argv[3]);

    int sock;
    struct sockaddr_in local_addr, dest_addr;
    fd_set readfds;

    char buffer[BUFFER_SIZE];

    // tạo socket UDP
    sock = socket(AF_INET, SOCK_DGRAM, 0);

    // cấu hình địa chỉ local
    local_addr.sin_family = AF_INET;
    local_addr.sin_addr.s_addr = INADDR_ANY;
    local_addr.sin_port = htons(port_s);

    bind(sock, (struct sockaddr*)&local_addr, sizeof(local_addr));

    // cấu hình địa chỉ đích
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(port_d);
    inet_pton(AF_INET, ip_d, &dest_addr.sin_addr);

    set_nonblocking(sock);
    set_nonblocking(STDIN_FILENO);

    printf("UDP chat started on port %d\n", port_s);
    printf("Sending to %s:%d\n", ip_d, port_d);

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(sock, &readfds);
        FD_SET(STDIN_FILENO, &readfds);

        int max_fd = sock > STDIN_FILENO ? sock : STDIN_FILENO;

        select(max_fd + 1, &readfds, NULL, NULL, NULL);

        // nhận dữ liệu từ socket
        if (FD_ISSET(sock, &readfds)) {
            struct sockaddr_in sender;
            socklen_t sender_len = sizeof(sender);

            int len = recvfrom(sock, buffer, BUFFER_SIZE - 1, 0,
                               (struct sockaddr*)&sender, &sender_len);

            if (len > 0) {
                buffer[len] = '\0';
                printf("\n[Received]: %s\n", buffer);
            }
        }

        // gửi dữ liệu từ bàn phím
        if (FD_ISSET(STDIN_FILENO, &readfds)) {
            if (fgets(buffer, BUFFER_SIZE, stdin) != NULL) {
                sendto(sock, buffer, strlen(buffer), 0,
                       (struct sockaddr*)&dest_addr, sizeof(dest_addr));
            }
        }
    }

    close(sock);
    return 0;
}