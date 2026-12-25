#ifndef USR_IPC_H
#define USR_IPC_H

#include <stdint.h>

#define USR_IPC_DIR        "/data/UniversalScreenRec"
#define USR_IPC_STATE_FILE "/data/UniversalScreenRec/ipc_state.bin"
#define USR_IPC_CMD_FILE   "/data/UniversalScreenRec/ipc_cmd.bin"
#define USR_IPC_MAGIC      0x55535249 /* 'USRI' */

typedef enum {
    USR_CMD_NONE = 0,
    USR_CMD_START = 1,
    USR_CMD_STOP = 2,
    USR_CMD_TOGGLE = 3
} usr_ipc_cmd_t;

typedef struct {
    uint32_t magic;
    uint32_t is_recording;
    uint32_t frames_captured;
    uint64_t bytes_written;
    char current_file[256];
} usr_ipc_state_t;

typedef struct {
    uint32_t magic;
    uint32_t command;
} usr_ipc_command_packet_t;

int usr_ipc_init(void);
int usr_ipc_write_state(const usr_ipc_state_t *state);
int usr_ipc_read_state(usr_ipc_state_t *state);
int usr_ipc_send_command(usr_ipc_cmd_t cmd);
usr_ipc_cmd_t usr_ipc_poll_command(void);

#endif
