// © 2026 Unicode, Inc. and others.
// License & terms of use: http://www.unicode.org/copyright.html
#ifndef FRREVCAL_H
#define FRREVCAL_H

#include "unicode/calendar.h"

#if !UCONFIG_NO_FORMATTING
U_NAMESPACE_BEGIN

/** French Republican calendar using September equinoxes in Paris apparent solar time. */
class FrenchRepublicanCalendar final : public Calendar {
public:
    FrenchRepublicanCalendar(const Locale& locale, UErrorCode& status);
    FrenchRepublicanCalendar* clone() const override;
    const char* getType() const override;
    UClassID getDynamicClassID() const override;
    static UClassID U_EXPORT2 getStaticClassID();
    const char* getTemporalMonthCode(UErrorCode& status) const override;
    void setTemporalMonthCode(const char* code, UErrorCode& status) override;
    int32_t getRelatedYear(UErrorCode& status) const override;
    void setRelatedYear(int32_t year) override;
    int32_t fieldDifference(UDate target, UCalendarDateFields field, UErrorCode& status) override;
    int32_t getActualMinimum(UCalendarDateFields field, UErrorCode& status) const override;
    int32_t getActualMaximum(UCalendarDateFields field, UErrorCode& status) const override;
    void roll(UCalendarDateFields field, int32_t amount, UErrorCode& status) override;

protected:
    int32_t getLimit(UCalendarDateFields field, ELimitType type) const override;
    int32_t handleGetLimit(UCalendarDateFields field, ELimitType type) const override;
    int32_t handleGetExtendedYear(UErrorCode& status) override;
    int64_t handleComputeMonthStart(int32_t year, int32_t month, UBool useMonth,
                                   UErrorCode& status) const override;
    int32_t handleComputeJulianDay(UCalendarDateFields field, UErrorCode& status) override;
    int32_t handleGetYearLength(int32_t year) const override;
    void handleComputeFields(int32_t julianDay, UErrorCode& status) override;
    DECLARE_OVERRIDE_SYSTEM_DEFAULT_CENTURY

private:
    friend class Calendar;
    UDate fieldDifferenceProbe(UDate start, UCalendarDateFields field, int32_t amount,
                               UErrorCode& status);
    void setRangeError(UErrorCode& status) const;
    int32_t firstWeekStart(int32_t periodStart) const;
    bool* fProbeOutOfRange = nullptr;
};

U_NAMESPACE_END
#endif
#endif
