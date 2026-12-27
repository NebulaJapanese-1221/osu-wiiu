CC = powerpc-eabi-gcc
CFLAGS = -Wall -O2 -I/opt/devkitpro/portlibs/wiiu/include -I/opt/devkitpro/portlibs/wiiu/include/SDL2 -I/opt/devkitpro/portlibs/ppc/include -I/opt/devkitpro/wut/include -Iinclude
LDFLAGS = -L/opt/devkitpro/portlibs/wiiu/lib -lSDL2 -lSDL2_image -lSDL2_mixer -lSDL2_ttf -lSDL2 -L/opt/devkitpro/portlibs/ppc/lib -lmodplug -lmpg123 -lwebp -lfreetype -lharfbuzz -lpng16 -lbrotlidec -lbrotlicommon -lz -lbz2 -L/opt/devkitpro/wut/lib -lwut -lm -lstdc++ -Wl,-T,/opt/devkitpro/wut/share/wut.ld -Wl,-Map,osu-wiiu.map
TARGET = osu-wiiu

SRC = src/main.c src/osu.c src/audio.c src/beatmap.c src/play.c src/menu.c src/render.c src/input.c src/text.c src/download.c src/zip.c src/stub.c
OBJ = $(SRC:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET) $(TARGET).rpx $(TARGET).wuhb $(TARGET).map

.PHONY: all clean
