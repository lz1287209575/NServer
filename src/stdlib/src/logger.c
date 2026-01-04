#include "logger.h"
#include <stdio.h>
#include <time.h>
#include <stdarg.h>
#include "mutex.h"

static log_level_t g_log_level = LOG_LEVEL_INFO;
static FILE* g_log_file = NULL;
static mutex_t g_log_mutex;

static const char* g_log_level_strings[] = {
    "TRACE", "DEBUG", "INFO", "WARN", "ERROR", "FATAL"
};

NSERVER_API int logger_init(const char* log_file, log_level_t level) {
    if (level < LOG_LEVEL_TRACE || level > LOG_LEVEL_FATAL) {
        return -1;
    }

    g_log_level = level;
    g_log_file = NULL;

    if (log_file) {
        g_log_file = fopen(log_file, "a");
        if (!g_log_file) {
            g_log_file = NULL;
            return -1;
        }
    }

    mutex_init(&g_log_mutex);

    return 0;
}

NSERVER_API void logger_shutdown(void) {
    mutex_destroy(&g_log_mutex);

    if (g_log_file) {
        fclose(g_log_file);
        g_log_file = NULL;
    }
}

NSERVER_API void logger_set_level(log_level_t level) {
    if (level >= LOG_LEVEL_TRACE && level <= LOG_LEVEL_FATAL) {
        g_log_level = level;
    }
}

NSERVER_API log_level_t logger_get_level(void) {
    return g_log_level;
}

NSERVER_API void logger_log(log_level_t level, const char* format, ...) {
    if (level < g_log_level) return;

    mutex_lock(&g_log_mutex);

    time_t now = time(NULL);
    char time_buf[64];
    strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", localtime(&now));

    const char* level_str = g_log_level_strings[level];

    if (g_log_file) {
        fprintf(g_log_file, "[%s] [%s] ", time_buf, level_str);
        vfprintf(g_log_file, format, args);
        fprintf(g_log_file, "\n");
        fflush(g_log_file);
    }

    fprintf(stderr, "[%s] [%s] ", time_buf, level_str);
    vfprintf(stderr, format, args);
    fprintf(stderr, "\n");

    mutex_unlock(&g_log_mutex);
}

NSERVER_API void logger_trace(const char* format, ...) {
    va_list args;
    va_start(args, format);
    logger_log(LOG_LEVEL_TRACE, format, args);
    va_end(args);
}

NSERVER_API void logger_debug(const char* format, ...) {
    va_list args;
    va_start(args, format);
    logger_log(LOG_LEVEL_DEBUG, format, args);
    va_end(args);
}

NSERVER_API void logger_info(const char* format, ...) {
    va_list args;
    va_start(args, format);
    logger_log(LOG_LEVEL_INFO, format, args);
    va_end(args);
}

NSERVER_API void logger_warn(const char* format, ...) {
    va_list args;
    va_start(args, format);
    logger_log(LOG_LEVEL_WARN, format, args);
    va_end(args);
}

NSERVER_API void logger_error(const char* format, ...) {
    va_list args;
    va_start(args, format);
    logger_log(LOG_LEVEL_ERROR, format, args);
    va_end(args);
}

NSERVER_API void logger_fatal(const char* format, ...) {
    va_list args;
    va_start(args, format);
    logger_log(LOG_LEVEL_FATAL, format, args);
    va_end(args);
}
