// © 2026 Unicode, Inc. and others.
// License & terms of use: http://www.unicode.org/copyright.html
#include "frrevcal.h"

#if !UCONFIG_NO_FORMATTING
#include "cstring.h"
#include "gregoimp.h"
#include "umutex.h"

#include <algorithm>
#include <limits>

U_NAMESPACE_BEGIN
namespace {

constexpr uint8_t kSeptemberDay[] = {
#include "frrevequinoxes.h"
};
constexpr int32_t kYearOffset = 1791;
constexpr int32_t kLastYear = UPRV_LENGTHOF(kSeptemberDay) - 3;
static_assert(kLastYear > 1, "The equinox table must include years around the supported period.");

// The extra equinoxes before and after the supported range are used for week fields.
int32_t yearStart(int32_t year) {
    U_ASSERT(year >= 0 && year < UPRV_LENGTHOF(kSeptemberDay));
    return static_cast<int32_t>(Grego::fieldsToDay(year + kYearOffset, UCAL_SEPTEMBER,
                                                   kSeptemberDay[year])) + kEpochStartAsJulianDay;
}

bool supportedDay(int32_t julianDay) {
    return julianDay >= yearStart(1) && julianDay < yearStart(kLastYear + 1);
}

}  // namespace

UOBJECT_DEFINE_RTTI_IMPLEMENTATION(FrenchRepublicanCalendar)
IMPL_SYSTEM_DEFAULT_CENTURY(FrenchRepublicanCalendar, "@calendar=frrev")

FrenchRepublicanCalendar::FrenchRepublicanCalendar(const Locale& locale, UErrorCode& status)
        : Calendar(TimeZone::forLocaleOrDefault(locale), locale, status) {
    setTimeInMillis(getNow(), status);
}

FrenchRepublicanCalendar* FrenchRepublicanCalendar::clone() const {
    return new FrenchRepublicanCalendar(*this);
}

const char* FrenchRepublicanCalendar::getType() const {
    return "frrev";
}

int32_t FrenchRepublicanCalendar::getRelatedYear(UErrorCode& status) const {
    int32_t year = get(UCAL_EXTENDED_YEAR, status);
    return U_SUCCESS(status) ? year + kYearOffset : 0;
}

void FrenchRepublicanCalendar::setRelatedYear(int32_t year) {
    set(UCAL_EXTENDED_YEAR, year > kYearOffset ? year - kYearOffset : 0);
}

int32_t FrenchRepublicanCalendar::handleGetExtendedYear(UErrorCode&) {
    return internalGet(newerField(UCAL_EXTENDED_YEAR, UCAL_YEAR), 1);
}

int64_t FrenchRepublicanCalendar::handleComputeMonthStart(int32_t year, int32_t month,
                                                          UBool, UErrorCode& status) const {
    int32_t monthInYear;
    int64_t normalizedYear = static_cast<int64_t>(year)
            + ClockMath::floorDivide(month, 13, &monthInYear);
    if (normalizedYear < 0 || normalizedYear >= UPRV_LENGTHOF(kSeptemberDay)) {
        setRangeError(status);
        return 0;
    }
    return yearStart(static_cast<int32_t>(normalizedYear)) + 30 * monthInYear - 1;
}

int32_t FrenchRepublicanCalendar::handleGetYearLength(int32_t year) const {
    if (year < 0 || year >= UPRV_LENGTHOF(kSeptemberDay) - 1) {
        return 0;
    }
    return yearStart(year + 1) - yearStart(year);
}

int32_t FrenchRepublicanCalendar::handleComputeJulianDay(UCalendarDateFields field,
                                                        UErrorCode& status) {
    int32_t julianDay = Calendar::handleComputeJulianDay(field, status);
    if (U_SUCCESS(status) && !supportedDay(julianDay)) {
        setRangeError(status);
    }
    return julianDay;
}

