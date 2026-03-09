#  Name         : Makefile
#  Version      : V1.00
#  Author       : King.Zhu
#  Time         : 2018.03.13
#  Description  : Makefile for lib
#  Modification : 

TOP_DIR       = $(shell pwd)/..
MOD_DIR           = $(shell pwd)
MOD_NAME          = libswbsp
PRJ_ROOT_DIR         ?= $(shell pwd)
PRJ_LIB_DIR          = $(TOP_DIR)/lib
PRJ_OBJ_DIR          = $(TOP_DIR)/build/obj

include $(PRJ_ROOT_DIR)/make/Make.config

#  Create some dependency directory 
MOD_OBJ_DIR       := $(PRJ_OBJ_DIR)/$(MOD_NAME)
MOD_LIB_DIR       := $(PRJ_LIB_DIR)
$(shell mkdir -p $(MOD_OBJ_DIR) $(MOD_LIB_DIR))

MOD_OBJS          := $(subst .c,.o,$(wildcard $(MOD_DIR)/*.c))
MOD_DEPS          := $(MOD_OBJS:$(MOD_DIR)/%=$(MOD_OBJ_DIR)/%)

INCLUDE_DIRS         := $(PRJ_ROOT_DIR)/include $(APP_DIR)/include $(APP_DIR)/include/igmp $(SWSDK_DIR)/include/ $(APP_DIR)/include/mld
#INCLUDE_DIRS                    := $(MOD_DIR)/../include
INCLUDE_LIBS         := 

CFLAGS               += $(addprefix -I,$(INCLUDE_DIRS)) $(APP_CFLAGS)
LIBS_FLAGS           := -Wl,--start-group $(INCLUDE_LIBS) -Wl,--end-group

LDFLAGS        := -Wl,--start-group $(INCLUDE_LIBS) -Wl,--end-group -lpthread

#  Pattern matching rules: 
$(MOD_OBJ_DIR)/%.o:$(MOD_DIR)/%.c Makefile
	$(CC) -c $(CFLAGS)  -o $@ $<

all: $(MOD_LIB_DIR)/$(MOD_NAME).a

$(MOD_LIB_DIR)/$(MOD_NAME).a:$(MOD_DEPS)
	$(AR) $(ARFLAGS) $(MOD_LIB_DIR)/$(MOD_NAME).a $(MOD_DEPS)

clean: 
	rm -rf $(MOD_OBJ_DIR)
	rm -rf $(MOD_LIB_DIR)/$(MOD_NAME).a

