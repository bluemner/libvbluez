#ifndef __C_LOG_H__
#define __C_LOG_H__

///////////////////// DEBUG /////////////////////
#ifdef DEBUG

    #ifndef debug_printf
        #   define debug_printf(fmt, ...) ((void)0)
    #endif


///////////////////// PROD /////////////////////
#else

    #ifndef debug_printf
        #define  debug_printf printf 
    #endif
#ifndef perrorf
    #define perrorf(fmt, ...) \
        fprintf(stderr, fmt ": %s\n", ##__VA_ARGS__, strerror(errno))
#endif

#endif // DEBUG
#endif // __C_LOG_H__
