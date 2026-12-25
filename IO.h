#ifndef IO
#define IO "io.file"

#include <stdint.h>

extern void save_high_score(const char *relative_path, uint8_t new_high_score);
extern uint8_t load_high_score(const char *relative_path);

#endif