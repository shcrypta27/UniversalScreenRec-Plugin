#ifndef CAPTURE_ENGINE_H
#define CAPTURE_ENGINE_H

#include <stdint.h>
#include <stddef.h>

typedef enum {
    USR_STATE_IDLE = 0,
    USR_STATE_RECORDING = 1,
    USR_STATE_ERROR = 2
} usr_capture_state_t;

typedef struct {
    uint32_t width;
    uint32_t height;
    uint32_t fps;
    char output_dir[256];
} usr_capture_config_t;

typedef struct {
    usr_capture_state_t state;
    uint32_t frames_captured;
    uint64_t bytes_written;
    char current_file[256];
    char last_error[128];
} usr_capture_status_t;

int usr_capture_init(const usr_capture_config_t *config);
int usr_capture_start(void);
int usr_capture_stop(void);
int usr_capture_push_frame(const void *rgba_buffer, uint32_t width, uint32_t height, uint32_t pitch);
void usr_capture_get_status(usr_capture_status_t *out_status);
void usr_capture_shutdown(void);

#endif
