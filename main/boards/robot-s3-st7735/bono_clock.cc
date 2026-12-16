#include "bono_clock.h"

#include <cstdio>
#include <ctime>

namespace {
const char* const kWeekdays[] = {"domingo", "lunes", "martes", "miercoles", "jueves", "viernes", "sabado"};
const char* const kMonths[] = {"enero", "febrero", "marzo", "abril", "mayo", "junio",
                               "julio", "agosto", "septiembre", "octubre", "noviembre", "diciembre"};
}  // namespace

bool ParseClockTime(const std::string& text, int& hour, int& minute) {
    int parsed_hour = 0;
    int parsed_minute = 0;
    char tail = 0;
    if (std::sscanf(text.c_str(), "%d:%d%c", &parsed_hour, &parsed_minute, &tail) != 2) {
        return false;
    }
    if (parsed_hour < 0 || parsed_hour > 23 || parsed_minute < 0 || parsed_minute > 59) {
        return false;
    }
    hour = parsed_hour;
    minute = parsed_minute;
    return true;
}

int64_t NextClockOccurrence(int64_t now_epoch, int hour, int minute) {
    const int64_t day_start = now_epoch - now_epoch % kSecondsPerDay;
    int64_t target = day_start + hour * 3600 + minute * 60;
    if (target <= now_epoch) {
        target += kSecondsPerDay;
    }
    return target;
}

std::string FormatSpanishDateTime(int64_t epoch) {
    const time_t seconds = static_cast<time_t>(epoch);
    struct tm parts {};
    gmtime_r(&seconds, &parts);
    char buffer[96];
    std::snprintf(buffer, sizeof(buffer), "%s %d de %s de %d, %02d:%02d", kWeekdays[parts.tm_wday], parts.tm_mday,
                  kMonths[parts.tm_mon], parts.tm_year + 1900, parts.tm_hour, parts.tm_min);
    return buffer;
}
