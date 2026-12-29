CC=m68k-amigaos-gcc
# libnix (-mcrt=nix20): only ROM libraries are opened, so the game starts from
# a bare Kickstart 2.04+ floppy boot (newlib's startup opens
# mathieeedoubbas.library from LIBS:, which a boot floppy doesn't have).
CFLAGS=-s -Os -mcrt=nix20
PYTHON ?= python3
CHROME ?= google-chrome

TARGET=robovac
SRC=robovac.c

# robovac.c pulls the other modules in with #include (see robovac.c and
# robovac.h) so the compiler is only ever invoked on robovac.c itself, but
# every file below still needs to be listed here so `make` rebuilds when
# any of them change.
SOURCES=robovac.c robovac.h native_screen.h card_screen.h brand_show.h brand.h ilbm.c game.c ai.c render.c audio.c minigames.c network.c

RELEASE_ROOT ?= release
RELEASE_NAME ?= RoboVac-Rescue
RELEASE_DIR := $(RELEASE_ROOT)/$(RELEASE_NAME)

# What the game loads (PROGDIR:tiles/..., PROGDIR:samples/...); the PNGs
# and the other takes of the music stay in the repo only.
TILES = airobot1.iff airobot2.iff airobot3.iff airobot4.iff airobot5.iff \
        airobot6.iff airobot7.iff robotvac-tiles.iff robovac-title.iff \
        world-tile.iff robopal2.pal boingball.dat
SAMPLES_GAME = boltfire.8svx countdown.8svx getready.8svx go.8svx \
               hoover-go-loop-low.8svx mainmusic-lo.8svx RoboVacRescueMenuLow.8svx
SAMPLES = $(SAMPLES_GAME) RoboVacRescueMenu.8svx RoboVacRescueMenuShort.8svx
GUIDE = docs/RoboVac-Rescue-Controller-Guide.pdf

.PHONY: all clean release release-clean adf lha guide

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

# The hard-disk drawer: the game, its icon, ReadMe, guide and data.
release: $(TARGET)
	rm -rf "$(RELEASE_DIR)"
	mkdir -p "$(RELEASE_DIR)/tiles" "$(RELEASE_DIR)/samples"
	cp "$(TARGET)" robovac.info README.md "$(RELEASE_DIR)/"
	cp $(GUIDE) "$(RELEASE_DIR)/"
	cp icons/RoboVac-Rescue.info "$(RELEASE_ROOT)/"
	for f in $(TILES); do cp "tiles/$$f" "$(RELEASE_DIR)/tiles/"; done
	for f in $(SAMPLES); do cp "samples/$$f" "$(RELEASE_DIR)/samples/"; done
	@echo "Release drawer ready: $(RELEASE_DIR)"

# A boot floppy (FFS, Kickstart 2.04+): the game starts when it boots. No
# room for the full menu tunes: the half-rate one plays (as on a 1 MB A500).
adf: $(TARGET)
	$(PYTHON) tools/mkadf.py --ffs $(RELEASE_ROOT)/RoboVac-Rescue.adf RoboVac-Rescue $(TARGET) \
	    RoboVac-Rescue.info=robovac.info Disk.info=icons/Disk.info README.md=README.md \
	    $(foreach f,$(TILES),tiles/$(f)=tiles/$(f)) \
	    $(foreach f,$(SAMPLES_GAME),samples/$(f)=samples/$(f))

# The archive for download sites: the drawer and its icon.
lha: release
	rm -f "$(RELEASE_ROOT)/RoboVac-Rescue.lha"
	cd "$(RELEASE_ROOT)" && lha -aq2 RoboVac-Rescue.lha RoboVac-Rescue.info RoboVac-Rescue

# docs/controller-guide.html printed to A4 (one page).
guide:
	$(CHROME) --headless=new --no-sandbox --disable-gpu --no-pdf-header-footer \
	    --print-to-pdf=$(GUIDE) "file://$(CURDIR)/docs/controller-guide.html"

release-clean:
	rm -rf "$(RELEASE_ROOT)"

clean:
	rm -f $(TARGET)
