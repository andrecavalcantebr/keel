# FILE: Makefile
# DESC: Build of the cgen: one executable, two source directories (cgen design 3.1, D8)
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Sep, 2026
# LICENSE: GPL v3
# cgen — one executable, two source directories (cgen design §3.1, D8)
#
#   src/tool/     depends on the invocation and on the file system
#   src/engine/   depends only on the source: does not open a file, write, or exit
#
# The boundary is verified by the `boundary` target, which runs together with `all`.

PRJ:=$(shell basename "$(CURDIR)")

SRCDIR:=./src
OBJDIR:=./obj
# the C of the modules written in keel (cgen-em-keel D7): generated from src/**/*.k by the stage 0
# (STAGE0, a cgen already built) into GENKDIR, which git ignores; BOOTDIR is its committed copy,
# which a build with no stage 0 uses, so `git clone && make` needs only a C compiler
GENKDIR:=./gen-k
BOOTDIR:=./bootstrap
STAGE0 ?= cgen
# the base the engine is built against is the real one, of this tree (kgen.sh): the instances of
# keel.buffer, keel.slice and keel.arena come out of the same generation, beside the engine's modules
BASEDIR := ../../base

CC := gcc
CFLAGS := -std=c2x -D_POSIX_C_SOURCE=200809L -I $(SRCDIR) -I $(GENKDIR) -I $(GENKDIR)/engine -I $(GENKDIR)/tool -Wall -Wextra -Wshadow -Wmissing-prototypes -g -O0 -DDEBUG -MMD -MP
LDLIBS := -lm

# The modules written in keel live under src/engine and src/tool, the two -I roots (a source cannot be
# under two roots): src/engine/diag.k is the module `diag`, src/engine/lexer/peek.k is `lexer.peek`,
# src/tool/paths.k is `paths`. A module's C is its dotted path flattened with underscores, beside its
# directory, under gen-k/<root>/: gen-k/engine/diag.c, gen-k/engine/lexer/lexer_peek.c,
# gen-k/tool/paths.c (the .h and .type.h come with it).
ksources := $(shell find $(SRCDIR)/engine $(SRCDIR)/tool -name '*.k')
kroot = $(word 2,$(subst /, ,$(patsubst ./%,%,$(1))))
kmodule = $(patsubst $(SRCDIR)/$(call kroot,$(1))/%.k,%,$(1))
kgen_c := $(foreach k,$(ksources),$(GENKDIR)/$(call kroot,$(k))/$(patsubst ./%,%,$(dir $(call kmodule,$(k))))$(subst /,_,$(call kmodule,$(k))).c)
sources := $(shell find $(SRCDIR) -name '*.c') $(kgen_c)
objects := $(patsubst $(SRCDIR)/%.c, $(OBJDIR)/%.o, $(filter $(SRCDIR)/%, $(sources))) \
           $(patsubst $(GENKDIR)/%.c, $(OBJDIR)/%.o, $(kgen_c))
deps    := $(objects:.o=.d)

all: kgen boundary $(PRJ)

# Provenance of the binary, printed by `--cgen-version` (cgen-tool-spec §4.1).
# Only build_info.o carries it, and it is rebuilt on every `make` (FORCE): the commit
# and the date never go stale relative to what was linked. `dirty` in the commit
# marks a tree with uncommitted changes.
BUILD_COMMIT := $(shell git describe --tags --always --dirty 2>/dev/null || echo unknown)
BUILD_DATE   := $(shell date -u +%Y-%m-%dT%H:%M:%SZ)
BUILD_CC     := $(shell $(CC) --version 2>/dev/null | head -n1 | sed 's/"//g')
$(OBJDIR)/tool/build_info.o: override CFLAGS += \
  -DCGEN_BUILD_COMMIT='"$(BUILD_COMMIT)"' -DCGEN_BUILD_DATE='"$(BUILD_DATE)"' \
  -DCGEN_BUILD_CC='"$(BUILD_CC)"'
$(OBJDIR)/tool/build_info.o: FORCE
FORCE:

vars:
	@echo "sources=$(sources)"
	@echo "objects=$(objects)"