void FrenchRepublicanCalendar::handleComputeFields(int32_t julianDay, UErrorCode& status) {
    if (!supportedDay(julianDay)) {
        setRangeError(status);
        return;
    }
    int32_t year = getGregorianYear() - kYearOffset;
    if (julianDay < yearStart(year)) {
        --year;
    }
    int32_t dayOfYear = julianDay - yearStart(year);
    internalSet(UCAL_ERA, 0);
    internalSet(UCAL_YEAR, year);
    internalSet(UCAL_EXTENDED_YEAR, year);
    internalSet(UCAL_MONTH, dayOfYear / 30);
    internalSet(UCAL_ORDINAL_MONTH, dayOfYear / 30);
    internalSet(UCAL_DATE, dayOfYear % 30 + 1);
    internalSet(UCAL_DAY_OF_YEAR, dayOfYear + 1);
}

void FrenchRepublicanCalendar::setRangeError(UErrorCode& status) const {
    if (U_SUCCESS(status)) {
        if (fProbeOutOfRange != nullptr) {
            *fProbeOutOfRange = true;
        }
        status = U_ILLEGAL_ARGUMENT_ERROR;
    }
}

int32_t FrenchRepublicanCalendar::fieldDifference(UDate target, UCalendarDateFields field,
                                                   UErrorCode& status) {
    get(UCAL_JULIAN_DAY, status);
    if (U_FAILURE(status)) {
        return 0;
    }
    FrenchRepublicanCalendar targetCalendar(*this);
    targetCalendar.setTimeInMillis(target, status);
    targetCalendar.get(UCAL_JULIAN_DAY, status);
    return Calendar::fieldDifference(target, field, status);
}

UDate FrenchRepublicanCalendar::fieldDifferenceProbe(UDate start, UCalendarDateFields field,
                                                      int32_t amount, UErrorCode& status) {
    bool outside = false;
    fProbeOutOfRange = &outside;
    const bool lenient = isLenient();
    UErrorCode probeStatus = status;
    setTimeInMillis(start, probeStatus);
    add(field, amount, probeStatus);
    get(UCAL_JULIAN_DAY, probeStatus);
    const UDate result = getTimeInMillis(probeStatus);
    setLenient(lenient);
    fProbeOutOfRange = nullptr;

    // An ephemeris boundary bounds the search. Other calculation errors still propagate.
    if (outside) {
        const UDate infinity = std::numeric_limits<UDate>::infinity();
        return amount > 0 ? infinity : -infinity;
    }
    status = probeStatus;
    return result;
}

int32_t FrenchRepublicanCalendar::firstWeekStart(int32_t periodStart) const {
    const int32_t preceding = (julianDayToDayOfWeek(periodStart) - getFirstDayOfWeek() + 7) % 7;
    return periodStart - preceding + (7 - preceding < getMinimalDaysInFirstWeek() ? 7 : 0);
}

int32_t FrenchRepublicanCalendar::getActualMinimum(UCalendarDateFields field,
                                                     UErrorCode& status) const {
    if (field != UCAL_WEEK_OF_MONTH) {
        return Calendar::getActualMinimum(field, status);
    }
    const int32_t monthStart = get(UCAL_JULIAN_DAY, status) - get(UCAL_DATE, status) + 1;
    return U_SUCCESS(status) && monthStart >= firstWeekStart(monthStart) ? 1 : 0;
}

int32_t FrenchRepublicanCalendar::getActualMaximum(UCalendarDateFields field,
                                                     UErrorCode& status) const {
    if (field == UCAL_WEEK_OF_YEAR) {
        const int32_t year = get(UCAL_YEAR_WOY, status);
        if (U_FAILURE(status)) {
            return 0;
        }
        return (firstWeekStart(yearStart(year + 1)) - firstWeekStart(yearStart(year))) / 7;
    }
    if (field == UCAL_WEEK_OF_MONTH || field == UCAL_DAY_OF_WEEK_IN_MONTH) {
        const int32_t year = get(UCAL_EXTENDED_YEAR, status);
        const int32_t month = get(UCAL_MONTH, status);
        if (U_FAILURE(status)) {
            return 0;
        }
        const int32_t length = handleGetMonthLength(year, month, status);
        if (field == UCAL_DAY_OF_WEEK_IN_MONTH) {
            return U_SUCCESS(status) ? (length + 6) / 7 : 0;
        }
        const int32_t monthStart = get(UCAL_JULIAN_DAY, status) - get(UCAL_DATE, status) + 1;
        return U_SUCCESS(status)
                ? ClockMath::floorDivide(monthStart + length - 1 - firstWeekStart(monthStart), 7) + 1
                : 0;
    }
    return Calendar::getActualMaximum(field, status);
}

