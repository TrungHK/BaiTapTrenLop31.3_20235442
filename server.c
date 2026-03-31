#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <ctype.h>

#define PORT 12345
#define MAX_CLIENTS 100
#define BUFFER_SIZE 1024

typedef struct {
    int fd;
    int step;
    char name[100];
    char mssv[50];
} Client;

Client clients[MAX_CLIENTS];

void set_nonblocking(int sock) {
    fcntl(sock, F_SETFL, O_NONBLOCK);
}

void init_clients() {
    for (int i = 0; i < MAX_CLIENTS; i++)
        clients[i].fd = -1;
}

int add_client(int fd) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].fd == -1) {
            clients[i].fd = fd;
            clients[i].step = 0;
            return i;
        }
    }
    return -1;
}

void remove_client(int i) {
    close(clients[i].fd);
    clients[i].fd = -1;
}


void to_lower(char *s) {
    for (int i = 0; s[i]; i++)
        s[i] = tolower(s[i]);
}


void remove_vietnamese(char *s) {
    for (int i = 0; s[i]; i++) {
        if ((unsigned char)s[i] == 0xC4 && (unsigned char)s[i+1] == 0x90) { // Đ
            s[i] = 'D'; memmove(&s[i+1], &s[i+2], strlen(&s[i+2]) + 1);
        }
        if ((unsigned char)s[i] == 0xC4 && (unsigned char)s[i+1] == 0x91) { // đ
            s[i] = 'd'; memmove(&s[i+1], &s[i+2], strlen(&s[i+2]) + 1);
        }
    }
}


void generate_email(char *name, char *mssv, char *email) {
    char temp[200];
    strcpy(temp, name);

    remove_vietnamese(temp);

    char *words[20];
    int count = 0;

    char *token = strtok(temp, " ");
    while (token != NULL) {
        words[count++] = token;
        token = strtok(NULL, " ");
    }

    if (count == 0) return;

    
    char last[50];
    strcpy(last, words[count - 1]);
    to_lower(last);

    
    char initials[10] = "";
    for (int i = 0; i < count - 1; i++) {
        char c = tolower(words[i][0]);
        strncat(initials, &c, 1);
    }

   
    char mssv_part[50];
    if (strlen(mssv) > 2)
        strcpy(mssv_part, mssv + 2);
    else
        strcpy(mssv_part, mssv);

    sprintf(email, "%s.%s%s@sis.hust.edu.vn", last, initials, mssv_part);
}



int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    fd_set readfds;

    init_clients();

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    set_nonblocking(server_fd);

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr*)&address, sizeof(address));
    listen(server_fd, 10);

    printf("Server running at port %d\n", PORT);

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(server_fd, &readfds);

        int max_sd = server_fd;

        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (clients[i].fd > 0) {
                FD_SET(clients[i].fd, &readfds);
                if (clients[i].fd > max_sd)
                    max_sd = clients[i].fd;
            }
        }

        select(max_sd + 1, &readfds, NULL, NULL, NULL);

        
        if (FD_ISSET(server_fd, &readfds)) {
            new_socket = accept(server_fd, (struct sockaddr*)&address, (socklen_t*)&addrlen);
            set_nonblocking(new_socket);

            int idx = add_client(new_socket);
            if (idx >= 0) {
                send(new_socket, "Nhap ho ten: ", 15, 0);
            }
        }

        
        for (int i = 0; i < MAX_CLIENTS; i++) {
            int sd = clients[i].fd;

            if (sd > 0 && FD_ISSET(sd, &readfds)) {
                char buffer[BUFFER_SIZE] = {0};
                int valread = recv(sd, buffer, BUFFER_SIZE, 0);

                if (valread <= 0) {
                    remove_client(i);
                    continue;
                }

                buffer[strcspn(buffer, "\r\n")] = 0;

                if (clients[i].step == 0) {
                    strcpy(clients[i].name, buffer);
                    clients[i].step = 1;
                    send(sd, "Nhap MSSV: ", 12, 0);
                } else {
                    strcpy(clients[i].mssv, buffer);

                    char email[200];
                    generate_email(clients[i].name, clients[i].mssv, email);

                    char response[300];
                    sprintf(response, "Email cua ban la: %s\n", email);

                    send(sd, response, strlen(response), 0);

                    remove_client(i);
                }
            }
        }
    }

    return 0;
}