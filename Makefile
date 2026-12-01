CC := $(shell command -v gcc || command -v clang || command -v cc)
AR = ar
ARFLAGS = rcs
LIBNAME = libxdev-svg.a

DESTDIR := lib
CFLAGS := -O2 -std=c11 -Wall -Wextra
PREFIX ?= $(or $(MINGW_PREFIX),/usr/local)

INCLUDE_DIR = include
SRC_DIR = src
OBJ_DIR = obj

SOURCES = $(wildcard $(SRC_DIR)/*.c)

OBJECTS = $(addprefix $(OBJ_DIR)/,$(notdir $(SOURCES:.c=.o)))
vpath %.c $(SRC_DIR)

all: directories $(DESTDIR)/$(LIBNAME)
	rm -rf $(OBJ_DIR)

directories:
	@mkdir -p $(OBJ_DIR)
	@mkdir -p $(DESTDIR)

$(OBJ_DIR)/%.o: %.c
	$(CC) $(CFLAGS) -I$(INCLUDE_DIR) -I$(SRC_DIR) -c $< -o $@

$(DESTDIR)/$(LIBNAME): $(OBJECTS)
	rm -f $@
	$(AR) $(ARFLAGS) $@ $^

clean:
	@rm -rf $(OBJ_DIR) $(DESTDIR)

install: all
	install -d $(PREFIX)/lib $(PREFIX)/include
	install -m 644 $(DESTDIR)/$(LIBNAME) $(PREFIX)/lib
	install -m 644 $(INCLUDE_DIR)/*.h $(PREFIX)/include

.PHONY: all clean install directories
