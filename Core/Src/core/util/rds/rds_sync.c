/* RDS syncing code - Much of this is modified from SDR++ */

#include "rds_internal.h"

#define bool int

static uint32_t shiftReg = 0;
int rds_sync = 0;
uint16_t rds_blocks[_BLOCK_TYPE_COUNT];
int rds_blocks_avail[_BLOCK_TYPE_COUNT];
int rds_blocks_corrected[_BLOCK_TYPE_COUNT];

static int skip = 0;
static int lastType = BLOCK_TYPE_A;
static int contGroup = 0;

static const uint16_t LFSR_POLY = 0b0110111001;
static const uint16_t IN_POLY   = 0b1100011011;

static const int BLOCK_LEN = 26;
static const int DATA_LEN = 16;
static const int POLY_LEN = 10;

static const uint16_t syndromes_map[] = {
		0b1111011000, // BLOCK_TYPE_A
		0b1111010100, // BLOCK_TYPE_B
		0b1001011100, // BLOCK_TYPE_C
		0b1111001100, // BLOCK_TYPE_CP
		0b1001011000  // BLOCK_TYPE_D
};

static const uint16_t offsets_map[] = {
		0b0011111100, // BLOCK_TYPE_A
		0b0110011000, // BLOCK_TYPE_B
		0b0101101000, // BLOCK_TYPE_C
		0b1101010000, // BLOCK_TYPE_CP
		0b0110110100  // BLOCK_TYPE_D
};

/*
 * Checks for index within the syndrome map. Returns -1 if not found.
 * syndrome: THe syndrome to search for.
 */
static int detect_syndrome(uint16_t syndrome) {
	for (int i = 0; i < sizeof(syndromes_map) / sizeof(syndromes_map[0]); i++) {
		if (syndromes_map[i] == syndrome)
			return i;
	}
	return -1;
}

/*
 * Calculates syndrome and returns it.
 * block: The data to read.
 */
static uint16_t calc_syndrome(uint32_t block) {
	uint16_t syn = 0;

	// Calculate the syndrome using a LFSR
	for (int i = BLOCK_LEN - 1; i >= 0; i--) {
		// Shift the syndrome and keep the output
		uint8_t outBit = (syn >> (POLY_LEN - 1)) & 1;
		syn = (syn << 1) & 0b1111111111;

		// Apply LFSR polynomial
		syn ^= LFSR_POLY * outBit;

		// Apply input polynomial.
		syn ^= IN_POLY * ((block >> i) & 1);
	}

	return syn;
}

/*
 * Corrects errors if there are any.
 * block: Block
 * type: Block group type
 * recordered: Boolean set if OK
 */
static uint32_t correct_errors(uint32_t block, int type, int* recovered, int* errors) {
	// Subtract the offset from block
	block ^= (uint32_t)offsets_map[type];
	uint32_t out = block;

	// Calculate syndrome of corrected block
	uint16_t syn = calc_syndrome(block);

	// Use the syndrome register to do error correction if errors are present
	uint8_t errorFound = 0;
	if (syn) {
		for (int i = DATA_LEN - 1; i >= 0; i--) {
			// Check if the 5 leftmost bits are all zero
			errorFound |= !(syn & 0b11111);

			// Write output
			uint8_t outBit = (syn >> (POLY_LEN - 1)) & 1;
			out ^= (errorFound & outBit) << (i + POLY_LEN);

			// Shift syndrome
			syn = (syn << 1) & 0b1111111111;
			syn ^= LFSR_POLY * outBit * !errorFound;
		}
	}
	(*recovered) = !(syn & 0b11111);
	(*errors) = errorFound;

	return out;
}

/*
 * Decodes a raw symbol (1/0) from the decoder IC.
 * sym: Symbol to process
 */
static void rds_sync_process_symbol(uint8_t sym) {
	// Shift in the bit
	shiftReg = ((shiftReg << 1) & 0x3FFFFFF) | (sym & 1);

	// Skip if we need to shift in new data
	if (--skip > 0) { return; }

	// Calculate the syndrome and update sync status
	uint16_t syn = calc_syndrome(shiftReg);
	int type = detect_syndrome(syn);
	int knownSyndrome = type >= 0;

	//Update sync, clamping to 0-4
	rds_sync = knownSyndrome ? (rds_sync + 1) : (rds_sync - 1);
	if (rds_sync < 0)
		rds_sync = 0;
	if (rds_sync > 4)
		rds_sync = 4;

	// If we're still no longer in sync, try to resync
	if (!rds_sync) { return; }

	//If not a known syndrome, increment last type
	if (!knownSyndrome)
		type = (lastType + 1) % _BLOCK_TYPE_COUNT;

	// Save block while correcting errors (NOT YET) <- idk why the "not yet is here", TODO: find why
	rds_blocks[type] = correct_errors(shiftReg, type, &rds_blocks_avail[type], &rds_blocks_corrected[type]) >> 10;

	// If block type is A, decode it directly, otherwise, update continous count
	if (type == BLOCK_TYPE_B) { contGroup = 1; }
	else if ((type == BLOCK_TYPE_C || type == BLOCK_TYPE_CP) && lastType == BLOCK_TYPE_B) { contGroup++; }
	else if (type == BLOCK_TYPE_D && (lastType == BLOCK_TYPE_C || lastType == BLOCK_TYPE_CP)) { contGroup++; }
	else {
		contGroup = 0;
	}

	// If we've got an entire group, process it
	if (contGroup >= 3) {
		contGroup = 0;
		rds_decode();
	}

	// // Remember the last block type and skip to new block
	lastType = type;
	skip = BLOCK_LEN;
}

/*
 * Processes incoming data from the IC
 */
void rds_process() {
	uint8_t buffer[32];
	int read;
	do {
		//Read from buffer
		read = rds_read_cued_symbols(buffer, sizeof(buffer));

		//Process
		for (int i = 0; i < read; i++)
			rds_sync_process_symbol(buffer[i]);
	} while (read == sizeof(buffer));
}
