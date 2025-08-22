#DESCRIPTION: Config file to make TRDP for Digi ConnectCore MP133 with Yocto
# AUTHOR: Modified for Digi CCMP133 by Shivam J.

# The yocto directory must be set/exported as environment variable
# Example: export YOCTO_DIR=/home/youruser/ccmp1-build-dey

TCPATH = /home/bacancy/toolchain/sysroots/x86_64-deysdk-linux/usr/bin/arm-dey-linux-gnueabi/

# Use the correct architecture name from sysroots (check under tmp/sysroots/)
ARCH = cortexa7t2hf-neon-vfpv4-dey-linux-gnueabi

# Target OS
TARGET_VOS = posix
TARGET_OS = LINUX

# Toolchain prefix (you can find this under $(TCPATH))
TCPREFIX = arm-dey-linux-gnueabi-
TCPOSTFIX =

# Doxygen optional
DOXYPATH = /usr/local/bin/

# CFLAGS
CFLAGS += --sysroot=/home/bacancy/toolchain/sysroots/$(ARCH)
CFLAGS += -Wall -Wno-unknown-pragmas -Wno-format -fstrength-reduce -fno-builtin -fsigned-char
CFLAGS += -pthread -fPIC -D_GNU_SOURCE -DPOSIX -mfloat-abi=hard
CFLAGS += -mfpu=neon -mfloat-abi=hard
CXXFLAGS += -mfpu=neon -mfloat-abi=hard

# LDFLAGS
LDFLAGS += -lrt -mfloat-abi=hard

# Lint include (adjust if needed)
LINT_SYSINCLUDE_DIRECTIVES = -i ./src/vos/posix -wlib 0 -DL_ENDIAN

