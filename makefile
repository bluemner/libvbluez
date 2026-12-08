OUT:=build
C_COMPILER:=gcc -std=gnu17 -O1
SOURCE:=source/
HEADERS_DIR:=include/

INC:=-I $(HEADERS_DIR)
BLUE_TOOTH_LIB:=-lbluetooth
SYSTEM_D_LIB:=-lsystemd
LIBS:= $(BLUE_TOOTH_LIB) $(SYSTEM_D_LIB)
SDL_LIB:=$(shell sdl2-config --cflags --libs) -lm -lSDL2_ttf

DEBUG_FLAGS:=-Wall -g -DDEBUG -fno-omit-frame-pointer -ggdb -fsanitize=address

TEST:=build/test/
DEBUG:=build/debug/
RELEASE:=build/release/

# Source Definitions
BLUEZ:=$(SOURCE)vbluez.c
BLUEZ_GATT:=$(SOURCE)vbluez-gatt.c
BLUEZ_GATT_EVENTS:=$(SOURCE)vbluez-gatt.events.c
BLUEZ_GATT_REGISTER:=$(SOURCE)vbluez-gatt.register.c
BLUEZ_ADVERTISEMENT:=$(SOURCE)vbluez-advertisement.c
BLUEZ_COMMANDS:=$(SOURCE)vbluez-commands.c
BLUEZ_SDL:= $(SOURCE)vbluez-sdl-events.c

# Tests
VBLUEZ_TEST:=$(SOURCE)vbluez-test.c

# Consolidated base files group 
BLUEZ_ALL:= $(BLUEZ) $(BLUEZ_GATT_REGISTER) $(BLUEZ_ADVERTISEMENT) $(BLUEZ_GATT_EVENTS) $(BLUEZ_GATT) $(BLUEZ_COMMANDS)

BLUEZ_HELPER:=$(SOURCE)/service/vbluez-helper.c
HELPER_BIN:=vbluez-helper

LIB_NAME:=libvbluez.so
LIB_SDL_NAME:=libvbluez.sdl.so
TEST_BIN:=vbluez-test

.PHONY: all dir clean build_helper_debug build_helper_release setcap_helper install_helper

all: build_sdl_debug_lib build_sdl_release_lib build_helper_release

dir:
	mkdir -p $(DEBUG) $(RELEASE) $(TEST)

build_c_debug: $(BLUEZ_ALL) | dir
	$(C_COMPILER) $(DEBUG_FLAGS) $(INC) $(BLUEZ_ALL) $(LIBS) -o $(DEBUG)$(NAME) 

build_test_c_debug: $(BLUEZ_ALL) | dir
	$(C_COMPILER) $(DEBUG_FLAGS) $(INC) $(BLUEZ_ALL) $(LIBS) $(EXTRA) -o $(DEBUG)$(NAME)

build_c_debug_lib: $(BLUEZ_ALL) | dir
	$(C_COMPILER) -shared $(DEBUG_FLAGS) $(INC) -fPIC $(BLUEZ_ALL) $(LIBS) -o $(DEBUG)$(LIB_NAME)

build_c_release_lib: $(BLUEZ_ALL) | dir
	$(C_COMPILER) -shared $(INC) -fPIC $(BLUEZ_ALL) $(LIBS) -o $(RELEASE)$(LIB_NAME)

build_sdl_debug_lib: build_c_debug_lib $(BLUEZ_SDL) | dir
	$(C_COMPILER) -shared $(DEBUG_FLAGS) $(INC) -fPIC $(BLUEZ_SDL) -L./$(DEBUG) -lvbluez -Wl,-rpath,./libs $(SDL_LIB) -o $(DEBUG)$(LIB_SDL_NAME)

build_sdl_release_lib: build_c_release_lib $(BLUEZ_SDL) | dir
	$(C_COMPILER) -shared $(INC) -fPIC $(BLUEZ_SDL) -L./$(RELEASE) -lvbluez -Wl,-rpath,./libs $(SDL_LIB) $(SYSTEM_D_LIB) -o $(RELEASE)$(LIB_SDL_NAME)



# Compiles vbluez-test.c and links against the Debug Shared Library (.so)
test_debug: build_c_debug_lib $(VBLUEZ_TEST) | dir
	$(C_COMPILER) $(DEBUG_FLAGS) $(INC) $(VBLUEZ_TEST) \
		-L./$(DEBUG) -lvbluez \
		-Wl,-rpath,./$(DEBUG) \
		$(LIBS) -o $(TEST)$(TEST_BIN)_debug

test_debug_run: test_debug
	./build/test/vbluez-test_debug

# Compiles vbluez-test.c and links against the Release Shared Library (.so)
test_release: build_c_release_lib $(VBLUEZ_TEST) | dir
	$(C_COMPILER) $(INC) $(VBLUEZ_TEST) \
		-L./$(RELEASE) -lvbluez \
		-Wl,-rpath,./$(RELEASE) \
		$(LIBS) -o $(TEST)$(TEST_BIN)_release

# =============================================================================
# Helper
# =============================================================================
# Grant CAP_NET_ADMIN for local testing without running as root
setcap_helper: build_helper_release
	sudo setcap cap_net_admin+ep $(RELEASE)$(HELPER_BIN)

# Install standalone helper binary to persistent user path on SteamOS
install_helper: build_helper_release
	mkdir -p $(HOME)/.local/libexec
	install -m 0755 $(RELEASE)$(HELPER_BIN) $(HOME)/.local/libexec/$(HELPER_BIN)

uninstall_helper:
	rm -f $(DESTDIR)$(BINDIR)/$(TARGET)

build_helper_debug: $(BLUEZ_HELPER) $(BLUEZ_COMMANDS) | dir
	$(C_COMPILER) $(DEBUG_FLAGS) $(INC) $(BLUEZ_HELPER) $(BLUEZ_COMMANDS) $(LIBS) -o $(DEBUG)$(HELPER_BIN)_debug

build_helper_release: $(BLUEZ_HELPER) $(BLUEZ_COMMANDS) | dir
	$(C_COMPILER) -Wall -O2 $(INC) $(BLUEZ_HELPER) $(BLUEZ_COMMANDS) $(LIBS) -o $(RELEASE)$(HELPER_BIN)


clean:
	rm -rf $(OUT)
