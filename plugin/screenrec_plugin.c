#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>

#include <orbis/libkernel.h>
#include <orbis/Pad.h>
#include <orbis/SysUtil.h>
#include <orbis/UserService.h>
#include <orbis/VideoOut.h>
#include <GoldHEN.h>
#include <Detour.h>

#include "capture_engine.h"
#include "usr_ipc.h"

static volatile int g_running = 1;
static pthread_t g_input_thread;
static Detour g_flip_detour;
static Detour g_reg_detour;

static void *g_registered_buffers[16];
static uint32_t g_buf_width = 1920;
static uint32_t g_buf_height = 1080;
static uint32_t g_buf_pitch = 1920 * 4;

typedef int (*sceVideoOutRegisterBuffers_t)(int32_t handle, int32_t startIndex, void * const *addresses, int32_t bufferNum, const OrbisVideoOutBufferAttribute *attribute);
typedef int (*sceVideoOutSubmitFlip_t)(int32_t handle, int32_t index, int32_t flipMode, int64_t flipArg);

static void notify_user(const char *msg) {
    OrbisNotificationRequest req;
    memset(&req, 0, sizeof(req));
    req.type = 0;
    req.unk3 = 0;
    req.useIconImageUri = 1;
    req.targetId = -1;
    strncpy(req.message, msg, sizeof(req.message) - 1);
    sceSysUtilSendNotificationRequest(0, &req, sizeof(req));
}

static void toggle_recording(void) {
    usr_capture_status_t st;
    usr_capture_get_status(&st);
    if (st.state == USR_STATE_RECORDING) {
        usr_capture_stop();
        notify_user("UniversalScreenRec: Recording stopped");
    } else {
        if (usr_capture_start() == 0) {
            notify_user("UniversalScreenRec: Recording started");
        } else {
            notify_user("UniversalScreenRec: Failed to start");
        }
    }
}

static int hook_sceVideoOutRegisterBuffers(int32_t handle, int32_t startIndex, void * const *addresses, int32_t bufferNum, const OrbisVideoOutBufferAttribute *attribute) {
    sceVideoOutRegisterBuffers_t orig = (sceVideoOutRegisterBuffers_t)g_reg_detour.StubPtr;
    if (addresses && bufferNum > 0 && startIndex >= 0) {
        for (int32_t i = 0; i < bufferNum && (startIndex + i) < 16; i++) {
            g_registered_buffers[startIndex + i] = addresses[i];
        }
    }
    if (attribute) {
        if (attribute->width > 0 && attribute->width <= 3840) {
            g_buf_width = attribute->width;
            g_buf_pitch = attribute->width * 4;
        }
        if (attribute->height > 0 && attribute->height <= 2160) {
            g_buf_height = attribute->height;
        }
    }
    return orig(handle, startIndex, addresses, bufferNum, attribute);
}

static int hook_sceVideoOutSubmitFlip(int32_t handle, int32_t index, int32_t flipMode, int64_t flipArg) {
    sceVideoOutSubmitFlip_t orig = (sceVideoOutSubmitFlip_t)g_flip_detour.StubPtr;

    usr_capture_status_t st;
    usr_capture_get_status(&st);
    if (st.state == USR_STATE_RECORDING && index >= 0 && index < 16 && g_registered_buffers[index] != NULL) {
        usr_capture_push_frame(g_registered_buffers[index], g_buf_width, g_buf_height, g_buf_pitch);
    }

    return orig(handle, index, flipMode, flipArg);
}

static void *plugin_worker_thread(void *arg) {
    (void)arg;
    scePadInit();

    int user_id = 0;
    if (sceUserServiceGetInitialUser(&user_id) < 0) {
        user_id = 0xFF;
    }

    int handle = scePadOpen(user_id, 0, 0, NULL);
    OrbisPadData pad;
    uint32_t prev_buttons = 0;

    while (g_running) {
        usr_ipc_cmd_t cmd = usr_ipc_poll_command();
        if (cmd == USR_CMD_START) {
            if (usr_capture_start() == 0) notify_user("UniversalScreenRec: Recording started");
        } else if (cmd == USR_CMD_STOP) {
            usr_capture_stop();
            notify_user("UniversalScreenRec: Recording stopped");
        } else if (cmd == USR_CMD_TOGGLE) {
            toggle_recording();
        }

        if (handle < 0) {
            if (sceUserServiceGetInitialUser(&user_id) == 0) {
                handle = scePadOpen(user_id, 0, 0, NULL);
            }
        }

        if (handle >= 0 && scePadReadState(handle, &pad) == 0 && pad.connected) {
            uint32_t combo = ORBIS_PAD_BUTTON_L1 | ORBIS_PAD_BUTTON_R1 | ORBIS_PAD_BUTTON_OPTIONS;
            if ((pad.buttons & combo) == combo && (prev_buttons & combo) != combo) {
                toggle_recording();
            }
            prev_buttons = pad.buttons;
        }
        usleep(20000);
    }

    if (handle >= 0) scePadClose(handle);
    return NULL;
}

int module_start(size_t argc, const void *args) {
    (void)argc;
    (void)args;

    usr_capture_config_t cfg;
    cfg.width = 1920;
    cfg.height = 1080;
    cfg.fps = 30;
    strncpy(cfg.output_dir, "/data/UniversalScreenRec", sizeof(cfg.output_dir) - 1);
    usr_capture_init(&cfg);

    memset(g_registered_buffers, 0, sizeof(g_registered_buffers));
    Detour_Construct(&g_reg_detour, DetourMode_x64);
    Detour_DetourFunction(&g_reg_detour, (uint64_t)sceVideoOutRegisterBuffers, (void *)hook_sceVideoOutRegisterBuffers);

    Detour_Construct(&g_flip_detour, DetourMode_x64);
    Detour_DetourFunction(&g_flip_detour, (uint64_t)sceVideoOutSubmitFlip, (void *)hook_sceVideoOutSubmitFlip);

    pthread_create(&g_input_thread, NULL, plugin_worker_thread, NULL);
    notify_user("UniversalScreenRec Plugin Loaded");
    return 0;
}

int module_stop(size_t argc, const void *args) {
    (void)argc;
    (void)args;
    g_running = 0;
    pthread_join(g_input_thread, NULL);
    Detour_Destroy(&g_flip_detour);
    Detour_Destroy(&g_reg_detour);
    usr_capture_shutdown();
    return 0;
}
