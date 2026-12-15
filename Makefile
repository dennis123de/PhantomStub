# PhantomStub Makefile
# Targets: host, host-test, qnx-aarch64le, qnx-x86_64, clean

CC_HOST ?= gcc
QCC     ?= qcc

CFLAGS_COMMON := -std=c11 -Wall -Wextra -Werror -pedantic -Iinclude -Ithird_party/cjson
CFLAGS_HOST   := $(CFLAGS_COMMON) -O2 -DPHANTOMSTUB_HOST=1
CFLAGS_QNX    := -lang-c -std=c11 -Wall -Wextra -Werror -Iinclude -Ithird_party/cjson -O2 -DPHANTOMSTUB_QNX=1

BUILD_DIR := build

CORE_SRCS := $(wildcard src/core/*.c)
MOCK_SRCS := $(wildcard src/host_mock/*.c)
QNX_SRCS  := $(filter-out src/qnx/hello_resmgr.c src/qnx/proxy.c,$(wildcard src/qnx/*.c))
CLI_SRCS  := src/cli/main.c
CJSON_SRCS := $(wildcard third_party/cjson/*.c)

HOST_LIB_SRCS := $(CORE_SRCS) $(MOCK_SRCS) $(CJSON_SRCS) src/cli/cli.c
QNX_LIB_SRCS  := $(CORE_SRCS) $(QNX_SRCS) $(CJSON_SRCS) src/cli/cli.c

TEST_SRCS := $(wildcard tests/unit/*.c)

.PHONY: all host host-test qnx-aarch64le qnx-x86_64 qnx-hello-aarch64le qnx-hello-x86_64 qnx-multiclient-aarch64le qnx-multiclient-x86_64 qnx-demo-aarch64le qnx-demo-x86_64 clean help

all: host

help:
	@echo "PhantomStub build targets:"
	@echo "  host            Build CLI stub for Linux host (gcc, -std=c11)"
	@echo "  host-test       Build and run unit tests on Linux host"
	@echo "  qnx-aarch64le   Cross-compile for QNX SDP 8.0 aarch64le (qcc)"
	@echo "  qnx-x86_64      Cross-compile for QNX SDP 8.0 x86_64 (qcc)"
	@echo "  qnx-hello-aarch64le  Build the /dev/phantom_hello smoke test for aarch64le"
	@echo "  qnx-hello-x86_64     Build the /dev/phantom_hello smoke test for x86_64"
	@echo "  qnx-multiclient-aarch64le  Build the QNX concurrent-client check for aarch64le"
	@echo "  qnx-multiclient-x86_64     Build the QNX concurrent-client check for x86_64"
	@echo "  qnx-demo-aarch64le Build the scenario-driven sensor demo for aarch64le"
	@echo "  qnx-demo-x86_64    Build the scenario-driven sensor demo for x86_64"
	@echo "  clean           Remove build directory"

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

host: $(BUILD_DIR)
	$(CC_HOST) $(CFLAGS_HOST) $(HOST_LIB_SRCS) $(CLI_SRCS) -o $(BUILD_DIR)/phantomstub -lm
	$(CC_HOST) $(CFLAGS_HOST) demo/demo_target/demo_target.c demo/demo_target/main.c -o $(BUILD_DIR)/demo_target -lm
	$(CC_HOST) $(CFLAGS_HOST) $(CORE_SRCS) $(MOCK_SRCS) $(CJSON_SRCS) demo/demo_target/demo_target.c demo/demo_target/scenario_demo.c -o $(BUILD_DIR)/demo_scenario -lm

host-test: $(BUILD_DIR)
	$(CC_HOST) $(CFLAGS_HOST) $(HOST_LIB_SRCS) $(TEST_SRCS) demo/demo_target/demo_target.c -o $(BUILD_DIR)/phantomstub_tests -lm
	./$(BUILD_DIR)/phantomstub_tests

qnx-aarch64le: $(BUILD_DIR)
	$(QCC) -Vgcc_ntoaarch64le $(CFLAGS_QNX) $(QNX_LIB_SRCS) $(CLI_SRCS) -o $(BUILD_DIR)/phantomstub_aarch64le -lm

qnx-x86_64: $(BUILD_DIR)
	$(QCC) -Vgcc_ntox86_64 $(CFLAGS_QNX) $(QNX_LIB_SRCS) $(CLI_SRCS) -o $(BUILD_DIR)/phantomstub_x86_64 -lm

qnx-hello-aarch64le: $(BUILD_DIR)
	$(QCC) -Vgcc_ntoaarch64le $(CFLAGS_QNX) src/qnx/hello_resmgr.c -o $(BUILD_DIR)/phantom_hello_aarch64le

qnx-hello-x86_64: $(BUILD_DIR)
	$(QCC) -Vgcc_ntox86_64 $(CFLAGS_QNX) src/qnx/hello_resmgr.c -o $(BUILD_DIR)/phantom_hello_x86_64

qnx-multiclient-aarch64le: $(BUILD_DIR)
	$(QCC) -Vgcc_ntoaarch64le $(CFLAGS_QNX) tools/qnx_multiclient.c -o $(BUILD_DIR)/qnx_multiclient_aarch64le -pthread

qnx-multiclient-x86_64: $(BUILD_DIR)
	$(QCC) -Vgcc_ntox86_64 $(CFLAGS_QNX) tools/qnx_multiclient.c -o $(BUILD_DIR)/qnx_multiclient_x86_64 -pthread

qnx-demo-aarch64le: $(BUILD_DIR)
	$(QCC) -Vgcc_ntoaarch64le $(CFLAGS_QNX) $(QNX_LIB_SRCS) demo/demo_target/demo_target.c demo/demo_target/scenario_demo.c -o $(BUILD_DIR)/demo_scenario_aarch64le -lm

qnx-demo-x86_64: $(BUILD_DIR)
	$(QCC) -Vgcc_ntox86_64 $(CFLAGS_QNX) $(QNX_LIB_SRCS) demo/demo_target/demo_target.c demo/demo_target/scenario_demo.c -o $(BUILD_DIR)/demo_scenario_x86_64 -lm

clean:
	rm -rf $(BUILD_DIR)
