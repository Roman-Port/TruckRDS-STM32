#include <stdint.h>
#include "core/util/charset.h"
#include "core/util/display.h"

static int loaded_charsets[2]; // The charsets currently loaded on the display segments.

// The available charsets; Must have all 8 in each
static const uint64_t charsets[][8] = {
		/* CHARSET_MAIN_UPPER - Main charset used for the main PS/RT screen. */
		{
				0b0000000000000100000001000000010000001110000110110001000100011111, // Tower icon
				0b0000000000011011000110110000001100000011000000000000000000000000, // LSignal - 3/3
				0b0000000000011000000110000001100000011000000110000001100000000000, // RSignal - 3/3
				0b0000000000011011000110000000000000000000000000000000000000000000, // LSignal - 1/3
				0b0000000000011011000000000000000000000000000000000000000000000000, // LSignal - 0/3
				0b0000000000011000000000000000000000000000000000000000000000000000, // RSignal - <3/3
				0b0000000000000000000000000000000000000000000000000000000000010101, // Dotted line below the header
				0b0000000000000000000000000000000000000000000000000000000000000000  // Empty
		},
		/* CHARSET MAIN LOWER - Main charset used for lower alf of PS/RT screen */
		{
				0b0000000000000000000000000000000000000000000000000000000000000000,
				0b0000000000000000000000000000000000000000000000000000000000000000,
				0b0000000000011000000010000000100100001000000010010000100000011000,
				0b0000000000001110000110110001001100010011000100110001101100001110,
				0b0000000000001110000110110001100100011001000110010001101100001110,
				0b0000000000000000000000000000000000000000000000000000000000000000,
				0b0000000000000000000000000000000000000000000000000000000000000000,
				0b0000000000011111000110110001000100000000000110110001101100011011
		}
};

/*
 * Updates the current charset of the display controller.
 * display: 0-1, the display controller. 0 is top, 1 is bottom.
 * charsetIndex: The index of the charset to load. Using -1 resets the state but does not load info.
 */
void charset_change(int display, int charsetIndex) {
	//Get the E to assert
	int controllerPin = 0;
	switch (display) {
	case 0:
		controllerPin = DISP_PIN_E1;
		break;
	case 1:
		controllerPin = DISP_PIN_E2;
		break;
	}

	//Clear the display - This only needs to happen when the charset is changed, but do it anyways to avoid bugs
	disp_clear(controllerPin);

	//Check if the charset needs to be reloaded
	if (loaded_charsets[display] == charsetIndex)
		return; // Abort and do nothing.

	//Update the stored state
	loaded_charsets[display] = charsetIndex;

	//If >= 0, load the designated charset
	if (charsetIndex >= 0) {
		for (int i = 0; i < 8; i++)
			disp_upload_font(controllerPin, i, charsets[charsetIndex][i]);
	}
}

/*
 * Marks the specified display as an invalid charset so next time a change is requested it will always be uploaded.
 * Will not modify display data.
 */
void charset_mark_dirty(int display) {
	//Update the stored state
	loaded_charsets[display] = -1;
}
