#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <fcntl.h>
#include <unistd.h>

#include "config.h"
#include "log.h"

#ifndef WORKER_KEY
#define WORKER_KEY "changeme"
#endif

static int ascii_strcasecmp(const char *a, const char *b) {
    while (*a && *b) {
        int ca = tolower((unsigned char)*a++);
        int cb = tolower((unsigned char)*b++);
        if (ca != cb) return ca - cb;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

/* Enforce that this worker can ONLY talk to Vice Custom hosts
 * (vicecustom.net or *.vicecustom.net). Optional VC_ALLOW_LAN=1
 * compile-time flag enables localhost / RFC1918 LAN for dev tests. */
int config_host_allowed(const char *host) {
    if (!host || !host[0]) return 0;
    size_t len = strlen(host);
    if (len > 253) return 0;

    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)host[i];
        if (!(isalnum(c) || c == '.' || c == '-'))
            return 0;
    }

    if (ascii_strcasecmp(host, "vicecustom.net") == 0)
        return 1;

    static const char suffix[] = ".vicecustom.net";
    size_t slen = sizeof(suffix) - 1;
    if (len > slen && ascii_strcasecmp(host + (len - slen), suffix) == 0) {
        /* Reject leading dot or empty label before ".vicecustom.net" */
        if (host[0] != '.' && host[len - slen - 1] != '.')
            return 1;
    }

#if VC_ALLOW_LAN
    if (ascii_strcasecmp(host, "localhost") == 0 ||
        strcmp(host, "127.0.0.1") == 0 ||
        strncmp(host, "10.", 3) == 0 ||
        strncmp(host, "192.168.", 8) == 0) {
        return 1;
    }
    if (strncmp(host, "172.", 4) == 0) {
        int second = atoi(host + 4);
        if (second >= 16 && second <= 31) return 1;
    }
#endif

    return 0;
}

static int config_create_default(const char *path, worker_config_t *cfg) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        garlic_log("[ViceWorker] Failed to create config at %s\n", path);
        return -1;
    }

    char buf[512];
    int n = snprintf(buf, sizeof(buf),
        "serverHost=%s\n"
        "serverPort=%d\n"
        "workerKey=%s\n"
        "pollInterval=%d\n"
        "httpConcurrentWorkers=1\n",
        cfg->server_host, cfg->server_port, cfg->worker_key, cfg->poll_interval);
    write(fd, buf, n);
    close(fd);

    garlic_log("[ViceWorker] Created default config at %s\n", path);
    return 0;
}

int config_load(const char *path, worker_config_t *cfg) {
    /* Defaults (locked to Vice Custom) */
    snprintf(cfg->server_host, sizeof(cfg->server_host), "%s", VC_DEFAULT_HOST);
    cfg->server_port = VC_DEFAULT_PORT;
    snprintf(cfg->worker_key, sizeof(cfg->worker_key), "%s", WORKER_KEY);
    cfg->poll_interval = 60;
    cfg->connection_mode = 0;  /* http */
    cfg->tcp_port = 42069;
    snprintf(cfg->work_dir, sizeof(cfg->work_dir), "%s", VC_WORK_DIR);
    cfg->kill_port = 8088;
    cfg->concurrent_workers = 4;
    cfg->http_workers = 1;
    cfg->save_workers = 4;

    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        garlic_log("[ViceWorker] Config not found at %s, creating default...\n", path);
        return config_create_default(path, cfg);
    }

    char buf[4096];
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0) return -1;
    buf[n] = 0;

    char *line = buf;
    while (line && *line) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = 0;

        /* Skip comments and blank lines */
        if (line[0] == '#' || line[0] == ';' || line[0] == 0) {
            line = nl ? nl + 1 : NULL;
            continue;
        }

        char *eq = strchr(line, '=');
        if (eq) {
            *eq = 0;
            char *key = line;
            char *val = eq + 1;
            /* Trim leading spaces from value */
            while (*val == ' ' || *val == '\t') val++;
            /* Trim trailing \r */
            char *cr = strchr(val, '\r');
            if (cr) *cr = 0;

            if (strcmp(key, "serverHost") == 0) {
                if (config_host_allowed(val)) {
                    snprintf(cfg->server_host, sizeof(cfg->server_host), "%s", val);
                } else {
                    garlic_log("[ViceWorker] Rejected non-Vice-Custom serverHost '%s'; using %s\n",
                               val, VC_DEFAULT_HOST);
                    snprintf(cfg->server_host, sizeof(cfg->server_host), "%s", VC_DEFAULT_HOST);
                }
            }
            else if (strcmp(key, "serverPort") == 0)
                cfg->server_port = atoi(val);
            else if (strcmp(key, "workerKey") == 0)
                snprintf(cfg->worker_key, sizeof(cfg->worker_key), "%s", val);
            else if (strcmp(key, "pollInterval") == 0)
                cfg->poll_interval = atoi(val);
            else if (strcmp(key, "connectionMode") == 0) {
                if (strcmp(val, "tcp") == 0 || strcmp(val, "1") == 0)
                    cfg->connection_mode = 1;
                else
                    cfg->connection_mode = 0;
            }
            else if (strcmp(key, "tcpPort") == 0)
                cfg->tcp_port = atoi(val);
            else if (strcmp(key, "workDir") == 0)
                snprintf(cfg->work_dir, sizeof(cfg->work_dir), "%s", val);
            else if (strcmp(key, "killPort") == 0)
                cfg->kill_port = atoi(val);
            else if (strcmp(key, "concurrentWorkers") == 0) {
                cfg->concurrent_workers = atoi(val);
                if (cfg->concurrent_workers < 1) cfg->concurrent_workers = 1;
                if (cfg->concurrent_workers > 8) cfg->concurrent_workers = 8;
                cfg->http_workers = cfg->concurrent_workers;
            }
            else if (strcmp(key, "httpConcurrentWorkers") == 0) {
                cfg->http_workers = atoi(val);
                if (cfg->http_workers < 1) cfg->http_workers = 1;
                if (cfg->http_workers > 8) cfg->http_workers = 8;
            }
        }
        line = nl ? nl + 1 : NULL;
    }

    garlic_log("[ViceWorker] Config: host=%s port=%d key=%s poll=%ds protocol=%s\n",
           cfg->server_host, cfg->server_port,
           cfg->worker_key[0] ? "(set)" : "(empty)",
           cfg->poll_interval, VC_PROTOCOL);
    return 0;
}
