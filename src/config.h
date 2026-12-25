#ifndef CONFIG_H
#define CONFIG_H

#ifndef VC_DEFAULT_HOST
#define VC_DEFAULT_HOST "vicecustom.net"
#endif

#ifndef VC_DEFAULT_PORT
#define VC_DEFAULT_PORT 80
#endif

#ifndef VC_ALLOW_LAN
#define VC_ALLOW_LAN 0
#endif

#define VC_PROTOCOL     "vice-worker-v1"
#define VC_CLIENT_ID    "vice-custom-worker"
#define VC_SERVER_ID    "vice-custom-v1"
#define VC_DATA_DIR     "/data/vice-worker"
#define VC_CONFIG_PATH  "/data/vice-worker/config.ini"
#define VC_WORK_DIR     "/data/vice-worker/work"

typedef struct {
    char server_host[256];
    int  server_port;
    char worker_key[256];
    int  poll_interval;
    int  connection_mode;  /* 0=http (default), 1=tcp */
    int  tcp_port;         /* default 42069 */
    char work_dir[256];
    int  kill_port;
    int  concurrent_workers;
    int  http_workers;
    int  save_workers;
} worker_config_t;

int config_host_allowed(const char *host);
int config_load(const char *path, worker_config_t *cfg);

#endif
