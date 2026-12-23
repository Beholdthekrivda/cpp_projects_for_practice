
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/un.h>

#include "protocol.h"

#define INPUT_SIZE 256

static int read_input(const char *prompt,
                      char *buffer,
                      size_t size)
{
    printf("%s", prompt);
    fflush(stdout);

    if (fgets(buffer, size, stdin) == NULL)
        return -1;

    // Удаляем символ новой строки
    buffer[strcspn(buffer, "\n")] = '\0';

    // Проверяем, не обрезан ли ввод
    if (strchr(buffer, '\0') == buffer + size - 1) {
        fprintf(stderr, "Input is too long\n");
        return -1;
    }

    return 0;
}

static int connect_to_firewall(void)
{
    int fd;
    struct sockaddr_un addr;

    fd = socket(AF_UNIX, SOCK_SEQPACKET, 0);

    if (fd < 0) 
    {
        perror("socket");
        return -1;
    }

    memset(&addr, 0, sizeof(addr));

    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, FW_SOCKET_PATH,
            sizeof(addr.sun_path) - 1);

    if (connect(fd, (struct sockaddr *)&addr,
                sizeof(addr)) < 0) {
        perror("connect");
        close(fd);
        return -1;
    }

    return fd;
}

static int send_request(int fd, struct fw_request *request)
{
    struct fw_response response;

    ssize_t sent = send(fd, request, sizeof(*request), 0);

    if (sent != sizeof(*request)) {
        perror("send");
        return -1;
    }

    ssize_t received = recv(fd, &response,
                            sizeof(response), 0);

    if (received < 0) {
        perror("recv");
        return -1;
    }

    if (received != sizeof(response)) {
        fprintf(stderr, "Invalid response from firewall\n");
        return -1;
    }

    printf("\nFirewall: %s\n\n", response.message);

    return response.status;
}

static int add_rule(int fd)
{
    struct fw_request request = {0};

    request.command = FW_CMD_ADD_RULE;

    printf("\n========== Add rule ==========\n");

    if (read_input("Source IP/subnet: ",
                   request.src_ip,
                   sizeof(request.src_ip)) < 0)
        return -1;

    if (read_input("Destination IP/subnet: ",
                   request.dst_ip,
                   sizeof(request.dst_ip)) < 0)
        return -1;

    if (read_input("Source port (* = any): ",
                   request.src_port,
                   sizeof(request.src_port)) < 0)
        return -1;

    if (read_input("Destination port (* = any): ",
                   request.dst_port,
                   sizeof(request.dst_port)) < 0)
        return -1;

    if (read_input("Protocol (UDP/TCP/ANY): ",
                   request.protocol,
                   sizeof(request.protocol)) < 0)
        return -1;

    if (read_input("Action (DROP/ACCEPT): ",
                   request.action,
                   sizeof(request.action)) < 0)
        return -1;

    return send_request(fd, &request);
}

static int delete_rule(int fd)
{
    struct fw_request request = {0};
    char input[INPUT_SIZE];
    char *end;
    long id;

    request.command = FW_CMD_DELETE_RULE;

    if (read_input("Rule ID: ", input, sizeof(input)) < 0)
        return -1;

    errno = 0;
    id = strtol(input, &end, 10);

    if (errno != 0 || end == input || *end != '\0' ||
        id <= 0 || id > 2147483647L) {
        printf("Invalid rule ID\n");
        return -1;
    }

    request.rule_id = (int)id;

    return send_request(fd, &request);
}

static int show_rules(int fd)
{
    struct fw_request request = {0};

    request.command = FW_CMD_LIST_RULES;

    return send_request(fd, &request);
}

static int show_stats(int fd)
{
    struct fw_request request = {0};

    request.command = FW_CMD_STATS;

    return send_request(fd, &request);
}

static void print_menu(void)
{
    printf("========== DPDK Firewall ==========\n");
    printf("1. Add rule\n");
    printf("2. Delete rule\n");
    printf("3. Show rules\n");
    printf("4. Show statistics\n");
    printf("5. Exit\n");
    printf("===================================\n");
}

int main(void)
{
    int fd;
    char input[INPUT_SIZE];
    char *end;
    long choice;

    printf("Connecting to DPDK Firewall...\n");

    fd = connect_to_firewall();

    if (fd < 0) {
        fprintf(stderr,
                "Could not connect to firewall.\n"
                "Is basicfwd running?\n");
        return EXIT_FAILURE;
    }

    printf("Connected successfully!\n\n");

    while (1) {
        print_menu();

        if (read_input("Firewall> ", input,
                       sizeof(input)) < 0)
            break;

        errno = 0;
        choice = strtol(input, &end, 10);

        if (errno != 0 || end == input || *end != '\0') {
            printf("Invalid command\n\n");
            continue;
        }

        switch (choice) {
            case 1:
                add_rule(fd);
                break;

            case 2:
                delete_rule(fd);
                break;

            case 3:
                show_rules(fd);
                break;

            case 4:
                show_stats(fd);
                break;

            case 5:
                printf("Disconnecting...\n");
                close(fd);
                return EXIT_SUCCESS;

            default:
                printf("Unknown command\n");
                break;
        }
    }

    close(fd);
    return EXIT_SUCCESS;
}
