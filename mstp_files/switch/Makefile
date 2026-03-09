SUBDIR := core bsp vty 

.PHONY := subdir clean

subdir:
	@for dir in $(SUBDIR); do $(APP_MAKE) -C $$dir || exit 1;done
clean:
	@for dir in $(SUBDIR); do $(APP_MAKE) clean -C $$dir || exit 1;done
