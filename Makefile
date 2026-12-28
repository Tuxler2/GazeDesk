CC      ?= gcc
CFLAGS  ?= -O3 -ffast-math -Wall -Wextra -std=c11
LDFLAGS ?= -lX11 -lXext -lm -lpthread -ldl
SRC      = native/glimdesk_engine.c
HDRS     = native/glimdesk_studio.h native/glimdesk_ui.h native/glimdesk_forge.h \
           native/glimdesk_collections.h native/glimdesk_filepicker.h \
           native/glimdesk_platform.h native/glimdesk_audio.h \
           native/glimdesk_assets.h native/glimdesk_font.h native/glimdesk_embedded.h
BIN      = native/glimdesk-engine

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
	zig rc /fo /tmp/glimdesk_win.res -- native/glimdesk_win.rc
	mkdir -p dist
	zig cc -target x86_64-windows-gnu -O3 -ffast-math -Wall -Wextra -Wl,--subsystem,windows \
		$(SRC) /tmp/glimdesk_win.res -o dist/GlimDesk.exe \
		-ld3d11 -ldxgi -lwinhttp -lole32 -luser32 -lgdi32 -lcomdlg32 -lshell32 -ladvapi32 -lm
	rm -f /tmp/glimdesk_win.res

releases:
	bash scripts/build-releases.sh

install:
	bash scripts/install-linux.sh

clean:
	rm -f $(BIN) $(BIN)-asan native/glimdesk-engine.exe
