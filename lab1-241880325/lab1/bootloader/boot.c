#include "boot.h"

// Physical address to load the app module
#define APP_START 0x10000

// Number of sectors to read
#define SECTOR_COUNT 128

// Boot entry point
void bootMain(void) {
	/* TODO: 循环读取扇区
	 */
	int sector;
	int dest = APP_START;
	for (sector = 1; sector <= SECTOR_COUNT; sector++) {
		readSect((void *)dest, sector);
		dest += 512;
	}
	((void (*)(void))APP_START)();

}
