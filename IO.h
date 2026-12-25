#ifndef IO
#define IO "io.file"

#include <stdint.h>

extern void save_high_score(const char *relative_path, short new_high_score);
extern short load_high_score(const char *relative_path);

#endif