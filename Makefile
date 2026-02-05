# Makefile for ContainerVM User Mode Tools (MinGW/GCC)

CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -I./src/include
LDFLAGS = 

# Directories
SRC_DIR = src
BUILD_DIR = build
TEST_DIR = tests
VCPKG_BIN_DIR = vcpkg_installed/x64-windows/bin

# Targets
CLI_TARGET = $(BUILD_DIR)/cvm_cli.exe
TUI_TARGET = $(BUILD_DIR)/cvm_dashboard.exe
TEST_GEN_TARGET = $(TEST_DIR)/generate_bin.exe
TEST_PAYLOAD = $(TEST_DIR)/test_payload.bin

# Driver Paths (for information only)
DRIVER_SRC = src/driver.c

all: dirs cli dashboard tests

dirs:
	@if not exist $(BUILD_DIR) mkdir $(BUILD_DIR)

cli: $(CLI_TARGET)

dashboard: $(TUI_TARGET)

tests: $(TEST_PAYLOAD)

$(CLI_TARGET): $(SRC_DIR)/cli/main.c
	@echo [BUILD] CLI Tool...
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)
	@$(MAKE) copy_dlls

$(TUI_TARGET): $(SRC_DIR)/tui/tui_main.c
	@echo [BUILD] TUI Dashboard...
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)
	@$(MAKE) copy_dlls

$(TEST_GEN_TARGET): $(TEST_DIR)/generate_bin.c
	@echo [BUILD] Test Payload Generator...
	$(CC) $(CFLAGS) $< -o $@

$(TEST_PAYLOAD): $(TEST_GEN_TARGET)
	@echo [GEN] Generating Test Payload...
	$(TEST_GEN_TARGET)

copy_dlls:
	@if exist "$(VCPKG_BIN_DIR)\*.dll" ( \
		echo [COPY] Copying DLLs from $(VCPKG_BIN_DIR)... & \
		copy /Y "$(VCPKG_BIN_DIR)\*.dll" "$(BUILD_DIR)" >nul \
	)
	@if exist "libs\*.dll" ( \
		echo [COPY] Copying DLLs from libs... & \
		copy /Y "libs\*.dll" "$(BUILD_DIR)" >nul \
	)

clean:
	@if exist $(BUILD_DIR) rmdir /s /q $(BUILD_DIR)
	@if exist $(TEST_GEN_TARGET) del $(TEST_GEN_TARGET)
	@if exist $(TEST_PAYLOAD) del $(TEST_PAYLOAD)
	@echo Cleaned.

# Note: The Kernel Driver (ContainerVM.sys) must be built with WDK/MSVC.
# This Makefile only handles User Mode components.
.PHONY: all dirs cli dashboard tests clean
