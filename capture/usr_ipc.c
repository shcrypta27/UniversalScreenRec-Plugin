#include "usr_ipc.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int usr_ipc_init(void) {
    mkdir(USR_IPC_DIR, 0777);
    return 0;
}

int usr_ipc_write_state(const usr_ipc_state_t *state) {
    if (!state) return -1;
    FILE *f = fopen(USR_IPC_STATE_FILE ".tmp", "wb");
    if (!f) return -1;

    usr_ipc_state_t copy = *state;
    copy.magic = USR_IPC_MAGIC;
    size_t written = fwrite(&copy, 1, sizeof(copy), f);
    fclose(f);

    if (written != sizeof(copy)) return -1;
    rename(USR_IPC_STATE_FILE ".tmp", USR_IPC_STATE_FILE);
    return 0;
}

int usr_ipc_read_state(usr_ipc_state_t *state) {
    if (!state) return -1;
    FILE *f = fopen(USR_IPC_STATE_FILE, "rb");
    if (!f) return -1;

    usr_ipc_state_t temp;
    size_t read_bytes = fread(&temp, 1, sizeof(temp), f);
    fclose(f);

    if (read_bytes != sizeof(temp) || temp.magic != USR_IPC_MAGIC) {
        return -1;
    }
    *state = temp;
    return 0;
}

int usr_ipc_send_command(usr_ipc_cmd_t cmd) {
    FILE *f = fopen(USR_IPC_CMD_FILE ".tmp", "wb");
    if (!f) return -1;

    usr_ipc_command_packet_t pkt;
    pkt.magic = USR_IPC_MAGIC;
    pkt.command = (uint32_t)cmd;

    size_t written = fwrite(&pkt, 1, sizeof(pkt), f);
    fclose(f);

    if (written != sizeof(pkt)) return -1;
    rename(USR_IPC_CMD_FILE ".tmp", USR_IPC_CMD_FILE);
    return 0;
}

usr_ipc_cmd_t usr_ipc_poll_command(void) {
    FILE *f = fopen(USR_IPC_CMD_FILE, "rb");
    if (!f) return USR_CMD_NONE;

    usr_ipc_command_packet_t pkt;
    size_t read_bytes = fread(&pkt, 1, sizeof(pkt), f);
    fclose(f);
    unlink(USR_IPC_CMD_FILE);

    if (read_bytes != sizeof(pkt) || pkt.magic != USR_IPC_MAGIC) {
        return USR_CMD_NONE;
    }
    return (usr_ipc_cmd_t)pkt.command;
}
