#ifndef _DATALOGGING_H_
#define _DATALOGGING_H_
#include <stdint.h>

void construct_blacklist(void);
void settimeandstartlogging(struct can_frame);
int istimeset(void);
void store_frame(struct can_frame, uint64_t);
void flush_stored_frames(void);

#endif