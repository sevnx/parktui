#pragma once

#include <stdlib.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

extern FILE* g_logger;

typedef enum {
    LOG_TRACE = 0,
    LOG_DEBUG = 1,
    LOG_INFO = 2,
    LOG_WARN = 3,
    LOG_ERROR = 4,
    LOG_CRITICAL = 5,
} log_level_t;

int init_logger(void);

void close_logger(void);

void _log_impl(log_level_t level, const char* level_str, const char* fmt, ...);

#define LOG_TRACE(fmt, ...) _log_impl(LOG_TRACE, "TRACE", fmt, ##__VA_ARGS__)
#define LOG_DEBUG(fmt, ...) _log_impl(LOG_DEBUG, "DEBUG", fmt, ##__VA_ARGS__)
#define LOG_INFO(fmt, ...) _log_impl(LOG_INFO, "INFO", fmt, ##__VA_ARGS__)
#define LOG_WARN(fmt, ...) _log_impl(LOG_WARN, "WARN", fmt, ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...) _log_impl(LOG_ERROR, "ERROR", fmt, ##__VA_ARGS__)
#define LOG_CRITICAL(fmt, ...)                                                                     \
    do {                                                                                           \
        _log_impl(LOG_CRITICAL, "CRITICAL", fmt, ##__VA_ARGS__);                                   \
        fprintf(stderr, "CRITICAL: " fmt "\n", ##__VA_ARGS__);                                     \
        exit(EXIT_FAILURE);                                                                        \
    } while (0)
