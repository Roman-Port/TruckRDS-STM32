#ifndef INC_CORE_UTIL_FLASH_H_
#define INC_CORE_UTIL_FLASH_H_

#include <stdint.h>

/*
 * Changes properties of flash to remove protections.
 */
void flash_unprotect();

/*
 * Erases the flash. Waits for operation to finish.
 */
void flash_erase();

/*
 * Erases a 4 kB sector.
 * sector: The sector index (NOT the physical address).
 */
void flash_erase_sector(int sector);

/*
 * Reads from the flash.
 * address: Address to read from.
 * result: Output buffer to write into.
 * len: Length to read.
 */
void flash_read(uint32_t address, uint8_t* result, int len);

/*
 * Writes to the flash.
 * address: Address to write to.
 * data: Data to write from.
 * len: Number of bytes to write.
 */
void flash_write(uint32_t address, const uint8_t* data, int len);

/*
 * Utility function, performs a CRC32; Modified from https://web.archive.org/web/20190108202303/http://www.hackersdelight.org/hdcodetxt/crc.c.txt
 * buffer: Buffer to perform actions on
 * len: Length of buffer
 * crcPos: Location where the CRC is stored within the buffer, or -1 to disable. Bytes are subsistuted as 0 at this plus four bytes.
 */
uint32_t flash_calc_crc(uint8_t* buffer, int len, int crcPos);

#endif /* INC_CORE_UTIL_FLASH_H_ */
