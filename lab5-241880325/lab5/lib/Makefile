CC = gcc
AR = ar
# If you are using macOS with Apple Silicon, comment out the lines above and uncomment the x86_64-elf-* lines below.
# CC = x86_64-elf-gcc
# AR = x86_64-elf-ar

CFLAGS = -m32 -march=i386 -static \
	 -fno-builtin -fno-stack-protector -fno-omit-frame-pointer \
	 -Wall -Werror -O2 -g

CFILES = $(shell find ./ -name "*.c")
ASMFILES = $(shell find ./ -name "*.asm")
OBJS = $(CFILES:.c=.o) $(ASMFILES:.asm=.o)

myos.lib: $(OBJS)
	$(AR) rcs myos.lib $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.asm
	nasm -f elf32 $< -o $@

clean:
	find . -name "*.o" -delete
	rm -rf myos.lib
