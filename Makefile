PS4_PAYLOAD_SDK ?= $(HOME)/code/ps4/ps4-payload-dev-sdk
PS5_PAYLOAD_SDK ?= /opt/ps5-payload-sdk

WORKER_KEY := $(shell python3 -c "import secrets; print(secrets.token_hex(32))")
WORKER_VERSION ?= v1.8.0-vc
VC_DEFAULT_HOST ?= vicecustom.net
VC_DEFAULT_PORT ?= 80
VC_ALLOW_LAN ?= 0

VC_FLAGS := -DWORKER_KEY=\"$(WORKER_KEY)\" -DWORKER_VERSION=\"$(WORKER_VERSION)\" \
            -DVC_DEFAULT_HOST=\"$(VC_DEFAULT_HOST)\" -DVC_DEFAULT_PORT=$(VC_DEFAULT_PORT) \
            -DVC_ALLOW_LAN=$(VC_ALLOW_LAN)

# Shared sources
SHARED_SRCS := src/config.c src/json.c src/zip.c src/util.c src/log.c src/killswitch.c src/tcp.c

# PS5
PS5_CC      := $(PS5_PAYLOAD_SDK)/bin/prospero-clang
PS5_CFLAGS  := -O2 -Wall -D_BSD_SOURCE -std=gnu11 -Isrc -Isrc/ps5 \
               -I$(PS5_PAYLOAD_SDK)/target/include $(VC_FLAGS)
PS5_LDFLAGS := -L$(PS5_PAYLOAD_SDK)/target/lib
PS5_LIBS    := -lkernel_sys -lkernel -lSceSystemService -lSceUserService -lSceFsInternalForVsh -lSceNet
PS5_SRCS    := src/ps5/main.c src/ps5/http.c src/ps5/worker.c src/ps5/savedata.c \
               src/ps5/chives.c src/ps5/chives_io.c src/ps5/metadata_layout.c src/ps5/pfs_rebuild.c

# PS4
PS4_CC      := $(PS4_PAYLOAD_SDK)/bin/orbis-clang
PS4_CFLAGS  := -O2 -Wall -std=gnu11 -Isrc -Isrc/ps4 \
               -I$(PS4_PAYLOAD_SDK)/target/include $(VC_FLAGS)
PS4_LDFLAGS := -L$(PS4_PAYLOAD_SDK)/target/lib
PS4_LIBS    := -lkernel -lSceSystemService -lSceUserService
PS4_SRCS    := src/ps4/main.c src/ps4/http.c src/ps4/worker.c src/ps4/savedata.c

# Default: build both
all: ps5 ps4

ps5: vice-worker-ps5.elf
ps4: vice-worker-ps4.elf

vice-worker-ps5.elf: $(PS5_SRCS) $(SHARED_SRCS)
	@echo "Worker Key: $(WORKER_KEY)"
	$(PS5_CC) $(PS5_CFLAGS) $(PS5_LDFLAGS) -o $@ $^ $(PS5_LIBS)

vice-worker-ps4.elf: $(PS4_SRCS) $(SHARED_SRCS)
	@echo "Worker Key: $(WORKER_KEY)"
	$(PS4_CC) $(PS4_CFLAGS) $(PS4_LDFLAGS) -o $@ $^ $(PS4_LIBS)

clean:
	rm -f vice-worker-ps5.elf vice-worker-ps4.elf garlic-worker-ps5.elf garlic-worker-ps4.elf

.PHONY: all ps5 ps4 clean
