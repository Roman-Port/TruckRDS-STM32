/* Utility for testing the RDS IC */

#include <stdint.h>
#include <core/views/bootutils/rds_test.h>
#include <core/util/display.h>
#include <core/util/rds.h>
#include <core/views.h>

view_info_t view_bootutil_rds_test = (view_info_t) {
	.cb_open = bootutils_rds_test_open,
	.cb_frame = bootutils_rds_test_tick,
	.cb_close = bootutils_rds_test_close
};

void bootutils_rds_test_open() {
	//Set up display
	disp_clear();
	disp_write_text_at(0, 0, "RDS TEST", -1);

	//Enable RDS
	rds_enable();
}

void bootutils_rds_test_tick() {
	//Create text buffer
	char buffer[40];

	//Create layer 1 info
	uint32_t speed = (rds_received_symbols * 1000) / (HAL_GetTick() - rds_start_time);
	sprintf(buffer, "L1: DROP=%i SYM=%i DR=%i", rds_dropped_symbols, rds_received_symbols, speed);
	disp_write_text_at(1, 0, buffer, -1);

	//Create string from partial PS
	char ps[9];
	for (int i = 0; i < 8; i++) {
		if (rds_state.ps_partial[i] == 0)
			ps[i] = ' ';
		else
			ps[i] = rds_state.ps_partial[i];
	}
	ps[8] = 0;

	//Create layer 2 info
	sprintf(buffer, "L2: SYNC=%i PI=%X PTY=%i PS=%s ", rds_sync, rds_state.pi, rds_state.pty, ps);
	disp_write_text_at(2, 0, buffer, -1);
}

void bootutils_rds_test_close() {
	//Stop RDS
	rds_disable();
}
