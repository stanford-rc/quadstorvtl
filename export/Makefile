# Changes after QUADStor VTL 2.2.16 (see ChangeLog):
# 2026-12-01 The Board of Trustees of the Leland Stanford Junior University

#
# linux 2.6 series Makefile

ifeq ($(KDIR),)
	KDIR ?= /lib/modules/$(shell uname -r)/build
endif

PWD	:= $(shell pwd)

ifeq ($(QUADSTOR_ROOT),)
	QUADSTOR_ROOT := /quadstorvtl/quadstor
endif

ifneq ($(KERNELRELEASE),)

obj-m   += vtlcore.o vtldev.o

vtldev-objs := ldev_linux.o devq.o

vtlcore-objs := core_linux.o corelib.o

EXTRA_CFLAGS += -I. -DLINUX -DEXPORT_SYMTAB -I$(KDIR)/drivers/scsi -I$(QUADSTOR_ROOT)/common -I$(QUADSTOR_ROOT)/export

EXTRA_CFLAGS += -g
#EXTRA_CFLAGS += -O2

#EXTRA_CFLAGS += -DENABLE_STATS

else
default:
	cp $(QUADSTOR_ROOT)/lib/modules/corelib.o $(PWD)
	# modpost reads every object's .cmd file for the CRCs of the symbols it
	# exports. corelib.o is built without kernel headers by core/build.sh and
	# exports none, so its .cmd file is empty.
	echo '# corelib.o: prebuilt by core/build.sh, exports no symbols' > $(PWD)/.corelib.o.cmd
	$(MAKE) -C $(KDIR) M=$(PWD) modules
#	strip --strip-debug *.ko
#	strip --strip-unneeded *.ko
endif

clean:
	rm -rf *.o *.ko .*.cmd *.mod.c .tmp_versions Module.symvers .*.o.d Module.* rm *.unsigned modules.order
clobber: clean

install:
