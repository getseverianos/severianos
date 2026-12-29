# Only libwayland is needed. -ffast-math: nothing here has to be exact.
CFLAGS ?= -O2
XML = layer-shell capture-source copy-capture
sevlive: sevlive.c scenes.h atlas.h $(XML:=.h) $(XML:=.c)
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=gnu11 -Wall -Wextra -Wno-missing-field-initializers -ffast-math -o $@ sevlive.c $(XML:=.c) $(LDFLAGS) -lwayland-client -lwayland-cursor -lm
layer-shell.h layer-shell.c: wlr-layer-shell-unstable-v1.xml
capture-source.h capture-source.c: ext-image-capture-source-v1.xml
copy-capture.h copy-capture.c: ext-image-copy-capture-v1.xml
%.h:
	wayland-scanner client-header $< $@
%.c:
	wayland-scanner private-code $< $@
