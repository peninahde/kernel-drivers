obj-m += ringbuf.o

KDIR ?= $(HOME)/linux
SHARE ?= $(HOME)/qemu-guest/share

all:
	$(MAKE) -C $(KDIR) M=$(PWD) ARCH=arm64 modules

install: all
	cp ringbuf.ko $(SHARE)/

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) ARCH=arm64 clean

.PHONY: all install clean
