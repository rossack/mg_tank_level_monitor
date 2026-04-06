#include "datalogger.h"
#include <stdio.h>
#include <stddef.h>
#include <string.h>

/* Initialize logger */

static data_logger_t logger;

data_logger_t *data_logger_get() {
    return &logger;
}

void data_logger_init(uint32_t data_interval_seconds) {
    logger.buffer_size = sizeof(logger.buffer)/sizeof(logger.buffer[0]);
    logger.data_interval = data_interval_seconds;
    logger.timestamp = 0; // time of most recent sample in seconds since epoch
    data_logger_clear();
}

/* Clear buffer */

void data_logger_clear() {
    logger.head = 0;
    logger.count = 0;
    for (size_t i = 0; i < logger.buffer_size; i++) {
        logger.buffer[i] = 0;
    }
}

/* Write sample */

void data_logger_write_sample(int value, uint64_t ts) {
    logger.buffer[logger.head] = value;
    logger.timestamp = ts;
    logger.head = (logger.head + 1) % logger.buffer_size;
    if (logger.count < logger.buffer_size) {
        logger.count++;
    }
}

/* Read samples in order */

size_t data_logger_read_samples( int *out, size_t max) {

    size_t copied = 0;
    size_t start =(logger.head + logger.buffer_size - logger.count) % logger.buffer_size;
    for (size_t i = 0; i < logger.count && copied < max;  i++) {
        out[copied++] = logger.buffer[(start + i) % logger.buffer_size];
    }
    return copied;
}

/* Convert to JSON */

uint16_t data_logger_to_json(char *buf, uint16_t sz) {

    int samples[DATA_LOGGER_BUFFER_SIZE];
    size_t n = data_logger_read_samples(samples, DATA_LOGGER_BUFFER_SIZE);
    int len = snprintf(buf, sz,
            "{\"DataInt\":%u,"
            "\"Timestamp\":%u,"
            "\"Values\":[",
            logger.data_interval,
            logger.timestamp);

    for (size_t i = 0; i < n && len < sz - 8; i++) {
        int written = snprintf(buf + len, sz - len, "%d%s",  samples[i], (i < n - 1) ? "," : "");
        if (written < 0) break;
        len += written;
    }
    len += snprintf(buf + len,sz - len,"]}");
    return (uint16_t) len;
}

