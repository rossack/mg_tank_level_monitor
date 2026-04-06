#ifndef DATA_LOGGER_H
#define DATA_LOGGER_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Configuration */

#ifndef DATA_LOGGER_BUFFER_SIZE
#define DATA_LOGGER_BUFFER_SIZE 128
#endif

typedef struct {
    int buffer[DATA_LOGGER_BUFFER_SIZE];
    size_t buffer_size;
    size_t head;
    size_t count;
    uint32_t data_interval;   /* interval in seconds */
    uint64_t timestamp;       /* time of most recent sample */
} data_logger_t;

data_logger_t *data_logger_get();
void data_logger_init(uint32_t data_interval_seconds);
void data_logger_clear();
void data_logger_write_sample(int value, uint64_t ts);
size_t data_logger_read_samples(int *out,size_t max);
uint16_t data_logger_to_json(char *buf,uint16_t sz);

#ifdef __cplusplus
}
#endif

#endif /* DATA_LOGGER_H */