# obj/ mirrors the src/ tree, so each .o needs its own directory
$(OBJDIR)/%.o: $(SRCDIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/%.o: $(GENKDIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(objects): | kgen

# The modules written in keel. With a stage 0 (`cgen` in the PATH, or STAGE0=<path>) each is generated
# from its .k; without one, the committed copy in bootstrap/ stands in. `make bootstrap` renews it.
HAVE_STAGE0 := $(shell command -v $(STAGE0) >/dev/null 2>&1 && echo yes)
kgen: $(GENKDIR)/.stamp

# one stamp for all the modules: the stage 0 writes a file only when its content changes, so a
# module's object is rebuilt only when its C really changed
# the empty recipe matters: without one, make keeps the mtime it read before the stamp ran, and the
# objects of a module the stage 0 just rewrote are not rebuilt until the next `make`
$(kgen_c): $(GENKDIR)/.stamp ;
ifeq ($(HAVE_STAGE0),yes)
# the stage 0 itself too, through the links: another one may write another C
$(GENKDIR)/.stamp: kgen.sh $(ksources) $(shell find $(BASEDIR) -name '*.k') $(realpath $(shell command -v $(STAGE0)))
	sh kgen.sh $(STAGE0) $(GENKDIR)
	@touch $@
else
$(GENKDIR)/.stamp: $(wildcard $(BOOTDIR)/engine/* $(BOOTDIR)/tool/*)
	@mkdir -p $(GENKDIR)
	cp -r $(BOOTDIR)/. $(GENKDIR)/
	@touch $@
endif

bootstrap: kgen
	@rm -rf $(BOOTDIR)
	@mkdir -p $(BOOTDIR)
	cp -r $(GENKDIR)/. $(BOOTDIR)/
	@rm -f $(BOOTDIR)/.stamp

$(PRJ): $(objects)
	$(CC) $(objects) $(LDLIBS) -o $(PRJ)

run:
	./$(PRJ)

# the test suite (cgen design §10); PARSE_LEVEL=header|decl|inst|ilha (default inst)
check: all
	@sh ../../test/cgen/run.sh

# The engine boundary, verified without compiling anything. The same kind of
# structural invariant that the golden runner applies to the generated code (I1, I2), and
# for the same reason: a rule that is only checked by reading the code is a rule that is
# lost.
FORBIDDEN := stdio\.h|stdlib\.h|unistd\.h|fcntl\.h|sys/

boundary:
	@bad=$$(grep -rnE '^[[:space:]]*#[[:space:]]*include[[:space:]]*<($(FORBIDDEN))' \
	          $(SRCDIR)/engine 2>/dev/null); \
	if [ -n "$$bad" ]; then \
	  echo "engine/ must not do I/O (cgen design §3.1):"; \
	  echo "$$bad" | sed 's/^/  /'; \
	  exit 1; \
	fi; \
	echo "ok     engine boundary             (desenho do cgen §3.1)"

# clangd compilation databases (Zed, VSCode, vim); see ./gen-ccjson.sh
ccjson:
	@../../gen-ccjson.sh

# the distribution's executable (`make dist`, at the root): -O2, without -g or -DDEBUG, in obj-release/
# so as not to mix objects with those of the development build
RELEASE_CFLAGS := -std=c2x -D_POSIX_C_SOURCE=200809L -I $(SRCDIR) -I $(GENKDIR) -I $(GENKDIR)/engine -I $(GENKDIR)/tool -Wall -Wextra -Wshadow -Wmissing-prototypes -O2 -DNDEBUG -MMD -MP

release: kgen boundary
	@$(MAKE) --no-print-directory PRJ=cgen-release OBJDIR=./obj-release CFLAGS="$(RELEASE_CFLAGS)" cgen-release

cgen-release: $(objects)
	$(CC) $(objects) $(LDLIBS) -o cgen-release

# The verification executable (findings 2026-11-25, S1): ASan + UBSan, redzones between the allocations of the
# arena (-DCGEN_ASAN_REDZONE, memory.h). The indices are checked by the base (KEEL_CHECK). `make asan` builds it and runs the cgen suite with it (CGEN_BIN); outside the
# pre-push, which runs the suite with the normal executable. For a single entry: `make cgen-asan`.
ASAN_CFLAGS := -std=c2x -D_POSIX_C_SOURCE=200809L -I $(SRCDIR) -I $(GENKDIR) -I $(GENKDIR)/engine -I $(GENKDIR)/tool -Wall -Wextra -Wshadow -Wmissing-prototypes -g -O1 -DDEBUG -DCGEN_ASAN_REDZONE \
  -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -MMD -MP

cgen-asan-build: kgen boundary
	@$(MAKE) --no-print-directory -o kgen -o boundary PRJ=cgen-asan OBJDIR=./obj-asan CFLAGS="$(ASAN_CFLAGS)" cgen-asan

cgen-asan: $(objects)
	$(CC) -fsanitize=address,undefined $(objects) $(LDLIBS) -o cgen-asan

asan: cgen-asan-build
	@CGEN_BIN=$(abspath cgen-asan) sh ../../test/cgen/run.sh

.PHONY: FORCE all kgen bootstrap clean ccjson boundary run vars release cgen-release asan cgen-asan cgen-asan-build

clean:
	@rm -rf $(OBJDIR) $(GENKDIR) $(PRJ) obj-release cgen-release obj-asan cgen-asan

-include $(deps)
