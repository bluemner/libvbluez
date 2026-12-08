OUT:=build
COMPILER:=g++ -std=c++17
C_COMPILER:=gcc -std=gnu17 -O1
# gcc -O2 -march=x86-64 -static-libgcc -static-libstdc++
C_COMPILER_2:=gcc -O2 -march=x86-64 -static-libgcc -static-libstdc++
SOURCE:=source/
TEST:=test/

HEADERS_DIR:=include/
INC:=-I $(HEADERS_DIR)
GIO_LIB:=`pkg-config --cflags --libs gio-2.0`
SDL_LIB:=`sdl2-config --cflags --libs` -lm -lSDL2_ttf #$(shell sdl2-config --cflags --libs) #`pkg-config --cflags --libs sdl2`

LIBRARY_FLAGS:=-c -fPIC -shared
DYNAMIC:=-rdynamic
DEBUG_FLAGS:=-Wall -g -DDEBUG -fno-omit-frame-pointer -ggdb -fsanitize=address

LIB:=/lib
TEST:=build/test/
DEBUG:=build/debug/
RELEASE:=build/release/

BLUEZ:=$(SOURCE)vbluez.c
BLUEZ_HID:=$(SOURCE)vbluez-hid.c
BLUEZ_GATT_EVENTS:=$(SOURCE)vbluez-gatt.events.c
BLUEZ_GATT_REGISTER:=$(SOURCE)vbluez-gatt.register.c
BLUEZ_GATT_SETUP:=$(SOURCE)vbluez-gatt.setup.c
BLUEZ_ADVERTISEMENT:=$(SOURCE)vbluez-advertisement.c
BLUEZ_COMMANDS:=$(SOURCE)vbluez-commands.c
BLUEZ_CORE:=$(SOURCE)vbluez-core.c

BLUEZ_ALL:= $(BLUEZ_GATT_SETUP) $(BLUEZ_GATT_EVENTS) $(BLUEZ) $(BLUEZ_GATT_REGISTER) $(BLUEZ_HID) $(BLUEZ_ADVERTISEMENT) $(BLUEZ_COMMANDS) $(BLUEZ_CORE)


BLUEZ_SDL:= $(SOURCE)vbluez-sdl-events.c

LIB_NAME:=libvbluez.so
LIB_SDL_NAME:=libvbluez.sdl.so


#LIB:=-L./build/debug -lvbluez -Wl,-rpath,./libs

dir:
	mkdir -p $(DEBUG) $(RELEASE) $(TEST)

all: build_sdl_debug_lib build_sdl_release_lib


build_c_debug: $(BLUEZ_ALL) | dir
	$(C_COMPILER) $(DEBUG_FLAGS) $(INC) $(BLUEZ_ALL) $(GIO_LIB) -o $(DEBUG)$(NAME) 

build_test_c_debug: $(BLUEZ_ALL) | dir
	$(C_COMPILER) $(DEBUG_FLAGS) $(INC) $(BLUEZ_ALL) $(GIO_LIB) $(EXTRA) -o $(DEBUG)$(NAME)

build_c_debug_lib: $(BLUEZ_ALL) | dir
	$(C_COMPILER) -shared $(DEBUG_FLAGS) $(INC) -fPIC $(BLUEZ_ALL) $(GIO_LIB) -o $(DEBUG)$(LIB_NAME)


build_c_release_lib: $(BLUEZ_ALL) | dir
	$(C_COMPILER) -shared $(INC) -fPIC $(BLUEZ_ALL) $(GIO_LIB) -o $(RELEASE)$(LIB_NAME)



build_sdl_debug_lib: build_c_debug_lib $(BLUEZ_SDL) | dir
	$(C_COMPILER) -shared $(DEBUG_FLAGS) $(INC) -fPIC $(BLUEZ_SDL) -L./$(DEBUG) -lvbluez -Wl,-rpath,./libs  $(SDL_LIB) $(GIO_LIB) -o $(DEBUG)$(LIB_SDL_NAME)


build_sdl_release_lib: build_c_release_lib $(BLUEZ_SDL) | dir
	$(C_COMPILER) -shared $(INC) -fPIC $(BLUEZ_SDL) -L./$(RELEASE) -lvbluez -Wl,-rpath,./libs  $(SDL_LIB) $(GIO_LIB) -o $(RELEASE)$(LIB_SDL_NAME)