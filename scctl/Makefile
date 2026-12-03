# Changes after QUADStor VTL 2.2.16 (see ChangeLog):
# 2026-12-02 The Board of Trustees of the Leland Stanford Junior University

include ../build/rules.mk

CFLAGS += -Wall -I$(QUADSTOR_ROOT)/includes -I$(QUADSTOR_ROOT)/common -I$(QUADSTOR_ROOT)/core -Wl,-rpath=$(QUADSTOR_ROOT)/library/common -Wl,-rpath=$(QUADSTOR_ROOT)/library/client -Wl,-rpath=/quadstorvtl/lib -Wl,-rpath=$(QUADSTOR_ROOT)/library/server

LDLIBS += -L../library/common/ -L../library/client -L../library/server -ltlclnt

ifeq ($(UNAME), FreeBSD)
LIBCAM = -lcam
CAM = cam
endif

all: scctl dbrecover $(CAM) vctl fcconfig vtladm

dbrecover: dbrecover.c
	$(CC) $(CFLAGS) -D_GNU_SOURCE -I../export/ -I../pgsql/include -I../library/server -o dbrecover dbrecover.c $(LDLIBS) $(LIBGEOM) -ltlmsg -ltlsrv

vtladm: vtladm.c
	$(CC) $(CFLAGS) -o vtladm vtladm.c $(LDLIBS) -ltlmsg

cam: cam.c
	$(CC) $(CFLAGS) -o cam cam.c $(LDLIBS) -lcam

install:
	@set -e;
	mkdir -p $(QUADSTOR_INSTALL_ROOT)/bin
	cp -f scctl $(QUADSTOR_INSTALL_ROOT)/bin
	cp -f dbrecover $(QUADSTOR_INSTALL_ROOT)/bin
	if [ -f cam ]; then \
		cp -f cam $(QUADSTOR_INSTALL_ROOT)/bin; \
	fi
	cp -f fcconfig $(QUADSTOR_INSTALL_ROOT)/bin
	cp -f vtladm $(QUADSTOR_INSTALL_ROOT)/bin

clean:
	rm -f *.o scctl vctl cam dbrecover fcconfig vtladm

clobber: clean
