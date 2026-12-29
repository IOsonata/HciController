# Native USB additions layered over the existing host-test Makefile.
# GNU make loads GNUmakefile before Makefile, so `make -C tests run` keeps the
# existing suite and adds the native HCI USB targets without duplicating it.
#
# GCC/Clang versions released before the final C++23 option spelling use
# `gnu++2b` for the same language generation. Require C++23, but accept either
# compiler spelling so the host release gate does not require a compiler update
# only for the renamed -std option.
CXX ?= c++
HCI_CXX23_STD := $(shell \
	if printf '' | $(CXX) -x c++ -std=gnu++23 -fsyntax-only - >/dev/null 2>&1; then \
		printf '%s' 'gnu++23'; \
	elif printf '' | $(CXX) -x c++ -std=gnu++2b -fsyntax-only - >/dev/null 2>&1; then \
		printf '%s' 'gnu++2b'; \
	fi)

ifeq ($(strip $(HCI_CXX23_STD)),)
$(error $(CXX) does not support GNU C++23 (-std=gnu++23 or -std=gnu++2b))
endif

CXXFLAGS ?= -std=$(HCI_CXX23_STD) -O0 -g3 -Wall -Wextra -Werror -Wshadow -Wundef
HCI_CLASS_MEMACCESS_FLAG := $(shell \
	printf '' | $(CXX) -x c++ -Werror -Wno-error=class-memaccess \
	-fsyntax-only - >/dev/null 2>&1 && printf '%s' '-Wno-error=class-memaccess')
CXXFLAGS += $(HCI_CLASS_MEMACCESS_FLAG)

include Makefile

MOCK_INCLUDES := -I$(IOSONATA_ROOT)/tests/usb/hostport $(MOCK_INCLUDES)
MOCK_INCLUDES += -I$(IOSONATA_ROOT)/ARM/Nordic/include

# Compile the shared vector too: a private POWER_CLOCK_IRQHandler in the
# target would otherwise pass host tests and fail the firmware link.
hci_nrf52840_usb_SRC += $(IOSONATA_ROOT)/ARM/Nordic/nRF52/src/power_clock_irq_nrf52.cpp

# hci_usb_test compiles the real IOsonata USB stack. Put IOsonata's public
# headers before HciController's generic host stubs so device_intrf.h and the
# USB class hierarchy come from the same mainline source set being tested.
HCI_USB_MOCK_INCLUDES := -I$(IOSONATA_ROOT)/tests/usb/hostport \
                         -I$(IOSONATA_ROOT)/include \
                         -I$(STUBS)/sdc -I$(STUBS) -I$(IOSONATA) \
                         -I$(ROOT)/include
$(BUILD_DIR)/hci_usb_test: MOCK_INCLUDES := $(HCI_USB_MOCK_INCLUDES)

# Focused integration targets compile IOsonata device_intrf.cpp, which contains
# a GNU C++ variable-length array. Keep that dependency diagnostic visible, but
# do not promote it to an HciController host-test failure.
$(HCI_TRACE_TARGET): CXXFLAGS += -Wno-error=vla
$(BUILD_DIR)/hci_usb_test: CXXFLAGS += -Wno-error=vla
USB_DESC_OBJ := $(BUILD_DIR)/usb_descriptors_test.o

TESTS += hci_usb hci_controller_invalid_host \
         hci_controller_local_commands
hci_usb_SRC := $(IOSONATA_ROOT)/src/bluetooth/bt_hci_usb.cpp \
               $(IOSONATA_ROOT)/src/usb/usb.cpp \
               $(IOSONATA_ROOT)/src/usb/usbd_epalloc.cpp \
               $(IOSONATA_ROOT)/src/usb/usb_intrf.cpp \
               $(IOSONATA_ROOT)/src/usb/usb_iso.cpp \
               $(IOSONATA_ROOT)/src/usb/usbd_cdc.cpp \
               $(IOSONATA_ROOT)/src/usb/usbd_cdc_desc.cpp \
               $(IOSONATA_ROOT)/src/app_evt_handler.cpp \
               $(IOSONATA_ROOT)/src/app_run.cpp \
               $(IOSONATA_ROOT)/src/device_intrf.cpp \
               $(USB_DESC_OBJ) \
               $(CFIFO_OBJ)
