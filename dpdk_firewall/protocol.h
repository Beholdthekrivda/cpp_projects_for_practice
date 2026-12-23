
#ifndef FIREWALL_PROTOCOL_H
#define FIREWALL_PROTOCOL_H

#define FW_SOCKET_PATH "/tmp/dpdk-firewall.sock"

#define FW_MAX_IP_LEN  32
#define FW_MAX_PROTO_LEN 8

enum fw_command 
{
    FW_CMD_ADD_RULE = 1,
    FW_CMD_DELETE_RULE,
    FW_CMD_LIST_RULES,
    FW_CMD_STATS,
    FW_CMD_SHUTDOWN
};

struct fw_request 
{
    int command;
    int rule_id;

    char src_ip[FW_MAX_IP_LEN];
    char dst_ip[FW_MAX_IP_LEN];

    char src_port[8];
    char dst_port[8];

    char protocol[FW_MAX_PROTO_LEN];
    char action[8];
};

struct fw_response 
{
    int status;
    char message[512];
};

#endif
