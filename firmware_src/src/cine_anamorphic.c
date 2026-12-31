/*
 * cine_anamorphic.c — Hardware Rear LCD Anamorphic Desqueeze (1.33x / 1.5x / 1.6x)
 *
 * Monitor-only (Rear LCD VPH 16:9 bar chooser @ av-cam.bin 0x63a8fd84 via /proc/cine_venc A0..A3):
 *   - 0% effect on recorded MP4/RAW files or HDMI output.
 *   - Sony's own RTOS VPH driver computes the exact vertical scaler ratio (in_h << 12) / out_h
 *     and commits on VSYNC (0% tearing), triggered cleanly by our in-Movie view reload!
 */
#include "cine_state.h"

static void ana_send_cmd(char c1) {
    int fd = (int)cine_sc3(5 /* __NR_open */, (long)"/proc/cine_venc", 1 /* O_WRONLY */, 0);
    if (fd >= 0) {
        char buf[2] = { 'A', c1 };
        (void)cine_sc3(4 /* __NR_write */, fd, (long)buf, 2);
        (void)cine_sc3(6 /* __NR_close */, fd, 0, 0);
    }
}

void cine_ana_set_mode(struct cine_app *app, int mode) {
    if (mode < 0 || mode > 3) mode = 0;
    int changed = (app->ana_mode != mode);
    app->ana_mode = mode;
    app->ana_paused = 0;
    ana_send_cmd((char)('0' + mode));
    /* Trigger our clean 0.4s Still->Movie reload on menu close so RTOS VPH applies new bars immediately */
    if (changed && !app->tel_is_rec) {
        app->cine_422_reload_pending = 1u;
    }
}

void cine_ana_tick(struct cine_app *app) {
    (void)app;
}
