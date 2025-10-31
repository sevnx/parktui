#include "logger.h"
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

FILE* g_logger = NULL;

static int g_min_log_level = LOG_INFO;

enum {
    LOG_FILENAME_MAX_LENGTH = 256,
    // Format : YYYY-MM-DDTHH:MM:SS.mmmZ
    TIMESTAMP_MAX_LENGTH = 25,
};

static log_level_t get_log_level(const char* level_str) {
    if (level_str == NULL)
        return LOG_INFO;

    if (strcmp(level_str, "TRACE") == 0)
        return LOG_TRACE;
    if (strcmp(level_str, "DEBUG") == 0)
        return LOG_DEBUG;
    if (strcmp(level_str, "INFO") == 0)
        return LOG_INFO;
    if (strcmp(level_str, "WARN") == 0)
        return LOG_WARN;
    if (strcmp(level_str, "ERROR") == 0)
        return LOG_ERROR;

    return LOG_INFO;
}

int init_logger(void) {
    if (g_logger != NULL) {
        fprintf(stderr, "Logger already initialized!\n");
        return 0;
    }

    const char* log_file_env = getenv("LOG_FILE");
    const char* log_level_env = getenv("LOG_LEVEL");

    char log_filename[LOG_FILENAME_MAX_LENGTH] = "/tmp/parktui.log";
    if (log_file_env != NULL) {
        strncpy(log_filename, log_file_env, sizeof(log_filename));
    }

    g_min_log_level = get_log_level(log_level_env);

    g_logger = fopen(log_filename, "w");
    if (g_logger == NULL) {
        perror("Failed to open log file");
        return -1;
    }

    LOG_INFO("Logger initialized: file=%s, min_level=%d (%s)",
             log_filename,
             g_min_log_level,
             (g_min_log_level == LOG_TRACE   ? "TRACE"
              : g_min_log_level == LOG_DEBUG ? "DEBUG"
              : g_min_log_level == LOG_INFO  ? "INFO"
              : g_min_log_level == LOG_WARN  ? "WARN"
              : g_min_log_level == LOG_ERROR ? "ERROR"
                                             : "INFO"));
    printf("Logger initialized: file=%s\n", log_filename);

    return 0;
}

void _log_impl(log_level_t level, const char* level_str, const char* fmt, ...) {
    if (g_logger == NULL) {
        fprintf(stderr, "Logger not initialized! Call init_logger first.\n");
        return;
    }

    if ((int)level < g_min_log_level) {
        return;
    }

    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    struct tm* utc_time = gmtime(&ts.tv_sec);

    char timestamp[TIMESTAMP_MAX_LENGTH];
    size_t len = strftime(timestamp, sizeof(timestamp), "%Y-%m-%dT%H:%M:%S", utc_time);
    snprintf(timestamp + len, sizeof(timestamp) - len, ".%03dZ", (int)(ts.tv_nsec / 1000000));

    va_list args;
    va_start(args, fmt);
    fprintf(g_logger, "[%s][%s] ", timestamp, level_str);
    vfprintf(g_logger, fmt, args);
    fprintf(g_logger, "\n");
    va_end(args);
    fflush(g_logger);
}

void close_logger(void) {
    if (g_logger != NULL) {
        LOG_INFO("Logger closed");
        fclose(g_logger);
        g_logger = NULL;
    }
}
