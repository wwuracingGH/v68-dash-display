#include <sys/socket.h>
#include <sys/time.h>
#include <net/if.h>
#include <linux/can/raw.h>
#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <signal.h>
#include <unistd.h>
#include <string.h>

#include "datalogging.h"
#include "CanStorage.h"
#include "hash/hashset.h"
#include "crc/crc16dnp.h"

const char* blacklist_fp = "v68-vsw-definitions/dataloggingblacklist.txt";
hashSet_t blacklist;
FILE* output = NULL;
int output_fd = 0;

#define FILEBUFSIZE (1024 * 32)

char filebuffer[FILEBUFSIZE];
int file_append_head = 0;
int file_write_head = 0;

sigset_t ioblocked;

size_t fbufwrite(const void *__restrict__ __ptr, size_t __size, size_t __n) {
        int total_size = __size * __n;
        int end = file_append_head + total_size;
        end %= FILEBUFSIZE;

        if (end > file_append_head) {
                memcpy(filebuffer + file_append_head, __ptr, total_size);
        } else {
                int first_write = total_size - end;
                memcpy(filebuffer + file_append_head, __ptr, first_write);
                memcpy(filebuffer, (char*)__ptr + first_write, end);
        }

        file_append_head = end;
}

void store_frame(struct can_frame msg, uint64_t timestamp) {
        if (hashSet_get(&blacklist, (int)msg.can_id) || !output)
                return;
        int busnum = 0;
        int dlc = msg.can_dlc & 0xF;
        int extra_bytes = 8 - msg.len;

        if ((uint32_t)msg.can_id & 0x1FFFF800) {
                CST_CANExtID_t canstorage = {
                        CST_HEADER_START_PAT |
                        busnum << CST_HEADER_BUS_Pos | 
                        1 << CST_HEADER_EXID_Pos, 
                        dlc,
                        timestamp,
                        msg.can_id,
                        { 
                                msg.data[0], 
                                msg.data[1], 
                                msg.data[2], 
                                msg.data[3], 
                                msg.data[4], 
                                msg.data[5], 
                                msg.data[6], 
                                msg.data[7], 
                        },
                };
                fbufwrite(&canstorage, sizeof(CST_CANExtID_t) - extra_bytes, 1);

                uint16_t crc = crc16dnp_byte(0, &canstorage, sizeof(CST_CANExtID_t) - extra_bytes);
                fbufwrite(&crc, sizeof(uint16_t), 1);
        } else {
                CST_CANStdID_t canstorage = {
                        CST_HEADER_START_PAT |
                        busnum << CST_HEADER_BUS_Pos | 
                        0 << CST_HEADER_EXID_Pos,
                        dlc,
                        timestamp,
                        msg.can_id,
                        {
                                msg.data[0], 
                                msg.data[1], 
                                msg.data[2], 
                                msg.data[3], 
                                msg.data[4], 
                                msg.data[5], 
                                msg.data[6], 
                                msg.data[7], 
                        },
                };
                fbufwrite(&canstorage, sizeof(CST_CANStdID_t) - extra_bytes, 1);
                
                uint16_t crc = crc16dnp_byte(0, &canstorage, sizeof(CST_CANStdID_t) - extra_bytes);
                fbufwrite(&crc, sizeof(uint16_t), 1);
        }
}

/**
 * Constructs the file blacklist
 */
void construct_blacklist() {
        hashSet_init(&blacklist);
        FILE* bl = fopen(blacklist_fp, "r");

        if (bl == NULL) {
                fprintf(stderr, "BLACKLIST FILE AT [%s] NOT FOUND!!!\n", blacklist_fp);
                return;
        }

        char* line = NULL;
        size_t linesize = 1024;

        while (getline(&line, &linesize, bl) != -1) {
                if (line != NULL)
                hashSet_put(&blacklist, (unsigned int)strtol(line, NULL, 0));
        }

        sigemptyset(&ioblocked);
        sigaddset(&ioblocked, SIGIO);
}

void settimeandstartlogging(struct can_frame c) {
        if (output != NULL) 
                return;

        uint64_t recievedstamp = *(uint64_t*)c.data;
        printf("recieved timestamp of %lx\n", recievedstamp);

        struct timeval toset;
        toset.tv_sec = recievedstamp / 1000000;
        toset.tv_usec = recievedstamp % 1000000;
        settimeofday(&toset, NULL);

        struct tm *t = localtime(&toset.tv_sec);

        char filename[128];
        sprintf(filename, "/logs/%d-%d-%d_%02d%02d%02d.log", 
                t->tm_mon + 1, 
                t->tm_mday, 
                t->tm_year + 1900, 
                t->tm_hour, 
                t->tm_min,
                t->tm_sec);
        
        printf("opening %s\n", filename);
        output = fopen(filename, "wb");
        output_fd = fileno(output);
        if (!output) printf("FAILED TO OPEN FILE!\n");

}

int istimeset() {
        return output != NULL;
}

void flush_stored_frames(void) {
        int len = 0;
        if (file_append_head == file_write_head) {
                return;
        } if (file_append_head > file_write_head) {
                len = file_append_head - file_write_head;
        } else {
                len = FILEBUFSIZE - file_write_head;
        }

        sigprocmask(SIG_BLOCK, &ioblocked, NULL);
        write(output_fd, filebuffer + file_write_head, len);
        file_write_head += len;
        file_write_head %= FILEBUFSIZE;
        sigprocmask(SIG_UNBLOCK, &ioblocked, NULL);

        flush_stored_frames(); /* felt functional, might delete later. */
}
