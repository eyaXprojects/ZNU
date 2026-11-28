/*
 * Kernel logging core. Supported formats: %d %i %u %x %p %s %c %%, with
 * optional '-' (strings), '0', width, and l/ll/z length modifiers.
 * No locking yet: single CPU, interrupts off. Locking arrives with SMP/IRQs.
 */
#include <stddef.h>
#include <stdint.h>
#include <znu/klog.h>

#define KLOG_MAX_SINKS 4

static klog_sink_fn sinks[KLOG_MAX_SINKS];
static unsigned sink_count;

bool klog_register_sink(klog_sink_fn fn)
{
    if (fn == NULL || sink_count >= KLOG_MAX_SINKS)
        return false;
    sinks[sink_count++] = fn;
    return true;
}

static void emit(char c)
{
    for (unsigned i = 0; i < sink_count; i++)
        sinks[i](c);
}

static void emit_pad(char c, int n)
{
    while (n-- > 0)
        emit(c);
}

static void emit_str(const char *s, int width, bool left)
{
    int len = 0;
    if (s == NULL)
        s = "(null)";
    while (s[len] != '\0')
        len++;
    if (!left)
        emit_pad(' ', width - len);
    for (int i = 0; i < len; i++)
        emit(s[i]);
    if (left)
        emit_pad(' ', width - len);
}

static void emit_num(uint64_t v, unsigned base, bool neg, int width, bool zero)
{
    static const char digits[] = "0123456789abcdef";
    char buf[24];
    int n = 0;

    do {
        buf[n++] = digits[v % base];
        v /= base;
    } while (v != 0);

    int len = n + (neg ? 1 : 0);
    if (!zero)
        emit_pad(' ', width - len);
    if (neg)
        emit('-');
    if (zero)
        emit_pad('0', width - len);
    while (n > 0)
        emit(buf[--n]);
}

void kvprintf(const char *fmt, va_list ap)
{
    for (; *fmt != '\0'; fmt++) {
        if (*fmt != '%') {
            emit(*fmt);
            continue;
        }
        fmt++;

        bool left = false, zero = false, wide = false;
        int width = 0;

        if (*fmt == '-') { left = true; fmt++; }
        if (*fmt == '0') { zero = true; fmt++; }
        while (*fmt >= '0' && *fmt <= '9')
            width = width * 10 + (*fmt++ - '0');
        while (*fmt == 'l' || *fmt == 'z') { wide = true; fmt++; }

        switch (*fmt) {
        case 'd':
        case 'i': {
            int64_t v = wide ? va_arg(ap, long) : va_arg(ap, int);
            uint64_t u = (v < 0) ? 0 - (uint64_t)v : (uint64_t)v;
            emit_num(u, 10, v < 0, width, zero);
            break;
        }
        case 'u':
            emit_num(wide ? va_arg(ap, unsigned long) : va_arg(ap, unsigned int),
                     10, false, width, zero);
            break;
        case 'x':
            emit_num(wide ? va_arg(ap, unsigned long) : va_arg(ap, unsigned int),
                     16, false, width, zero);
            break;
        case 'p':
            emit('0');
            emit('x');
            emit_num((uintptr_t)va_arg(ap, void *), 16, false, 16, true);
            break;
        case 's':
            emit_str(va_arg(ap, const char *), width, left);
            break;
        case 'c':
            emit((char)va_arg(ap, int));
            break;
        case '%':
            emit('%');
            break;
        case '\0':
            return;
        default:
            emit('%');
            emit(*fmt);
            break;
        }
    }
}

void kprintf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    kvprintf(fmt, ap);
    va_end(ap);
}

void klog(enum klog_level level, const char *fmt, ...)
{
    static const char *const tags[] = { "DEBUG", " INFO", " WARN", "ERROR" };
    va_list ap;

    if ((unsigned)level > KLOG_ERROR)
        level = KLOG_ERROR;
    kprintf("[%s] ", tags[level]);
    va_start(ap, fmt);
    kvprintf(fmt, ap);
    va_end(ap);
    emit('\n');
}
