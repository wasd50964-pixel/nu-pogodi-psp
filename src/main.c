#include <pspkernel.h>
#include <pspthreadman.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspgu.h>

#include "common.h"
#include "render.h"
#include "game.h"
#include "sound.h"

PSP_MODULE_INFO("NuPogodi", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU);

static volatile int running = 1;

static int exit_callback(int arg1, int arg2, void *common)
{
    (void)arg1;
    (void)arg2;
    (void)common;
    running = 0;
    return 0;
}

static int callback_thread(SceSize args, void *argp)
{
    (void)args;
    (void)argp;

    int cbid = sceKernelCreateCallback("Exit Callback", exit_callback, 0);
    sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
    return 0;
}

static void setup_callbacks(void)
{
    int thid = sceKernelCreateThread("update_thread", callback_thread, 0x11, 0xFA0, 0, 0);
    if (thid >= 0)
        sceKernelStartThread(thid, 0, 0);
}

int main(void)
{
    setup_callbacks();

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    render_init();
    sound_init();
    game_init();

    SceCtrlData pad;
    u32 prev = 0;

    while (running) {
        sceCtrlPeekBufferPositive(&pad, 1);

        u32 pressed = pad.Buttons & ~prev;
        prev = pad.Buttons;

        float ax = ((float)pad.Lx - 128.0f) / 127.0f;
        if (ax > -0.25f && ax < 0.25f)
            ax = 0.0f;

        game_update(pressed, pad.Buttons, ax, 1.0f / 60.0f);

        render_frame_begin();
        game_draw();
        render_frame_end();
    }

    sceGuDisplay(GU_FALSE);
    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
