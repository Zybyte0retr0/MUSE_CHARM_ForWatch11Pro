CC ?= cc
WARN = -std=c11 -Werror -Wall -Wextra -Wshadow -Wconversion -Wstrict-prototypes
INC = -Injy_proto/include -Isimulator
SOURCES = $(wildcard njy_proto/src/*.c)
HEADERS = $(wildcard njy_proto/include/*.h)
JL_BUILD ?= /workspace/shared/CHARM/jl701n-d36f956/atual
BIN = $(JL_BUILD)/toolchain/pi32v2/bin
.PHONY: test host sanitize static pi32 rcsp

test: host
	$(CC) $(WARN) -O2 muse/presentation.c muse/test_presentation.c -o build/player
	build/player
	python3 -m unittest discover -s tests
host: build/session
	build/session > build/simulacao.txt
	python3 tools/njy_decode.py --strict --summary build/simulacao.txt
build/session: $(SOURCES) $(HEADERS) simulator/session.c
	mkdir -p build
	$(CC) $(WARN) -O2 $(INC) $(SOURCES) simulator/session.c -o $@
sanitize:
	mkdir -p build
	$(CC) $(WARN) -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all $(INC) $(SOURCES) simulator/session.c -o build/sanitize
	build/sanitize
	$(CC) $(WARN) -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all muse/presentation.c muse/test_presentation.c -o build/player-san
	build/player-san
static:
	set -e; for f in $(SOURCES) muse/presentation.c; do $(CC) $(WARN) -fanalyzer $(INC) -c "$$f" -o /dev/null; done
pi32:
	mkdir -p build/pi32
	set -e; for f in $(SOURCES) muse/presentation.c; do \
	  $(BIN)/clang -target pi32v2 -mcpu=r3 -Oz -std=c11 -Wall -Wextra -Werror $(INC) -I$(BIN)/../include -c "$$f" -o "build/pi32/$$(basename "$$f").o"; \
	done
	$(BIN)/ld -r build/pi32/presentation.c.o $(patsubst njy_proto/src/%,build/pi32/%.o,$(SOURCES)) -o build/modulos.o
	$(BIN)/objdump -h build/modulos.o
rcsp:
	cd Ultron && python3 test_leitor.py

.PHONY: browser
browser: rcsp
	python3 tests/simulator_browser.py

SAN = -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all
.PHONY: fuzz
fuzz:
	mkdir -p build
	$(CC) $(WARN) $(SAN) $(INC) $(SOURCES) tests/test_njy_fuzz.c -o build/fuzz
	build/fuzz

CORE = firmware/core/charm.c firmware/core/events.c firmware/port/controls.c
.PHONY: core
core:
	mkdir -p build
	$(CC) $(WARN) $(SAN) $(INC) -DCHARM_TEST_ASSETS $(CORE) $(SOURCES) tests/test_core.c -o build/core
	build/core
	node --test tests/test_states.js

SDK = third-party/muse-gadget-sdk
SDKINC = -isystem $(SDK)/protocols -isystem $(SDK)/xplat/libsbc/include -isystem $(SDK)/xplat/mg_link_setup/include
STACK_SRC = $(SOURCES) $(wildcard firmware/core/*.c firmware/port/*.c firmware/branding/*.c firmware/muse/*.c) muse/presentation.c muse/setup_port.c
ASSETS ?= -DCHARM_TEST_ASSETS
.PHONY: vectors budget ci
vectors:
	mkdir -p build
	$(CC) -std=c11 $(SAN) $(SDKINC) -c $(SDK)/xplat/libsbc/src/sbc.c -o build/sbc.o
	$(CC) -std=c11 $(SAN) $(SDKINC) -c $(SDK)/xplat/libsbc/src/bits.c -o build/bits.o
	$(CC) $(WARN) $(SAN) $(ASSETS) $(SDKINC) firmware/host/host.c firmware/core/charm.c firmware/muse/muse.c build/sbc.o build/bits.o -o build/vectors
	build/vectors tests/vectors.txt build/preview.ppm
budget:
	mkdir -p build/stack
	set -e; for f in $(STACK_SRC); do \
	  $(CC) $(WARN) -Os -fstack-usage -Wstack-usage=256 $(ASSETS) $(INC) $(SDKINC) -c "$$f" -o "build/stack/$$(basename "$$f").o"; \
	done
	sort -k2rn build/stack/*.su | head -20
	size build/stack/*.o
ci: test sanitize fuzz core vectors budget
	sh tests/guard.sh

DRAW = firmware/port/render_opt.c firmware/core/charm.c firmware/branding/cezbyte_splash.c
.PHONY: render
render:
	mkdir -p build
	$(CC) $(WARN) $(SAN) $(ASSETS) $(DRAW) tests/test_render.c -o build/render
	build/render
	$(CC) $(WARN) $(SAN) $(ASSETS) -DLCD_WIDTH=480 -DLCD_HEIGHT=410 -DLCD_SWAP_XY=1 -DLCD_OFFSET_X=3 -DLCD_OFFSET_Y=5 $(DRAW) tests/test_render.c -o build/render-rot
	build/render-rot
ci: render

AUDIO = firmware/audio/audio_dsp.c
STACK_SRC += $(AUDIO)
.PHONY: audio
audio:
	mkdir -p build
	$(CC) $(WARN) $(SAN) $(INC) $(AUDIO) $(SOURCES) tests/test_audio.c -o build/audio
	build/audio
ci: audio

LINK = firmware/port/ble_link_mgr.c
.PHONY: link-test
link-test:
	mkdir -p build
	$(CC) $(WARN) $(SAN) $(ASSETS) $(INC) $(CORE) $(SOURCES) $(LINK) tests/test_link.c -o build/link
	build/link
ci: link-test

STORE = firmware/storage/nv_store.c firmware/storage/crash_log.c
STACK_SRC += $(STORE)
.PHONY: storage
storage:
	mkdir -p build
	$(CC) $(WARN) $(SAN) $(STORE) tests/scenarios/cenario_reboot_energia.c -o build/energy
	build/energy
ci: storage

.PHONY: scenarios
scenarios: storage
	mkdir -p build
	set -e; for name in bateria_critica queda_ble notificacao_burst; do \
	  $(CC) $(WARN) $(SAN) $(ASSETS) $(INC) $(CORE) $(AUDIO) $(LINK) $(SOURCES) tests/scenarios/cenario_$$name.c -o build/$$name; \
	  build/$$name; \
	done
ci: scenarios

MGLS = $(SDK)/xplat/mg_link_setup
SETUP_SRC = $(wildcard $(MGLS)/src/*.c) $(MGLS)/src/crypto/mgls_crypto_builtin.c $(MGLS)/src/crypto/mgls_uecc.c
PORT_SRC = $(sort $(DRAW) $(CORE) $(LINK) $(STORE) $(AUDIO) $(SOURCES)) firmware/port/app.c muse/setup_port.c
.PHONY: port
port:
	mkdir -p build/setup
	set -e; for f in $(SETUP_SRC); do \
	  $(CC) -std=c11 $(SAN) $(SDKINC) -I$(MGLS)/src -I$(MGLS)/src/crypto -c "$$f" -o "build/setup/$$(basename "$$f").o"; \
	done
	$(CC) $(WARN) $(SAN) $(ASSETS) $(INC) $(SDKINC) $(PORT_SRC) firmware/host/port_test.c build/setup/*.o -o build/port
	build/port
ci: port
