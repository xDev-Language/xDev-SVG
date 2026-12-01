# Every .c of this directory becomes a program linked with ../lib/libxdev-svg.a.

CC := $(shell command -v gcc || command -v clang || command -v cc)
CFLAGS := -O2 -std=c11 -Wall -Wextra

ifneq ($(findstring _NT,$(shell uname -s)),)
    EXE = .exe
endif

LIBS = -lm

PROGRAMS = $(patsubst %.c,%$(EXE),$(wildcard *.c))

all: $(PROGRAMS)

%$(EXE): %.c ../lib/libxdev-svg.a
	$(CC) $(CFLAGS) -I../include $< -o $@ -L../lib -lxdev-svg $(LIBS)

.PHONY: all
