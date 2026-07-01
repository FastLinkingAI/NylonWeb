# Top-level build orchestration for NylonWeb.
#
# cJSON and cREST are consumed as system shared libraries (-lcjson,
# -lcrest) by the next stage, so "building" them here also installs them
# under PREFIX (default /usr/local) - that's what lets `cgi` link against
# them without a separate manual install step in between.
#
#   make            build+install cJSON & cREST, then build the cgi binary
#   make install    also install the cgi binary itself (to PREFIX/bin)
#   make webui      build the Vue3 web UI (requires npm)
#   make clean      clean every sub-project

CJSON_DIR = packges/cJSON
CREST_DIR = packges/cREST
CGI_DIR = cgi
WEBUI_DIR = webui

.PHONY: all libs cjson crest cgi webui install uninstall clean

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

cgi: libs
	$(MAKE) -C $(CGI_DIR) all

webui:
	cd $(WEBUI_DIR) && npm install && npm run build

install: cgi
	$(MAKE) -C $(CGI_DIR) install

uninstall:
	$(MAKE) -C $(CGI_DIR) uninstall
	$(MAKE) -C $(CREST_DIR) uninstall
	$(MAKE) -C $(CJSON_DIR) uninstall

clean:
	$(MAKE) -C $(CJSON_DIR) clean
	$(MAKE) -C $(CREST_DIR) clean
	$(MAKE) -C $(CGI_DIR) clean
