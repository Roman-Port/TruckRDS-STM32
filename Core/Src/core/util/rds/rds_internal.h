#ifndef SRC_CORE_UTIL_RDS_RDS_INTERNAL_H_
#define SRC_CORE_UTIL_RDS_RDS_INTERNAL_H_

/* Internal use RDS code */

#include <stdint.h>
#include <core/util/rds.h>

/* Raised on interrupt of clocking a bit */
void rds_clock_it();

/*
 * Reads a block of 32 symbols.
 */
int rds_read_cued_symbols(uint32_t* sym);

/*
 * Decodes an entire group.
 */
void rds_decode();

#endif /* SRC_CORE_UTIL_RDS_RDS_INTERNAL_H_ */
