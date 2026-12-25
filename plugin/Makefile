TOOLCHAIN ?= $(GOLDHEN_SDK)
CC := clang
LD := ld.lld

TARGET := UniversalScreenRec.prx
SRCS := screenrec_plugin.c ../capture/capture_engine.c ../capture/usr_ipc.c
OBJS := $(SRCS:.c=.o)

CFLAGS := --target=x86_64-pc-freebsd12-elf -fPIC -O2 -Wall -Wextra \
          -I$(TOOLCHAIN)/include -I../capture
LDFLAGS := -m elf_x86_64 -pie --script $(TOOLCHAIN)/linker.x \
           -L$(TOOLCHAIN)/lib -lGoldHEN_Hook -lScePad -lSceSysUtil -lkernel -lc

all: $(TARGET)

$(TARGET): $(OBJS)
	$(LD) $(LDFLAGS) -o $(TARGET) $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
