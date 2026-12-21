CC ?= gcc
SDL_LIBS ?= $(shell pkg-config --libs sdl2 2>/dev/null || echo -lSDL2)
CLANG ?= clang
LLD ?= lld-link
PYTHON ?= python3
AUDIO := audio/0.pcm audio/1.pcm audio/2.pcm audio/3.pcm audio/4.pcm
.PHONY: all test windows clean
all: jelly-merge-linux
glyphs.inc: tools/bake_glyphs.py
	$(PYTHON) $<
art_masks.inc: tools/bake_shapes.py
	$(PYTHON) $<
jelly-merge-linux: game.S fluid.inc ui.inc input.inc glyphs.inc art.inc art_masks.inc power.inc menu.inc audio.inc $(AUDIO)
	$(CC) -O2 -g $< $(SDL_LIBS) -o $@
test: jelly-merge-linux
	SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy ./jelly-merge-linux --self-test
windows: JellyMerge.exe
SDL2.lib: SDL2.def
	$(LLD) /lib /def:$< /machine:x64 /out:$@
kernel32.lib: kernel32.def
	$(LLD) /lib /def:$< /machine:x64 /out:$@
game-win.o: game.S fluid.inc ui.inc input.inc glyphs.inc art.inc art_masks.inc power.inc menu.inc audio.inc ads_win.inc $(AUDIO)
	$(CLANG) --target=x86_64-pc-windows-msvc -c $< -o $@
win_entry.o: win_entry.S
	$(CLANG) --target=x86_64-pc-windows-msvc -c $< -o $@
JellyMerge.exe: game-win.o win_entry.o SDL2.lib kernel32.lib
	$(LLD) /subsystem:windows /entry:win_entry /machine:x64 /out:$@ $^
clean:
	rm -f jelly-merge-linux JellyMerge.exe *.o *.lib
