CC = gcc
CFLAGS = -Wall -Wextra -O2
LDLIBS = -lbsd
TARGET = pomoschni
SRC = main.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

install: $(TARGET)
	mkdir -p $(HOME)/.local/bin
	install -C $(TARGET) $(HOME)/.local/bin/$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all install clean
