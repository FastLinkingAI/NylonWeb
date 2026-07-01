CC = gcc
PREFIX ?= /usr/local

SRC_DIR = src
INC_DIR = include
OBJ_DIR = obj

SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SOURCES))

CFLAGS = -Wall -D DEBUG -I $(INC_DIR) -I $(PREFIX)/include -I $(PREFIX)/include/cjson -I /usr/include
LIB = -lcrest -lcjson -luci -lubox -lfcgi
LDFLAGS = -L $(PREFIX)/lib

PROGRAM = nylonweb_cgi
TARGET_BIN = $(PREFIX)/bin

all: $(PROGRAM)

$(PROGRAM): $(OBJECTS)
	$(CC) -o $@ $^ $(LDFLAGS) $(LIB)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR)
	rm -f $(PROGRAM)

install: $(PROGRAM)
	mkdir -p $(TARGET_BIN)
	cp -f $(PROGRAM) $(TARGET_BIN)

uninstall:
	rm -f $(TARGET_BIN)/$(PROGRAM)
