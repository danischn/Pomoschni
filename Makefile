CC = gcc
CFLAGS = -Wall -Wextra -O2
LDLIBS = -lbsd
TARGET = pomoschni
SRC = main.c

all: $(TARGET) bg_screen

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

bg_screen: bg_screen.c
	$(CC) $(CFLAGS) -o $@ $^ `pkg-config --cflags --libs gtk4-layer-shell-0 gtk4`

install: $(TARGET)
	mkdir -p $(HOME)/.local/bin
	install -C $(TARGET) $(HOME)/.local/bin/$(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all install clean