void FrenchRepublicanCalendar::roll(UCalendarDateFields field, int32_t amount, UErrorCode& status) {
    if (field != UCAL_YEAR) {
        Calendar::roll(field, amount, status);
        return;
    }
    const int32_t change = amount % kLastYear;
    if (U_FAILURE(status) || change == 0) {
        return;
    }
    const int32_t year = get(UCAL_YEAR, status);
    const int32_t month = get(UCAL_MONTH, status);
    const int32_t day = get(UCAL_DATE, status);
    if (U_FAILURE(status)) {
        return;
    }
    const int32_t wrappedYear = (year - 1 + change + kLastYear) % kLastYear + 1;
    const int32_t monthLength = handleGetMonthLength(wrappedYear, month, status);
    if (U_SUCCESS(status)) {
        set(UCAL_YEAR, wrappedYear);
        set(UCAL_DATE, std::min(day, monthLength));
    }
}

int32_t FrenchRepublicanCalendar::getLimit(UCalendarDateFields field, ELimitType type) const {
    if (field == UCAL_JULIAN_DAY) {
        return type <= UCAL_LIMIT_GREATEST_MINIMUM ? yearStart(1) : yearStart(kLastYear + 1) - 1;
    }
    return Calendar::getLimit(field, type);
}

int32_t FrenchRepublicanCalendar::handleGetLimit(UCalendarDateFields field, ELimitType type) const {
    bool minimum = type <= UCAL_LIMIT_GREATEST_MINIMUM;
    switch (field) {
        case UCAL_ERA: return 0;
        case UCAL_YEAR:
        case UCAL_EXTENDED_YEAR: return minimum ? 1 : kLastYear;
        case UCAL_YEAR_WOY: return minimum ? 0 : kLastYear + 1;
        case UCAL_MONTH:
        case UCAL_ORDINAL_MONTH: return minimum ? 0 : 12;
        case UCAL_WEEK_OF_YEAR: return minimum ? 1 : (type == UCAL_LIMIT_LEAST_MAXIMUM ? 52 : 53);
        case UCAL_DATE: return minimum ? 1 : (type == UCAL_LIMIT_LEAST_MAXIMUM ? 5 : 30);
        case UCAL_DAY_OF_YEAR: return minimum ? 1 : (type == UCAL_LIMIT_LEAST_MAXIMUM ? 365 : 366);
        case UCAL_DAY_OF_WEEK_IN_MONTH: return minimum ? -1 : (type == UCAL_LIMIT_LEAST_MAXIMUM ? 1 : 5);
        default: return -1;  // The Calendar base class supplies the remaining limits.
    }
}

const char* FrenchRepublicanCalendar::getTemporalMonthCode(UErrorCode& status) const {
    return get(UCAL_MONTH, status) == 12 ? "M13" : Calendar::getTemporalMonthCode(status);
}

void FrenchRepublicanCalendar::setTemporalMonthCode(const char* code, UErrorCode& status) {
    if (U_SUCCESS(status) && code != nullptr && uprv_strcmp(code, "M13") == 0) {
        set(UCAL_MONTH, 12);
        set(UCAL_IS_LEAP_MONTH, 0);
        return;
    }
    Calendar::setTemporalMonthCode(code, status);
}

U_NAMESPACE_END
#endif
