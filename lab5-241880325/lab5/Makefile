QEMU = qemu-system-i386

help:
	@echo "Available targets:"
	@echo "  make os.img   - Build the OS image"
	@echo "  make run      - Run OS in QEMU"
	@echo "  make bochs    - Run OS in Bochs (Strict segment checks)"
	@echo "  make debug    - Run OS with GDB debugging support (GUI mode)"
	@echo "  make clean    - Remove build artifacts"
	@echo "  make help     - Show this help message"

os.img: bootloader/bootloader.bin kernel/kernel.bin app/app.bin fat_tool/fat_tool
	@./fat_tool/fat_tool create os.img
	@./fat_tool/fat_tool mkdir os.img /bin
	@./fat_tool/fat_tool mkdir os.img /data
	@./fat_tool/fat_tool import os.img kernel/kernel.bin /KERNEL.BIN
	@./fat_tool/fat_tool import os.img app/app.bin /bin/app.bin
	@./fat_tool/fat_tool import os.img test.txt /data/test.txt
	@# Overwrite the first sector with our bootloader (which includes the matching BPB)
	@dd if=bootloader/bootloader.bin of=os.img conv=notrunc 2>/dev/null
	@echo "OK: os.img created with FAT12 filesystem."

bootloader/bootloader.bin:
	@cd bootloader; make

kernel/kernel.bin:
	@cd kernel; make

app/app.bin:
	@cd app; make

fat_tool/fat_tool:
	@cd fat_tool; make

run: os.img
	$(QEMU) -drive format=raw,file=os.img -rtc base=localtime -serial stdio

bochs: os.img
	bochs -f bochsrc -q

debug: os.img
	$(QEMU) -drive format=raw,file=os.img -s -monitor stdio -rtc base=localtime

clean:
	@cd fat_tool; make clean
	@cd bootloader; make clean
	@cd kernel; make clean
	@cd app; make clean
	rm -f os.img
	rm -f bochsout.txt
