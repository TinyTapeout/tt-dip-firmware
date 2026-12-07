all : flash

TARGET:=tinytapeout_dip
TARGET_MCU:=CH32X035

ADDITIONAL_C_FILES:=lib/ch32fun/extralibs/fsusb.c \
	driver_api.cpp Driver.cpp \
	tinytapeout/settings.c \
	tinytapeout/Globals.cpp \
	tinytapeout/Command.cpp \
	tinytapeout/CommandInterpreter.cpp \
	tinytapeout/USBSerial.cpp \
	tinytapeout/ProjectMux.cpp \
	platform/Clock.cpp \
	platform/IC.cpp \
	platform/Flash.cpp

# C++: run global constructors at startup (ch32fun CPLUSPLUS); no thread-safe
# static guards, exceptions or RTTI
EXTRA_CFLAGS+=-DCPLUSPLUS -fno-builtin-printf -fno-threadsafe-statics -fno-exceptions -fno-rtti
include lib/ch32fun/ch32fun/ch32fun.mk

flash : cv_flash
clean : cv_clean
