# Top-level build orchestration for NylonWeb.
#
# cJSON and cREST are consumed as system shared libraries (-lcjson,
# -lcrest) by the cgi build below, so "building" them here also installs
# them under PREFIX (default /usr/local) - that's what lets the cgi
# sources link against them without a separate manual install step in
# between.
#
# This is intentionally a single flat Makefile (no per-subdir Makefile
# under cgi/) so the whole tree can be dropped as-is into a meta-openwrt
# based project / OpenWrt package feed and built with a plain `make`.
#
#   make              build+install cJSON & cREST, then build the cgi binary
#   make install      also install the cgi binary itself (to PREFIX/bin)
#   make webui        build the Vue3 web UI (requires npm)
#   make docker-run   build the Docker image and run it (see test/Dockerfile)
#   make clean        clean every sub-project

CC = gcc
PREFIX ?= /usr/local

CJSON_DIR = packges/cJSON
CREST_DIR = packges/cREST
WEBUI_DIR = webui

CGI_DIR     = cgi
CGI_SRC_DIR = $(CGI_DIR)/src
CGI_INC_DIR = $(CGI_DIR)/include
CGI_OBJ_DIR = $(CGI_DIR)/obj

CGI_SOURCES = $(wildcard $(CGI_SRC_DIR)/*.c)
CGI_OBJECTS = $(patsubst $(CGI_SRC_DIR)/%.c,$(CGI_OBJ_DIR)/%.o,$(CGI_SOURCES))

CGI_CFLAGS  = -Wall -D DEBUG -I $(CGI_INC_DIR) -I $(PREFIX)/include -I $(PREFIX)/include/cjson -I /usr/include
CGI_LIB     = -lcrest -lcjson -luci -lubox -lfcgi
CGI_LDFLAGS = -L $(PREFIX)/lib

PROGRAM    = $(CGI_DIR)/nylonweb_cgi
TARGET_BIN = $(PREFIX)/bin

DOCKER_DIR   = test
DOCKER_IMAGE ?= nylonweb:test
DOCKER_NAME  ?= nylonweb-test
HTTP_PORT    ?= 18080
HTTPS_PORT   ?= 18443

.PHONY: all libs cjson crest cgi webui install uninstall clean \
        docker-build docker-run docker-clean

all: cgi

libs: cjson crest

cjson:
	$(MAKE) -C $(CJSON_DIR) shared static
	$(MAKE) -C $(CJSON_DIR) install
	ldconfig

crest: cjson
	$(MAKE) -C $(CREST_DIR) all
	$(MAKE) -C $(CREST_DIR) install
	ldconfig

cgi: libs $(PROGRAM)

$(PROGRAM): $(CGI_OBJECTS)
	$(CC) -o $@ $^ $(CGI_LDFLAGS) $(CGI_LIB)

$(CGI_OBJ_DIR)/%.o: $(CGI_SRC_DIR)/%.c | $(CGI_OBJ_DIR)
	$(CC) $(CGI_CFLAGS) -c -o $@ $<

$(CGI_OBJ_DIR):
	mkdir -p $(CGI_OBJ_DIR)

webui:
	cd $(WEBUI_DIR) && npm install && npm run build

install: cgi
	mkdir -p $(TARGET_BIN)
	cp -f $(PROGRAM) $(TARGET_BIN)

uninstall:
	rm -f $(TARGET_BIN)/nylonweb_cgi
	$(MAKE) -C $(CREST_DIR) uninstall
	$(MAKE) -C $(CJSON_DIR) uninstall

clean:
	$(MAKE) -C $(CJSON_DIR) clean
	$(MAKE) -C $(CREST_DIR) clean
	rm -rf $(CGI_OBJ_DIR)
	rm -f $(PROGRAM)

# --- Docker (see test/Dockerfile) -------------------------------------------
# Build context stays at the repo root (Dockerfile COPYs webui/, packges/,
# cgi/, test/uci-config/, ...), only the Dockerfile itself lives under test/.

docker-build:
	docker build -f $(DOCKER_DIR)/Dockerfile -t $(DOCKER_IMAGE) .

docker-run: docker-build docker-clean
	docker run -d --name $(DOCKER_NAME) -p $(HTTP_PORT):8080 -p $(HTTPS_PORT):443 $(DOCKER_IMAGE)

# Removes our own test container by name, and also force-removes *any*
# container (regardless of name) currently bound to HTTP_PORT/HTTPS_PORT on
# the host - e.g. a container started manually via the README's "docker run
# --name nylonweb -p 18080:8080 -p 18443:443 ..." steps - so a stale
# container never blocks the next `make docker-run` with "port is already
# allocated".
docker-clean:
	-docker rm -f $(DOCKER_NAME) >/dev/null 2>&1
	-docker ps -aq --filter "publish=$(HTTP_PORT)" | xargs -r docker rm -f
	-docker ps -aq --filter "publish=$(HTTPS_PORT)" | xargs -r docker rm -f
