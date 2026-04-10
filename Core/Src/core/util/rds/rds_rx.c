/* RDS ingest from IC */

#include <core/util/rds.h>
#include "rds_internal.h"
#include "main.h"

#define DMA_BUFFER_SIZE 64
#define CIRC_BUFFER_SIZE 512

//static uint8_t rds_dma_buffer[DMA_BUFFER_SIZE]); // intermediate buffer used for DMA transfers
static uint8_t rds_circ_buffer[CIRC_BUFFER_SIZE];
static int rds_circ_buffer_avail = 0; // Bits available
static int rds_circ_buffer_free = CIRC_BUFFER_SIZE; // Bits free
static int rds_circ_buffer_read = 0; // Read pointer
static int rds_circ_buffer_write = 0; // Write pointer
static int rds_is_enabled = 0; // 1 if enabled

uint32_t rds_start_time; // Start tick of RDS RX
int rds_dropped_symbols = 0; // Counter of dropped symbols going into the circular buffer
int rds_received_symbols = 0; // Total symbols recieved counter

#ifdef RDS_DMA_SUPPORTED

/* Called when a transfer buffer is completed and writes to circular buffer
 *
 * */
static void transfer_complete(const uint8_t* src, int count) {
	//Update counter
	rds_received_symbols += count;

	//Loop until we consume all or run out of room
	while (count > 0 && rds_circ_buffer_free > 0) {
		//Copy to buffer
		rds_circ_buffer[rds_circ_buffer_write] = *src;

		//Update circular buffer state
		rds_circ_buffer_write = (rds_circ_buffer_write + 1) % CIRC_BUFFER_SIZE;
		rds_circ_buffer_free--;
		rds_circ_buffer_avail++;

		//Increment pointer and state
		src++;
		count--;
	}

	//Add any remaining to dropped
	rds_dropped_symbols += count;
}

/* Called via interrupt when the last half of the buffer has data */
static void transfer_b1_complete_callback(DMA_HandleTypeDef *hdma)
{
	transfer_complete(&rds_dma_buffer[DMA_BUFFER_SIZE / 2], DMA_BUFFER_SIZE / 2);
}

/* Called via interrupt when the first half of the buffer has data */
static void transfer_b0_complete_callback(DMA_HandleTypeDef *hdma)
{
	transfer_complete(rds_dma_buffer, DMA_BUFFER_SIZE / 2);
}

static void transfer_error(DMA_HandleTypeDef *hdma) {
	rds_received_symbols = -1;
}
#endif

/* Begins reciving RDS data from IC. */
void rds_enable() {
	//If already active, don't do anything
	if (rds_is_enabled)
		return;
	rds_is_enabled = 1;

	/*for (int i = 0; i < DMA_BUFFER_SIZE; i++) {
		rds_dma_buffer[i] = RDS_DAT_GPIO_Port->IDR & 0b11;
		int clk = rds_dma_buffer[i] & 0b10;
		while ((RDS_DAT_GPIO_Port->IDR & 0b10) == clk);
	}*/

	//Reset state
	rds_dropped_symbols = 0;
	rds_received_symbols = 0;
	rds_circ_buffer_avail = 0;
	rds_circ_buffer_free = CIRC_BUFFER_SIZE;
	rds_circ_buffer_read = 0;
	rds_circ_buffer_write = 0;

	//Reset main state
	rds_reset();

	//Record starting time for debugging
	rds_start_time = HAL_GetTick();

#ifdef RDS_DMA_SUPPORTED
	//Configure callbacks
	/*hdma_dma_generator0.XferCpltCallback = transfer_b1_complete_callback;
	hdma_dma_generator0.XferHalfCpltCallback = transfer_b0_complete_callback;
	hdma_dma_generator0.XferErrorCallback = transfer_error;

	//Enable DMA reading from the input data register for the GPIO port to the DMA buffer
	HAL_StatusTypeDef result = HAL_DMAEx_EnableMuxRequestGenerator(&hdma_dma_generator0);
	if (result != HAL_OK) {
			rds_received_symbols = -2;
		}
	result = HAL_DMA_Start_IT(&hdma_dma_generator0, (uint32_t)&RDS_DAT_GPIO_Port->IDR, (uint32_t)rds_dma_buffer, 2);
	if (result != HAL_OK) {
		rds_received_symbols = -1;
	}*/
#else
	//Enable IRQ for the clock pin
	HAL_NVIC_EnableIRQ(EXTI0_1_IRQn);
#endif
}

/* Raised on interrupt of clocking a bit */
void rds_clock_it() {
	//Update counter
	rds_received_symbols++;

	//Clock bit if room
	if (rds_circ_buffer_free > 0) {
		//Copy to buffer
		rds_circ_buffer[rds_circ_buffer_write] = RDS_DAT_GPIO_Port->IDR;

		//Update circular buffer state
		rds_circ_buffer_write = (rds_circ_buffer_write + 1) % CIRC_BUFFER_SIZE;
		rds_circ_buffer_free--;
		rds_circ_buffer_avail++;
	} else {
		//Increment counter
		rds_dropped_symbols++;
	}

}

/* Reads symbols in the circular buffer to result, returning number of symbols read.
 * result: Output buffer for symbols.
 * count: Maximum nmber of symbols to read.
 */
int rds_read_cued_symbols(uint8_t* result, int count) {
	//Briefly disable interrupts while performing operations
	__disable_irq();

	//Read until count is reached or we run out of items in the buffer
	int read = 0;
	while (read < count && rds_circ_buffer_avail > 0) {
		//Pop from buffer
		(*result) = rds_circ_buffer[rds_circ_buffer_read];

		//Update circular buffer state
		rds_circ_buffer_read = (rds_circ_buffer_read + 1) % CIRC_BUFFER_SIZE;
		rds_circ_buffer_avail--;
		rds_circ_buffer_free++;

		//Update loop state
		read++;
		result++;
	}

	//Re-enable interrupts
	__enable_irq();

	return read;
}

/* Disables recepetion of data from IC. */
void rds_disable() {
#ifdef RDS_DMA_SUPPORTED
	//Kill DMA
	HAL_DMA_Abort_IT(&hdma_dma_generator0);
#else
	//Disable clock interrupt
	HAL_NVIC_DisableIRQ(EXTI0_1_IRQn);
#endif

	//Clear set
	rds_is_enabled = 0;
}
