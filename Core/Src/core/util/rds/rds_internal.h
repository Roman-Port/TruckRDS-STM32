#ifndef SRC_CORE_UTIL_RDS_RDS_INTERNAL_H_
#define SRC_CORE_UTIL_RDS_RDS_INTERNAL_H_

/* Internal use RDS code */

#include <stdint.h>
#include <core/util/rds.h>

/* Raised on interrupt of clocking a bit */
void rds_clock_it();

/* Reads symbols in the circular buffer to result, returning number of symbols read.
 * result: Output buffer for symbols.
 * count: Maximum nmber of symbols to read.
 */
int rds_read_cued_symbols(uint8_t* result, int count);

/*
 * Decodes an entire group.
 */
void rds_decode();

#endif /* SRC_CORE_UTIL_RDS_RDS_INTERNAL_H_ */
