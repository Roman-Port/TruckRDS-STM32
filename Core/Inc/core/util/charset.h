#ifndef INC_CORE_UTIL_CHARSET_H_
#define INC_CORE_UTIL_CHARSET_H_

// Charset indicies
#define CHARSET_MAIN_UPPER 0
#define CHARSET_MAIN_LOWER 1

/*
 * Updates the current charset of the display controller.
 * display: 0-1, the display controller. 0 is top, 1 is bottom.
 * charsetIndex: The index of the charset to load. Using -1 resets the state but does not load info.
 */
void charset_change(int display, int charsetIndex);

/*
 * Marks the specified display as an invalid charset so next time a change is requested it will always be uploaded.
 * Will not modify display data.
 */
void charset_mark_dirty(int display);

#endif /* INC_CORE_UTIL_CHARSET_H_ */
