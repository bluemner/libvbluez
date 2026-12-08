/**
 * SPDX-License-Identifier: BSD-3-Clause
 * Copyright (c) 2026 Brandon Bluemner <dev@brandonbluemner.com>
 */
#ifndef __LIB_VBLUEZ_MACROS_H__
#define __LIB_VBLUEZ_MACROS_H__


#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <stdlib.h> 

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif


#if !defined(__cplusplus) && (!defined(__STDC_VERSION__) || __STDC_VERSION__ < 202311L)
    #define nullptr ((void*)0)
#endif


// No operation, used for functions your don't want defined in prod code
#ifndef NO_OP
#define NO_OP ((void)0)
#endif


#ifndef __C_VBLUEZ_LOG_H__
#define __C_VBLUEZ_LOG_H__

///////////////////// DEBUG /////////////////////
#ifdef DEBUG

    #ifndef debug_printf
        #define  debug_printf printf 
    #endif

    #ifndef log_debug
        #define log_debug(fmt, ...) printf(fmt, ##__VA_ARGS__)
        //#define log_debug(fmt, ...) printf("[%s:%d %s] " fmt, __FILE__, __LINE__, __func__, ##__VA_ARGS__)
        //#define log_debug(fmt, ...) printf(fmt " [%s:%d %s]\n", ##__VA_ARGS__, __FILE__, __LINE__, __func__)
    #endif

   
///////////////////// PROD /////////////////////
#else
    #ifndef debug_printf
        #   define debug_printf(fmt, ...) NO_OP
    #endif
    
    #ifndef log_debug
        #define log_debug(fmt, ...) NO_OP
    #endif

#endif // DEBUG
#define log_info(fmt, ...)    printf(fmt, ##__VA_ARGS__)
#define log_verbose(fmt, ...) printf(fmt, ##__VA_ARGS__)
#define log_error(fmt, ...)   fprintf(stdout, fmt, ##__VA_ARGS__)

#endif // __C_VBLUEZ_LOG_H__


#ifndef NDEBUG
    #define vbluez_assert(expr)                                                     \
        do {                                                                        \
            if (__builtin_expect(!(expr), 0)) {                                     \
                log_error("💥 ASSERTION FAILED: '%s'\n"                             \
                          "   Location: %s:%d in %s()\n",                           \
                          #expr, __FILE__, __LINE__, __func__);                     \
                abort();                                                            \
            }                                                                       \
        } while (0)

    #define vbluez_assert_msg(expr, fmt, ...)                                       \
        do {                                                                        \
            if (__builtin_expect(!(expr), 0)) {                                     \
                log_error("💥 ASSERTION FAILED: '%s' — " fmt "\n"                   \
                          "   Location: %s:%d in %s()\n",                           \
                          #expr, ##__VA_ARGS__, __FILE__, __LINE__, __func__);      \
                abort();                                                            \
            }                                                                       \
        } while (0)
#else
    #define vbluez_assert(expr)               NO_OP
    #define vbluez_assert_msg(expr, fmt, ...) NO_OP
#endif



#ifndef _cleanup_
#define _cleanup_(x) __attribute__((__cleanup__(x)))
#endif

#ifndef DEFINE_FREE_P_FN
#define DEFINE_FREE_P_FN(type, free_fn) \
    static inline void free_fn##_p(type **ptr) { \
        if (ptr && *ptr) { \
            free_fn(*ptr); \
            *ptr = nullptr; \
        } \
    }
#endif

#ifndef DEFINE_CLOSE_P_FN
#define DEFINE_CLOSE_P_FN(type, close_fn, invalid_val) \
    static inline void close_fn##_p(type *handle) { \
        if (handle && *handle != (invalid_val)) { \
            if(close_fn(*handle) < 0){ \
              log_error("⚠️ Error while closing fd: %s\n", strerror(errno));\
            }\
            *handle = (invalid_val); \
        } \
    }
#endif

#ifndef _free_p_
#define _free_p_
static inline void free_p(void *p) {
    void **ptr = (void **)p;
    if (ptr && *ptr) {
        free(*ptr);
        *ptr = nullptr;
    }
}
#endif

#ifndef _free_nullptr_
#define _free_nullptr_
// Free and return nullptr
static inline void *free_nullptr(void *memory) {
    free(memory);
    return nullptr;
}
#endif

#ifndef _fclose_p_
#define _fclose_p_
DEFINE_FREE_P_FN(FILE, fclose)
#endif

#ifndef _close_fd_
// closes fd and sets value to -1
#define _close_fd_
DEFINE_CLOSE_P_FN(int, close, -1) 
#endif



#ifndef TAKE_PTR
/**
 * Take allow a PTR to be Shared
 */
#define TAKE_PTR(ptr)                 \
    ({                                \
        __typeof__(ptr) _ptr = (ptr); \
        (ptr) = nullptr;              \
        _ptr;                         \
    })
#endif

#define TAKE_FD(fd)   \
    ({                \
	int __fd = (fd);  \
	(fd) = -EBADF;    \
	__fd;             \
    })


///////////////////// ERROR CHECKING & TIME /////////////////////
#define CHECK_CALL(_call) \
	do { \
		int _r = _call; \
		if (_r < 0) { \
			log_error("🚨 %s: '%s' failed with: %s\n", __func__, #_call, strerror(-_r)); \
			return _r; \
		} \
	} while (0)


#ifndef CLOCK_MONOTONIC
    #define CLOCK_MONOTONIC 1
    #define CLOCK_MONOTONIC_RAW 4
#endif


/**
 * Checks for nullptr and free *p
 * 
 * @param[out] p char* string pointer result
 * @param[in]  s char* string to copy into pointer
 * 
 * @returns 0 on success
 */
static inline int fstrdup(char **p, const char *s) {
    char *t = nullptr;
    if (s) {
        t = strdup(s);
        if (!t)
            return -ENOMEM;
    }
    free(*p);
    *p = t;
    return 0;
}



/**
 * @brief Retrieves the current timestamp in nanoseconds for a specified POSIX clock.
 *
 * Queries the provided POSIX clock source and converts the resulting seconds
 * and nanoseconds into a single 64-bit unsigned nanosecond timestamp.
 *
 * @param[in] clock_id The POSIX clock identifier to query (e.g., CLOCK_MONOTONIC,
 *                     CLOCK_MONOTONIC_RAW, or CLOCK_REALTIME).
 * @return uint64_t Current timestamp in nanoseconds (ns).
 */
static inline uint64_t get_clock_time_ns(const clockid_t clock_id) {
    struct timespec ts = {};
    clock_gettime(clock_id, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}


/**
 * @brief Retrieves the current monotonic timestamp in milliseconds.
 *
 * Queries the POSIX CLOCK_MONOTONIC source, which represents steady,
 * non-decreasing elapsed time unaffected by system wall-clock adjustments.
 *
 * @param[in] void This function takes no parameters.
 * @return int64_t Current monotonic time in milliseconds (ms).
 */
static inline int64_t get_monotonic_time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ((int64_t)ts.tv_sec * 1000LL) + (ts.tv_nsec / 1000000LL);
}

/**
 * @brief Retrieves the current monotonic timestamp in microseconds.
 *
 * Queries the POSIX CLOCK_MONOTONIC source, which represents steady,
 * non-decreasing elapsed time unaffected by system wall-clock adjustments.
 *
 * @param[in] void This function takes no parameters.
 * @return uint64_t Current monotonic time in microseconds (us).
 */
static inline uint64_t get_monotonic_time_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000ULL + (uint64_t)ts.tv_nsec / 1000ULL;
}

#endif // __LIB_VBLUEZ_MACROS_H__