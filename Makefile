# Manual build:  make            (for the running kernel)
#                make KVER=6.12.47+rpt-rpi-v8
# DKMS passes KVER/KDIR itself (see dkms.conf).
KVER ?= $(shell uname -r)
KDIR ?= /lib/modules/$(KVER)/build

all: modules

modules:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules

# Does not need kernel headers, so it also works under older DKMS defaults
clean:
	rm -rf *.o *.ko *.mod *.mod.c .*.cmd .*.d Module.symvers modules.order .tmp_versions

.PHONY: all modules clean
