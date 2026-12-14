#include "i18n.h"
#include <cstdarg>
#include <cstdio>

Lang language = PT;

static const char* const TABLE[S_COUNT][LANG_COUNT] = {
#define X(id, pt, en, es) {pt, en, es},
    STRINGS(X)
#undef X
};

const char* tr(int id) { return TABLE[id][language]; }

std::string trf(int id, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, id);
    std::vsnprintf(buf, sizeof buf, tr(id), ap);
    va_end(ap);
    return buf;
}
