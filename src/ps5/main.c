/*
 * Vice Custom Worker - PS5 save processing worker exclusively for Vice Custom
 * Polls Vice Custom server for jobs (decrypt, encrypt, resign, reregion, ppr_derive)
 * and processes them using PS5 PFS operations.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <stdarg.h>

#include "config.h"
#include "worker.h"
#include "savedata.h"
#include "zip.h"
#include "util.h"

/* ── SDK imports ───────────────────────────────────────────────── */
int sceUserServiceInitialize(void *);

typedef struct { char unused[45]; char message[3075]; } notify_request_t;
int sceKernelSendNotificationRequest(int, notify_request_t *, size_t, int);

#include <ps5/kernel.h>
#include "log.h"
#include "killswitch.h"

/* ── Notification ──────────────────────────────────────────────── */
static void notify(const char *fmt, ...) {
    notify_request_t req;
    memset(&req, 0, sizeof(req));
    va_list a;
    va_start(a, fmt);
    vsnprintf(req.message, sizeof(req.message), fmt, a);
    va_end(a);
    sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
    garlic_log("[Garlic] %s\n", req.message);
}

/* ── Main ──────────────────────────────────────────────────────── */
int main(void) {
    /* Name this payload */
    syscall(SYS_thr_set_name, -1, "vice-worker.elf");

    /* Initialize PS5 services */
    sceUserServiceInitialize(0);
    kernel_set_ucred_authid(getpid(), 0x4800000000000010ULL);
    signal(SIGPIPE, SIG_IGN);

    /* Initialize subsystems */
    savedata_init();
    zip_init_crc();

    /* Create work directories */
    mkdir(VC_DATA_DIR, 0777);
    mkdir(VC_WORK_DIR, 0777);
    mkdir("/data/save_files", 0777);

    /* Initialize file logging */
    log_init();

    /* Load config */
    worker_config_t cfg;
    config_load(VC_CONFIG_PATH, &cfg);

    /* Start kill switch listener */
    killswitch_start(cfg.kill_port);

    /* Start worker loop (never returns) */
    if (cfg.connection_mode == 1) {
        notify("Vice Custom Worker started (TCP %s:%d)", cfg.server_host, cfg.tcp_port);
        log_stream_start(9089);
        worker_loop_tcp(&cfg);
    } else {
        notify("Vice Custom Worker started (%s:%d, HTTP x%d)", cfg.server_host, cfg.server_port, cfg.http_workers);
        log_stream_start(9089);
        worker_loop(&cfg);
    }

    return 0;
}
