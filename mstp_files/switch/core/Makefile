#  Name         : Makefile
#  Version      : V1.00
#  Author       : King.Zhu
#  Time         : 2018.03.13
#  Description  : Makefile for lib
#  Modification : 

TOP_DIR       = $(shell pwd)/..
MOD_DIR           = $(shell pwd)
MOD_NAME          = libswitch
PRJ_ROOT_DIR         ?= $(shell pwd)
PRJ_LIB_DIR          ?= $(shell pwd)
PRJ_OBJ_DIR          ?= $(TOP_DIR)/build/obj

include $(PRJ_ROOT_DIR)/make/Make.config

#  Create some dependency directory 
MOD_OBJ_DIR       := $(PRJ_OBJ_DIR)/$(MOD_NAME)
MOD_LIB_DIR       := $(PRJ_LIB_DIR)
$(shell mkdir -p $(MOD_OBJ_DIR) $(MOD_LIB_DIR) $(PRJ_FW_BIN))

MOD_OBJS          := $(subst .c,.o,$(wildcard $(MOD_DIR)/*.c))
MOD_DEPS          := $(MOD_OBJS:$(MOD_DIR)/%=$(MOD_OBJ_DIR)/%)

INCLUDE_DIRS         := $(PRJ_ROOT_DIR)/include ../include $(APP_DIR)/include $(APP_DIR)/include/igmp $(SWSDK_DIR)/include $(APP_DIR)/include/mld $(APP_DIR)/include/dhcp $(APP_DIR)/lib/dhcp/dhcp-4.4.1/bind/include $(APP_DIR)/lib/dhcp/dhcp-4.4.1/bind/bind-9.11.2-P1/lib/isc/include $(APP_DIR)/lib/dhcp/dhcp-4.4.1/bind/bind-9.11.2-P1/lib/isc/unix/include $(APP_DIR)/lib/dhcp/dhcp-4.4.1/bind/bind-9.11.2-P1/lib/irs/include appl/lib/dhcp/dhcp-4.4.1/bind/bind-9.11.2-P1/lib/dns/include appl/lib/dhcp/dhcp-4.4.1/bind/bind-9.11.2-P1/lib/isccfg/include

#INCLUDE_DIRS                    := $(MOD_DIR)/../include
INCLUDE_LIBS         := 

#CPPFLAGS    += -O2 -DLINUX -D__LINUX__ -DUNIX $(addprefix -I,$(include_dirs))
CPPFLAGS       += -DHAVE_TYPE -DHAVE_CONFIG_H -DHAVE_STRNDUP -D_REENTRANT -DLINUX -DSOURCE_CHECK_LIBAPPL -DNO_BCM_5690_A0 -DNO_BCM_5670_A0 -DNO_BCM_5673_A0 -DNO_BCM_5674_A0 -DNO_BCM_5665_A0 -DNO_BCM_5665_B0 -DNO_BCM_5650_C0 -DNO_BCM_5695_A0 -DNO_BCM_56601_A0 -DNO_BCM_56601_B0 -DNO_BCM_56601_C0 -DNO_BCM_56602_A0 -DNO_BCM_56602_B0 -DNO_BCM_56602_C0 -DSYS_BE_PIO=0 -DSYS_BE_PACKET=1 -DSYS_BE_OTHER=0 -DBE_HOST=1 -DIPROC_CMICD -DBCM_PLATFORM_STRING=\"IPROC_CMICD\" -DNO_BCM_5675_A0 -DNO_BCM_56504_A0 -DNO_BCM_56504_B0 -DNO_BCM_56314_A0 -DNO_BCM_56112_A0 -DNO_BCM_56304_B0 -DNO_BCM_56102_A0 -DNO_BCM_56580_A0 -DNO_BCM_56700_A0 -DNO_BCM_56800_A0 -DNO_BCM_56218_A0 -DNO_BCM_56514_A0 -DNO_BCM_56624_A0 -DNO_BCM_56680_A0 -DNO_BCM_56224_A0 -DNO_BCM_56224_B0 -DNO_BCM_56820_A0 -DNO_BCM_53314_A0 -DNO_BCM_56725_A0 -DNO_BCM_56624_B0 -DNO_BCM_56680_B0 -DNO_BCM_56634_A0 -DNO_BCM_56634_B0 -DNO_BCM_56524_A0 -DNO_BCM_56524_B0 -DNO_BCM_56685_A0 -DNO_BCM_56685_B0 -DNO_BCM_56334_A0 -DNO_BCM_56334_B0 -DNO_BCM_56840_B0 -DNO_BCM_56142_A0 -DNO_BCM_53324_A0 -DNO_BCM_88732_A0 -DNO_BCM_56440_B0 -DNO_BCM_53314_A0 -DNO_BCM_56640_A0 -DNO_BCM_56850_A0 -DNO_BCM_56450_A0 -DNO_BCM_56450_B0 -DNO_BCM_56340_A0 -DNO_BCM_56150_A0  -DINCLUDE_L3  -DINCLUDE_I2C  -DINCLUDE_MEM_SCAN  -DINCLUDE_EDITLINE  -DINCLUDE_BCM_SAL_PROFILE  -DINCLUDE_KNET  -DBCM_ESW_SUPPORT -DINCLUDE_I2C  -DINCLUDE_PHY_5464  -DINCLUDE_PHY_SERDES -DINCLUDE_LONGREACH -DNO_BCM_88732_A0 -DBE_HOST=1 -D__BSD_SOURCE -DUNIX   

CFLAGS               += $(addprefix -I,$(INCLUDE_DIRS)) $(APP_CFLAGS)
LIBS_FLAGS           := -Wl,--start-group $(INCLUDE_LIBS) -Wl,--end-group

LDFLAGS        := -L$(MOD_LIB_DIR) -lipc -lcommon -lalarmcore -lrstp -lmstp -lrt -ljson-c -lcrypt -lpthread -ldns -lirs -lisc -lisccfg -lomapi -ldhcp

#  Pattern matching rules: 
$(MOD_OBJ_DIR)/%.o:$(MOD_DIR)/%.c Makefile
	$(CC) -c $(CFLAGS) $(CPPFLAGS) -g -o $@ $<
    
    
#switch app as a process
#all: $(PRJ_FW_BIN)/$(MOD_NAME)
#
#$(PRJ_FW_BIN)/$(MOD_NAME):$(MOD_DEPS)
#    $(CC) $(MOD_DEPS) $(LIBS_FLAGS)  $(LDFLAGS) -o $@
#clean: 
#    rm -rf $(MOD_OBJ_DIR)
#    rm -rf $(PRJ_FW_BIN)/$(MOD_NAME)

#switch as a archive
all: $(MOD_LIB_DIR)/$(MOD_NAME).a

$(MOD_LIB_DIR)/$(MOD_NAME).a:$(MOD_DEPS)
	$(AR) $(ARFLAGS) $(MOD_LIB_DIR)/$(MOD_NAME).a $(MOD_DEPS)

clean: 
	rm -rf $(MOD_OBJ_DIR)
	rm -rf $(MOD_LIB_DIR)/$(MOD_NAME).a

