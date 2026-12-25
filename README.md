# Vice Custom Worker

PS4 and PS5 save processing worker exclusively for [Vice Custom](https://vicecustom.net). Handles `ppr_derive`, `decrypt`, `encrypt`, `resign`, and `reregion` operations on jailbroken consoles.

## Vice Custom Exclusivity

This worker is locked to Vice Custom and will **refuse** to communicate with GarlicSaves or any third-party server:

- **Host allowlist:** Only `vicecustom.net` and `*.vicecustom.net` are permitted (enforced both in `config.c` and at socket connect time in `http_tcp_connect`). Any other `serverHost` in `config.ini` is rejected.
- **Exclusive protocol (`vice-worker-v1`):**
  - HTTP mode uses `/api/vc-worker/*` with `X-VC-Client: vice-custom-worker`, `X-VC-Protocol: vice-worker-v1`, and `X-VC-Worker-Key`, and requires `X-VC-Server: vice-custom-v1` in every server response.
  - TCP mode sends `"protocol":"vice-worker-v1","app":"vice-custom"` in `auth` and requires `"protocol":"vice-worker-v1","server":"vice-custom"` in `auth_ok`.

## Setup

1. Build or download the worker ELF for your console:
   - `vice-worker-ps5.elf` for PS5
   - `vice-worker-ps4.elf` for PS4
2. Create `/data/vice-worker/config.ini` on your console (a default config is created on first launch):

```ini
serverHost=vicecustom.net
serverPort=80
workerKey=PASTE_YOUR_VICE_CUSTOM_WORKER_KEY_HERE
pollInterval=5
httpConcurrentWorkers=1
```

3. Add the same worker key to `VC_WORKER_KEYS` in your server's `website/includes/garlic_secret.php`.
4. Send the ELF to your jailbroken console via `elfldr` (port `9021`):

```bash
cat vice-worker-ps5.elf | nc -w 2 <CONSOLE_IP> 9021
```

## Logs

Live log stream on TCP port **9089**:

```bash
nc <CONSOLE_IP> 9089
```

Also written to `/data/vice-worker/log.txt`.

## Credits

- Based on `garlic-worker` by [@earthonion](https://github.com/earthonion)
- [@c0w-ar](https://github.com/c0w-ar) for reverse engineering the PS5 save process
- [@hzhreal](https://github.com/hzhreal) for making HTOS
- [@Team-Alua](https://github.com/Team-Alua) for cecie.nim