HCI_USB_HEADERS := $(IOSONATA_ROOT)/include/device_intrf.h \
                   $(IOSONATA_ROOT)/include/bluetooth/bt_hci_usb.h \
                   $(IOSONATA_ROOT)/include/usb/usb.h \
                   $(IOSONATA_ROOT)/include/usb/usb_def.h \
                   $(IOSONATA_ROOT)/include/usb/usb_intrf.h \
                   $(IOSONATA_ROOT)/include/usb/usb_iso.h \
                   $(IOSONATA_ROOT)/include/usb/usbd_cdc.h \
                   $(IOSONATA_ROOT)/include/usb/usbd_epalloc.h
$(BUILD_DIR)/hci_usb_test: $(HCI_USB_HEADERS)

# This integration fixture includes hci_host_usb.cpp to exercise its actual class
# setup and RTOS queue. Discard only unrelated application/radio entry points.
ifeq ($(shell uname -s),Darwin)
HCI_USB_GC_LDFLAGS := -Wl,-dead_strip
else
HCI_USB_GC_LDFLAGS := -Wl,--gc-sections
endif
$(BUILD_DIR)/hci_usb_test: $(SRC)/hci_host_usb.cpp $(UNIT)/hci_usb_test.cpp \
                         $(hci_usb_SRC) $(COMMON_SRC) $(HEADERS) | check-root
	@mkdir -p $(dir $@)
	$(CXX) $(MOCK_INCLUDES) $(MOCK_DEFINES) -DHCI_TRACE=0 $(CXXFLAGS) \
	  -ffunction-sections -fdata-sections $(HCI_USB_GC_LDFLAGS) \
	  $(UNIT)/hci_usb_test.cpp $(hci_usb_SRC) $(COMMON_SRC) -o $@

hci_controller_invalid_host_SRC := $(SRC)/hci_controller.cpp \
                                   $(SRC)/hci_intrf_transport.cpp \
                                   $(SRC)/hci_h4.cpp
hci_controller_local_commands_SRC := $(SRC)/hci_controller.cpp \
                                     $(SRC)/hci_intrf_transport.cpp \
                                     $(SRC)/hci_h4.cpp
TARGETS += $(BUILD_DIR)/hci_usb_test \
           $(BUILD_DIR)/hci_controller_invalid_host_test \
           $(BUILD_DIR)/hci_controller_local_commands_test

# The I-SYST vendor commands over the IOsonata software engines and
# micro-ecc, the same code the targets link from the IOsonata library.
UECC_OBJ := $(BUILD_DIR)/uECC.o
# crypto_softsha256.cpp sends SHA-1 requests to crypto_softsha1.cpp, which
# sits on the C core in isha1.c.
ISHA1_OBJ := $(BUILD_DIR)/isha1.o
UECC_DEFINES := -DuECC_ENABLE_VLI_API -DuECC_SUPPORTS_secp256r1=1 \
                -DuECC_SUPPORT_COMPRESSED_POINT=0 -DuECC_OPTIMIZATION_LEVEL=2
hci_vendor_SRC := $(SRC)/hci_vendor.cpp $(SRC)/hci_vendor_crypto.cpp \
                  $(SRC)/hci_controller.cpp \
                  $(SRC)/hci_intrf_transport.cpp \
                  $(SRC)/hci_h4.cpp \
                  $(IOSONATA_ROOT)/src/crypto/crypto.cpp \
                  $(IOSONATA_ROOT)/src/crypto/crypto_default.cpp \
                  $(IOSONATA_ROOT)/src/crypto/crypto_aes_soft.cpp \
                  $(IOSONATA_ROOT)/src/crypto/crypto_aes_modes.cpp \
                  $(IOSONATA_ROOT)/src/crypto/crypto_softrng.cpp \
                  $(IOSONATA_ROOT)/src/crypto/crypto_softsha1.cpp \
                  $(IOSONATA_ROOT)/src/crypto/crypto_softsha256.cpp \
                  $(IOSONATA_ROOT)/src/crypto/crypto_uecc.cpp \
                  $(IOSONATA_ROOT)/src/crypto/crypto_p256.cpp \
                  $(IOSONATA_ROOT)/src/device.cpp \
                  $(UECC_OBJ) \
                  $(ISHA1_OBJ)
$(BUILD_DIR)/hci_vendor_test: MOCK_INCLUDES += -I$(IOSONATA_ROOT)/micro-ecc $(UECC_DEFINES)
$(BUILD_DIR)/hci_vendor_test: CXXFLAGS += -Wno-error=undef
TESTS += hci_vendor
TARGETS += $(BUILD_DIR)/hci_vendor_test

$(UECC_OBJ): $(IOSONATA_ROOT)/micro-ecc/uECC.c | check-root
	@mkdir -p $(dir $@)
	$(CC) -I$(IOSONATA_ROOT)/micro-ecc $(UECC_DEFINES) -std=gnu17 -O2 -g -c $< -o $@

