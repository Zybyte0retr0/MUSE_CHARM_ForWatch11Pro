CC ?= cc
WARN = -std=c11 -Werror -Wall -Wextra -Wshadow -Wconversion -Wstrict-prototypes
INC = -Injy_proto/include -Isimulator
SOURCES = $(wildcard njy_proto/src/*.c)
HEADERS = $(wildcard njy_proto/include/*.h)
JL_BUILD ?= /workspace/shared/CHARM/jl701n-d36f956/atual
BIN = $(JL_BUILD)/toolchain/pi32v2/bin
.PHONY: test host sanitize static pi32 rcsp

test: host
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
static:
	set -e; for f in $(SOURCES); do $(CC) $(WARN) -fanalyzer $(INC) -c "$$f" -o /dev/null; done
pi32:
	mkdir -p build/pi32
	set -e; for f in $(SOURCES); do \
	  $(BIN)/clang -target pi32v2 -mcpu=r3 -Oz -std=c11 -Wall -Wextra -Werror $(INC) -I$(BIN)/../include -c "$$f" -o "build/pi32/$$(basename "$$f").o"; \
	done
	$(BIN)/ld -r $(patsubst njy_proto/src/%,build/pi32/%.o,$(SOURCES)) -o build/modulos.o
	$(BIN)/objdump -h build/modulos.o
rcsp:
	cd Ultron && python3 test_leitor.py
