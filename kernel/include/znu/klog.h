#ifndef ZNU_KLOG_H
#define ZNU_KLOG_H

#include <stdarg.h>
#include <stdbool.h>

/* A sink receives every log character (serial port, framebuffer console, ...). */
typedef void (*klog_sink_fn)(char c);

enum klog_level { KLOG_DEBUG, KLOG_INFO, KLOG_WARN, KLOG_ERROR };

bool klog_register_sink(klog_sink_fn fn);
void kvprintf(const char *fmt, va_list ap);
void kprintf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void klog(enum klog_level level, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));

#define kdebug(...) klog(KLOG_DEBUG, __VA_ARGS__)
#define kinfo(...)  klog(KLOG_INFO,  __VA_ARGS__)
#define kwarn(...)  klog(KLOG_WARN,  __VA_ARGS__)
#define kerror(...) klog(KLOG_ERROR, __VA_ARGS__)

#endif
