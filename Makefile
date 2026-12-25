CC := $(shell command -v gcc || command -v clang || command -v cc)
AR = ar
ARFLAGS = rcs
LIBNAME = libxdev-svg.a

LIB_DIR := lib
CFLAGS := -O2 -std=c11 -Wall -Wextra -MMD -MP
PREFIX ?= $(or $(MINGW_PREFIX),/usr/local)

INCLUDE_DIR = include
SRC_DIR = src
OBJ_DIR = obj

SOURCES = $(wildcard $(SRC_DIR)/*.c)

OBJECTS = $(addprefix $(OBJ_DIR)/,$(notdir $(SOURCES:.c=.o)))
vpath %.c $(SRC_DIR)

all: directories $(LIB_DIR)/$(LIBNAME)

directories:
	@mkdir -p $(OBJ_DIR)
	@mkdir -p $(LIB_DIR)

$(OBJ_DIR)/%.o: %.c
	$(CC) $(CFLAGS) -I$(INCLUDE_DIR) -I$(SRC_DIR) -c $< -o $@

$(LIB_DIR)/$(LIBNAME): $(OBJECTS)
	rm -f $@
	$(AR) $(ARFLAGS) $@ $(OBJECTS)

clean:
	@rm -rf $(OBJ_DIR) $(LIB_DIR)

install: all
	install -d $(PREFIX)/lib $(PREFIX)/include
	install -m 644 $(LIB_DIR)/$(LIBNAME) $(PREFIX)/lib
	install -m 644 $(INCLUDE_DIR)/*.h $(PREFIX)/include

# the headers of each file, written by -MMD: a changed header builds its files again
-include $(OBJECTS:.o=.d)

.PHONY: all clean install directories