$(ISHA1_OBJ): $(IOSONATA_ROOT)/src/isha1.c $(IOSONATA_ROOT)/include/isha1.h \
              | check-root
	@mkdir -p $(dir $@)
	$(CC) -I$(IOSONATA_ROOT)/include $(CFLAGS) -c $< -o $@

$(USB_DESC_OBJ): $(SRC)/usb_descriptors.c $(ROOT)/include/hci_usb.h \
                 $(IOSONATA_ROOT)/include/bluetooth/bt_hci_usb.h | check-root
	@mkdir -p $(dir $@)
	$(CC) -I$(STUBS)/nrfficr $(MOCK_INCLUDES) $(MOCK_DEFINES) $(CFLAGS) \
	  -c $< -o $@

.PHONY: check-hci-transport check-python-api check-native-usb-review \
        check-counter-schema check-harness-layout check-mode-policy \
        check-cis-retry

check-hci-transport:
	@command -v $(PYTHON) >/dev/null 2>&1 || { \
	  echo "[TEST] hci_transport_test.py skipped, no $(PYTHON)"; exit 0; }
	@echo "[TEST] hci_transport_test.py"
	@$(PYTHON) $(THIS_DIR)/harness/hcicontroller/hci_transport_test.py

check-python-api:
	@command -v $(PYTHON) >/dev/null 2>&1 || { \
	  echo "[TEST] python_api_test.py skipped, no $(PYTHON)"; exit 0; }
	@echo "[TEST] python_api_test.py"
	@$(PYTHON) $(THIS_DIR)/harness/hcicontroller/python_api_test.py

check-native-usb-review:
	@command -v $(PYTHON) >/dev/null 2>&1 || { \
	  echo "[TEST] native_usb_review_regressions.py skipped, no $(PYTHON)"; exit 0; }
	@echo "[TEST] native_usb_review_regressions.py"
	@$(PYTHON) $(THIS_DIR)/native_usb_review_regressions.py $(ROOT)

check-counter-schema:
	@command -v $(PYTHON) >/dev/null 2>&1 || { \
	  echo "[TEST] counter_schema.py skipped, no $(PYTHON)"; exit 0; }
	@echo "[TEST] counter_schema.py"
	@$(PYTHON) $(THIS_DIR)/counter_schema.py $(ROOT)

check-harness-layout:
	@command -v $(PYTHON) >/dev/null 2>&1 || { \
	  echo "[TEST] harness_layout.py skipped, no $(PYTHON)"; exit 0; }
	@echo "[TEST] harness_layout.py"
	@$(PYTHON) $(THIS_DIR)/harness_layout.py $(ROOT)

check-mode-policy:
	@command -v $(PYTHON) >/dev/null 2>&1 || { \
	  echo "[TEST] mode_policy.py skipped, no $(PYTHON)"; exit 0; }
	@echo "[TEST] mode_policy.py"
	@$(PYTHON) $(THIS_DIR)/mode_policy.py $(ROOT)

# These two import the serial transport, so they need pyserial. One shell
# command each: an "exit 0" on a recipe line of its own ends only that line.
check-cis-retry:
	@if ! command -v $(PYTHON) >/dev/null 2>&1; then \
	  echo "[TEST] hci_cis_pair_retry_test.py skipped, no $(PYTHON)"; \
	elif ! $(PYTHON) -c "import serial" >/dev/null 2>&1; then \
	  echo "[TEST] hci_cis_pair_retry_test.py skipped, no pyserial package"; \
	else \
	  echo "[TEST] hci_cis_pair_retry_test.py"; \
	  $(PYTHON) $(THIS_DIR)/harness/hcicontroller/hci_cis_pair_retry_test.py; \
	fi

all: $(BUILD_DIR)/hci_usb_test \
     $(BUILD_DIR)/hci_controller_invalid_host_test \
     $(BUILD_DIR)/hci_controller_local_commands_test \
     $(BUILD_DIR)/hci_vendor_test
run: check-hci-transport check-python-api check-native-usb-review \
     check-counter-schema check-harness-layout check-mode-policy \
     check-cis-retry

.PHONY: check-core54
check-core54:
	@if ! $(PYTHON) -c "import serial" >/dev/null 2>&1; then \
	  echo "[TEST] core 5.4 harness tests skipped, no pyserial package"; \
	else \
	  $(PYTHON) $(THIS_DIR)/harness/hcicontroller/hci_core_conditions_test.py && \
	  $(PYTHON) $(THIS_DIR)/harness/hcicontroller/core54_features_test.py; \
	fi

run: check-core54
