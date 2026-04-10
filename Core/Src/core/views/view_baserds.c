#include <core/views/view_baserds.h>
#include <core/util/display.h>
#include <core/util/textarea.h>
#include <core/util/charset.h>
#include <core/util/pidb.h>
#include <core/util/rds.h>
#include <core/core.h>
#include <stdio.h>

static textarea_data_t ta_pi;

static const char* suffix_blank = "";
static const char* suffix_lp = "-LP";
static const char* suffix_fm = "-FM";

/*
 * Updates the PI area
 */
static void update_pi(uint16_t pi) {
	//Create text buffer
	char buffer[80];

	//Look up in flash
	if (pidb_scan(pi)) {
		//Determine suffix; Leave blank if long call
		const char* suffix = suffix_blank;
		if ((pidb_last_entry.flags & PIDB_FLAG_LONG_CALL) == 0) {
			//Add -FM by default otherwise -LP
			if (pidb_last_entry.flags & PIDB_FLAG_LP_SUFFIX)
				suffix = suffix_lp;
			else
				suffix = suffix_fm;
		}

		//Format
		int stateNameIndex = pidb_last_entry.state * 2;
		sprintf(buffer, "%s%s %s, %c%c", pidb_last_entry.callsign, suffix, pidb_last_entry.col, pidb_state_names_short[stateNameIndex], pidb_state_names_short[stateNameIndex + 1]);
	} else {
		//No match; Use straight PI code
		sprintf(buffer, "%02X%02X", pi >> 8, pi & 0xFF);
	}

	//Update textarea
	textarea_copy_text(&ta_pi, buffer);
}

/*
 * Init function for baserds, which provides the upper portion scrolling PS/callsign
 */
void view_baserds_init() {
	//Clear display
	disp_clear(DISP_PIN_EX);

	//Upload charset
	charset_change(0, CHARSET_MAIN_UPPER);
	charset_change(1, CHARSET_MAIN_LOWER);

	//Initialize textareas o
	textarea_init(&ta_pi, 0, 13, 40 - 13, 1);
	ta_pi.flags |= TEXTAREA_FLAG_ALIGN_RIGHT;

	//Render signal meter
	disp_set_cursor(0, 0);
	disp_write_char(0x00);
	disp_write_char(0x01);
	disp_write_char(0x02);

	//Render line below top
	disp_set_cursor(1, 0);
	for (int i = 0; i < 40; i++)
		disp_write_char(0x06);

	//Start RDS
	rds_enable();
}

/*
 * Tick function for baserds
 */
void view_baserds_tick() {
	//Update the PI
	update_pi(rds_state.pi);

	//Update the PS, only copying legal characters
	char ps[9];
	copy_display_rds_field(rds_state.ps, ps, 8);
	disp_write_text_at(0, 4, ps, 8);

	//Reset upon pressing clear
	if (core_get_button(BTN_BACK))
		rds_reset();
}
