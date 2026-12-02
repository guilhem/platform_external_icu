// © 2026 Unicode, Inc. and others.
// License & terms of use: http://www.unicode.org/copyright.html
#include "frrevcal.h"

#if !UCONFIG_NO_FORMATTING
#include "cstring.h"
#include "gregoimp.h"
#include "umutex.h"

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
        status = U_ILLEGAL_ARGUMENT_ERROR;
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
        status = U_ILLEGAL_ARGUMENT_ERROR;
    }
    return julianDay;
}

void FrenchRepublicanCalendar::handleComputeFields(int32_t julianDay, UErrorCode& status) {
    if (!supportedDay(julianDay)) {
        status = U_ILLEGAL_ARGUMENT_ERROR;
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
