# Native build of the converter CLI, for developing and testing the C core.
# The npm package does not use it: it ships the WebAssembly build (make wasm).
#
#   make                 # needs libopenjp2 (apt install libopenjp2-7-dev / brew install openjpeg)
#   make test            # converts test.jp2 to every format
#   make asan test       # same, with AddressSanitizer + UBSan
#   make wasm            # WebAssembly module for lib/ (needs Emscripten or Docker)
#
# Point to a custom OpenJPEG with OPENJPEG_CFLAGS / OPENJPEG_LIBS if pkg-config can't find it.

CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra
OPENJPEG_CFLAGS ?= $(shell pkg-config --cflags libopenjp2 2>/dev/null)
OPENJPEG_LIBS ?= $(shell pkg-config --libs libopenjp2 2>/dev/null || echo -lopenjp2)

BIN = jp2convert
SOURCES = src/cli.c src/jp2_convert.c
HEADERS = src/jp2_convert.h third_party/stb_image_write.h
OUT = build/test-output

.PHONY: all asan test wasm clean

all: $(BIN)

$(BIN): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) -Isrc -Ithird_party $(OPENJPEG_CFLAGS) $(SOURCES) -o $@ $(OPENJPEG_LIBS) -lm

asan: CFLAGS = -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all
asan: clean $(BIN)

test: $(BIN)
	@mkdir -p $(OUT)
	@for fmt in png jpg bmp tga; do \
		./$(BIN) $$fmt < test.jp2 > $(OUT)/test.$$fmt || exit 1; \
		test -s $(OUT)/test.$$fmt || { echo "empty $$fmt output"; exit 1; }; \
	done
	@test "$$(head -c 3 $(OUT)/test.jpg | od -An -tx1 | tr -d ' \n')" = ffd8ff || { echo "invalid JPEG output"; exit 1; }
	@test "$$(head -c 4 $(OUT)/test.png | od -An -tx1 | tr -d ' \n')" = 89504e47 || { echo "invalid PNG output"; exit 1; }
	@if ./$(BIN) png < src/cli.c > /dev/null 2>&1; then echo "non JPEG 2000 input was accepted"; exit 1; fi
	@if ./$(BIN) gif < test.jp2 > /dev/null 2>&1; then echo "unknown format was accepted"; exit 1; fi
	@head -c 2000 test.jp2 > $(OUT)/truncated.jp2
	@if ./$(BIN) png < $(OUT)/truncated.jp2 > /dev/null 2>&1; then echo "truncated input was accepted"; exit 1; fi
	@head -c $$(( $$(wc -c < test.jp2) - 2 )) test.jp2 > $(OUT)/no-eoc.jp2
	@if ./$(BIN) png < $(OUT)/no-eoc.jp2 > /dev/null 2>&1; then echo "missing EOC accepted in strict mode"; exit 1; fi
	@./$(BIN) jpg --allow-partial < $(OUT)/no-eoc.jp2 > $(OUT)/no-eoc.jpg || { echo "--allow-partial failed"; exit 1; }
	@echo "native tests passed"

wasm:
	bash scripts/build-wasm.sh

clean:
	rm -f $(BIN)
	rm -rf $(OUT)
