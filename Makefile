MAKEFLAGS += --quiet

#// Support for POSIX and VXWORKS, set buildsettings and config first!
 .EXPORT_ALL_VARIABLES:
# Check if configuration is present
ifeq (config/config.mk,$(wildcard config/config.mk)) 
# load target specific configuration
include config/config.mk
endif

include rules.mk

MD = mkdir -p
	
CFLAGS += -D$(TARGET_OS)

#overwrite this via make call param
BUILD = bld/

# Set paths
INCPATH += -I trdp/src/api
VOS_PATH += -I trdp/src/vos/$(TARGET_VOS)
VOS_INCPATH += -I trdp/src/vos/api -I src/common

MODBUS_INC = -I /home/bacancy/development/modbus/include/modbus/

INCLUDES = $(INCPATH) $(VOS_INCPATH) $(VOS_PATH) $(MODBUS_INC)

#Lib paths
LIBPATH += /home/bacancy/development/lib

# Set LDFLAGS
LDFLAGS += -L$(LIBPATH)


# Enable / disable MD Support
# by default MD_SUPPORT is always enabled (in current state)
ifeq ($(MD_SUPPORT),0)
	CFLAGS += -DMD_SUPPORT=0
else
	TRDP_OBJS += trdp_mdcom.o
	TRDP_OBJS += tlm_if.o
	CFLAGS += -DMD_SUPPORT=1
endif

ifeq ($(DEBUG), TRUE)
	OUTDIR    = $(BUILD)/$(ARCH)-dbg
	OUTDIR_HP = $(BUILD)/$(ARCH)-hp-dbg
else
	OUTDIR    = $(BUILD)/$(ARCH)-rel
	OUTDIR_HP = $(BUILD)/$(ARCH)-hp-rel
endif

# Enable / Disable realtime scheduling (posix only)
ifeq ($(RT_THREADS), 1)
CFLAGS += -DRT_THREADS
endif

#Enable / disable Debug
ifeq ($(DEBUG),TRUE)
	CFLAGS += -g3 -O -DDEBUG
	LDFLAGS += -g3
	# Display the strip command and do not execute it
	STRIP = @$(ECHO) "do NOT strip: "
else
	CFLAGS += -Os  -DNO_DEBUG
endif



ifeq ($(MD_SUPPORT),1)
ifeq ($(SOA_SUPPORT),1)
	TRDP_OPT_OBJS   += tau_so_if.o
	CFLAGS += -DSOA_SUPPORT
#	Option: Building with service orientation support!
endif
endif

# Do a full build
ifeq ($(FULL_BUILD), 1)
	TRDP_OBJS += $(TRDP_OPT_OBJS)
endif

# this is a quite fragile method to determine the library version
SRC_VER_MAJ := $(word 3, $(shell grep define trdp/src/common/trdp_private.h | grep TRDP_VERSION))
SRC_VER_REL := $(word 3, $(shell grep define trdp/src/common/trdp_private.h | grep TRDP_RELEASE ))
SRC_VER = $(SRC_VER_MAJ).$(SRC_VER_REL)

TARGETS += test

all:    $(TARGETS)
.PHONY: all clean


outdir:
	@mkdir -p $(OUTDIR)
	@mkdir -p $(OUTDIR_HP)


test:	outdir $(OUTDIR)/main 

%_config:
	cp -f config/$@ config/config.mk
	
$(OUTDIR)/%.o: %.c trdp_if_light.h trdp_types.h vos_types.h vos_sock.h   | $(OUTDIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@	
	
$(OUTDIR_HP)/%.o: %.c trdp_if_light.h trdp_types.h vos_types.h vos_sock.h   | $(OUTDIR_HP)
	$(CC) $(CFLAGS) $(INCLUDES) -DHIGH_PERF_INDEXED -c $< -o $@	
	
	
$(OUTDIR)/main:  main/main.c modbus/modbus.c trdp/trdp.c
			@$(ECHO) ' ### Building application $(@F)'
			$(CC) main/main.c  modbus/modbus.c trdp/trdp.c \
			    -ltrdp -lmodbus\
			    $(LDFLAGS) $(CFLAGS) $(INCLUDES) -I modbus -I trdp -I common\
			    $(LDLIBS) \
			    -o $@
			@$(STRIP) $@	
			
			
clean:
	-$(RM) -r $(OUTDIR) $(OUTDIR_HP)

unconfig:
	-$(RM) config/config.mk			

