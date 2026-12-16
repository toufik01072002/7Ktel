CC ?= cc
PREFIX ?= /usr
BINDIR ?= $(PREFIX)/bin
CFLAGS ?= -O2
CFLAGS += -std=c11 -Wall -Wextra -Wpedantic -D_DEFAULT_SOURCE
TARGET = build/7ktel
SRC = src/7ktel.c

.PHONY: all check install clean
all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

check: $(TARGET)
	sh tests/smoke.sh ./$(TARGET)

install: $(TARGET)
	install -Dm755 $(TARGET) $(DESTDIR)$(BINDIR)/7ktel

clean:
	rm -rf build
