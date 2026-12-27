CC      ?= gcc
CFLAGS  ?= -O3 -ffast-math -Wall -Wextra -std=c11
LDFLAGS ?= -lX11 -lXext -lm -lpthread -ldl
SRC      = native/gazedesk_engine.c
HDRS     = native/gazedesk_studio.h native/gazedesk_ui.h native/gazedesk_forge.h \
           native/gazedesk_collections.h native/gazedesk_filepicker.h \
           native/gazedesk_platform.h native/gazedesk_audio.h \
           native/gazedesk_assets.h native/gazedesk_font.h native/gazedesk_embedded.h
BIN      = native/gazedesk-engine

.PHONY: all assets run benchmark asan windows releases install clean

all: $(BIN)

$(BIN): $(SRC) $(HDRS)
	$(CC) $(CFLAGS) $(SRC) -o $(BIN) $(LDFLAGS)

assets:
	python3 native/generate_assets.py

run: $(BIN)
	./$(BIN)

benchmark: $(BIN)
	./$(BIN) --benchmark

asan: $(SRC) $(HDRS)
	$(CC) -g -O1 -fsanitize=address,undefined -Wall -Wextra -std=c11 $(SRC) -o $(BIN)-asan $(LDFLAGS)

windows:
	zig rc /fo /tmp/gazedesk_win.res -- native/gazedesk_win.rc
	mkdir -p dist
	zig cc -target x86_64-windows-gnu -O3 -ffast-math -Wall -Wextra -Wl,--subsystem,windows \
		$(SRC) /tmp/gazedesk_win.res -o dist/GazeDesk.exe \
		-ld3d11 -ldxgi -lwinhttp -lole32 -luser32 -lgdi32 -lcomdlg32 -lshell32 -ladvapi32 -lm
	rm -f /tmp/gazedesk_win.res

releases:
	bash scripts/build-releases.sh

install:
	bash scripts/install-linux.sh

clean:
	rm -f $(BIN) $(BIN)-asan native/gazedesk-engine.exe
