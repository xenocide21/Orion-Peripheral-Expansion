# Needs libdragon (preview branch): N64_INST=... make
BUILD_DIR = build
include $(N64_INST)/include/n64.mk

N64_CFLAGS += -std=gnu2x -I../../sdk/libopx/include

all: opx-test.z64
.PHONY: all clean

opx-test.z64: N64_ROM_TITLE = "OPX TEST"
$(BUILD_DIR)/opx-test.elf: $(BUILD_DIR)/main.o $(BUILD_DIR)/opx.o

$(BUILD_DIR)/opx.o: ../../sdk/libopx/src/opx.c
	@mkdir -p $(BUILD_DIR)
	$(CC) -c $(N64_CFLAGS) $(CFLAGS) -o $@ $<

clean:
	rm -rf $(BUILD_DIR) *.z64

-include $(wildcard $(BUILD_DIR)/*.d)
