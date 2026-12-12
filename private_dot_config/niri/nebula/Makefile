BUILD ?= build
PACKAGES = gtk-layer-shell-0 gtk+-3.0 epoxy wayland-client
PROTOCOLS = $(shell pkg-config --variable=pkgdatadir wayland-protocols)
IDLE = $(PROTOCOLS)/staging/ext-idle-notify/ext-idle-notify-v1.xml

$(BUILD)/nebula: nebula.c $(BUILD)/idle.c $(BUILD)/idle.h
	$(CC) -O2 -Wall -Wextra -Wno-unused-parameter -I$(BUILD) \
	    nebula.c $(BUILD)/idle.c -o $@ $$(pkg-config --cflags --libs $(PACKAGES))

$(BUILD)/idle.c: $(IDLE)
	mkdir -p $(BUILD)
	wayland-scanner private-code $< $@

$(BUILD)/idle.h: $(IDLE)
	mkdir -p $(BUILD)
	wayland-scanner client-header $< $@
