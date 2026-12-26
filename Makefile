# FILE: Makefile
# DESC: Repository root makefile: dist, check and the two oracles
# AUTHOR: Andre Cavalcante with AI Partner
# DATE: Sep, 2026
# LICENSE: GPL v3
# keel — the repository root.
#
#   make dist    builds dist/: the relocatable tree (cgen-tool-spec §8), with the cgen at -O2
#   make check   the two oracles: tools/cgen (unit, CLI) and golden/ (test/run.sh)
#   make clean   removes dist/ and the cgen's objects
#
# dist/ does not go to git (.gitignore): it is generated.
#
#   make release VERSION=x.y.z   dist/ + release/keel-x.y.z.tar.gz (+ .sha256); to publish: tools/dist/release.sh

DIST     := dist
REPO     := https://github.com/andrecavalcantebr/keel
# the ref that the README's links out of the dist point to: the tag, in a release
REF      ?= master
VERSION  ?=
DOCS     := keel-spec.md keel-rationale.md keel-c-backend.md cgen-tool-spec.md keel-manual.md
LICENSES := LICENSE.md LICENSE.pt.md LICENSE-DOCS.md LICENSE-DOCS.pt.md
HULL_VERSION := 0.1.0-dev
HULL_ARCHIVE := extra/hull-$(HULL_VERSION).tar.gz

dist:
	$(MAKE) -C tools/cgen release
	rm -rf $(DIST)
	mkdir -p $(DIST)/bin $(DIST)/lib/extra $(DIST)/doc $(DIST)/editors
	cp tools/cgen/cgen-release $(DIST)/bin/cgen
	$(MAKE) dist-src DIST=$(DIST) DIST_CGEN=$(DIST)/bin/cgen
	sha256sum -c $(HULL_ARCHIVE).sha256
	tar -xzf $(HULL_ARCHIVE) -C $(DIST)/lib/extra/
	cp tools/dist/install.sh tools/dist/uninstall.sh $(DIST)/
	cp tools/dist/README.md $(DIST)/INSTALL.md
	sed -E \
	  -e 's#\]\((keel-spec|keel-rationale|keel-c-backend|cgen-tool-spec|keel-manual|LICENSE(-DOCS)?(\.pt)?)\.md#](doc/\1.md#g' \
	  -e 's#\]\(base/\)#](lib/base/)#g' \
	  -e 's#\]\((golden|design|tools/cgen)/\)#]($(REPO)/tree/$(REF)/\1/)#g' \
	  README.md > $(DIST)/README.md
	cp keel-llm-context.md $(DIST)/
	cp $(DOCS) $(LICENSES) CHANGELOG.md $(DIST)/doc/
	cp -r editors/. $(DIST)/editors/
	@printf 'version %s\n%s\ncommit %s\ndate %s\n' '$(or $(VERSION),dev)' \
	  "$$($(DIST)/bin/cgen --cgen-version | head -n1)" "$$(git describe --tags --always --dirty)" \
	  "$$(date -u +%Y-%m-%dT%H:%M:%SZ)" > $(DIST)/VERSION
	@echo "ok: $(DIST)/ ($$($(DIST)/bin/cgen --cgen-version | head -n1))"

# lib/ of the distribution: the base, and the cgen's source with its C already generated. The gen-k/ here is
# what DIST_CGEN, the cgen of this version, writes from the .k, and not the one its stage 0 wrote: so a cgen
# rebuilt from it writes the same again (cgen-tool-spec §8; test/cgen/cli/dist_bootstrap.sh).
DIST_CGEN ?= tools/cgen/cgen

dist-src:
	mkdir -p $(DIST)/lib/base $(DIST)/lib/src
	cp -r base/. $(DIST)/lib/base/
	cp -r tools/cgen/src $(DIST)/lib/src/
	cp tools/dist/build.sh tools/cgen/kgen.sh $(DIST)/lib/src/
	sh $(DIST)/lib/src/kgen.sh $(DIST_CGEN) $(DIST)/lib/src/gen-k

release:
	@test -n "$(VERSION)" || { echo "uso: make release VERSION=x.y.z" >&2; exit 1; }
	$(MAKE) dist VERSION=$(VERSION) REF=v$(VERSION)
	mkdir -p release
	rm -rf release/keel-$(VERSION)
	cp -r $(DIST) release/keel-$(VERSION)
	tar -C release -czf release/keel-$(VERSION).tar.gz keel-$(VERSION)
	rm -rf release/keel-$(VERSION)
	cd release && sha256sum keel-$(VERSION).tar.gz > keel-$(VERSION).tar.gz.sha256
	@echo "ok: release/keel-$(VERSION).tar.gz"

check:
	sh test/run.sh

clean:
	rm -rf $(DIST)
	$(MAKE) -C tools/cgen clean

.PHONY: dist dist-src release check clean
