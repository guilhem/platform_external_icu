// © 2026 Unicode, Inc. and others.
// License & terms of use: http://www.unicode.org/copyright.html
package android.icu.util;

import java.util.Date;

/** Experimental equinox-based French Republican calendar for years I–CCCIX. */
final class FrenchRepublicanCalendar extends Calendar {
    private static final long serialVersionUID = 1L;
    static final int YEAR_OFFSET = 1791;
    private static final int COMPLEMENTARY_DAYS = 12;

    // Gregorian September date of the autumn equinox in apparent solar time at the Paris
    // Observatory.
    // https://www.imcce.fr/newsletter/medias/2019/09/docs/Equinoxe_automne_1583_2999.pdf (UT):
    // add 2°20′14.025″ east × 240 s/degree and the NOAA equation of time before taking the date.
    // https://gml.noaa.gov/grad/solcalc/solareqns.PDF gives the fractional-year approximation.
    // The nearest equinox to apparent midnight in this range is over a minute away.
    // The extra years at both ends allow week-based years to overlap the supported date range.
    private static final byte[] SEPTEMBER_DAY = {
        23, 22, 22, 22, 23, 22, 22, 22, 23, 23, // 1791
        23, 23, 24, 23, 23, 23, 24, 23, 23, 23, // 1801
        23, 23, 23, 23, 23, 23, 23, 23, 23, 23, // 1811
        23, 23, 23, 23, 23, 23, 23, 23, 23, 23, // 1821
        23, 23, 23, 23, 23, 23, 23, 23, 23, 23, // 1831
        23, 23, 23, 22, 23, 23, 23, 22, 23, 23, // 1841
        23, 22, 23, 23, 23, 22, 23, 23, 23, 22, // 1851
        23, 23, 23, 22, 23, 23, 23, 22, 23, 23, // 1861
        23, 22, 22, 23, 23, 22, 22, 23, 23, 22, // 1871
        22, 23, 23, 22, 22, 23, 23, 22, 22, 23, // 1881
        23, 22, 22, 23, 23, 22, 22, 23, 23, 23, // 1891
        23, 24, 24, 23, 23, 23, 24, 23, 23, 23, // 1901
        24, 23, 23, 23, 24, 23, 23, 23, 24, 23, // 1911
        23, 23, 24, 23, 23, 23, 24, 23, 23, 23, // 1921
        24, 23, 23, 23, 23, 23, 23, 23, 23, 23, // 1931
        23, 23, 23, 23, 23, 23, 23, 23, 23, 23, // 1941
        23, 23, 23, 23, 23, 23, 23, 23, 23, 23, // 1951
        23, 23, 23, 23, 23, 23, 23, 22, 23, 23, // 1961
        23, 22, 23, 23, 23, 22, 23, 23, 23, 22, // 1971
        23, 23, 23, 22, 23, 23, 23, 22, 23, 23, // 1981
        23, 22, 23, 23, 23, 22, 23, 23, 23, 22, // 1991
        22, 23, 23, 22, 22, 23, 23, 22, 22, 23, // 2001
        23, 22, 22, 23, 23, 22, 22, 23, 23, 22, // 2011
        22, 23, 23, 22, 22, 23, 23, 22, 22, 22, // 2021
        23, 22, 22, 22, 23, 22, 22, 22, 23, 22, // 2031
        22, 22, 23, 22, 22, 22, 23, 22, 22, 22, // 2041
        23, 22, 22, 22, 23, 22, 22, 22, 23, 22, // 2051
        22, 22, 22, 22, 22, 22, 22, 22, 22, 22, // 2061
        22, 22, 22, 22, 22, 22, 22, 22, 22, 22, // 2071
        22, 22, 22, 22, 22, 22, 22, 22, 22, 22, // 2081
        22, 21, 22, 22, 22, 21, 22, 22, 22, 22, // 2091
        23, 23, // 2101
    };
    private static final int LAST_YEAR = SEPTEMBER_DAY.length - 3;

    FrenchRepublicanCalendar(TimeZone zone, ULocale locale) {
        super(zone, locale);
    }

    @Override
    public String getType() {
        return "frrev";
    }

    private int yearStart(long year) {
        if (year < 0 || year >= SEPTEMBER_DAY.length) {
            throw new RangeException("French Republican calendar year out of range: " + year);
        }
        return computeGregorianMonthStart((int) year + YEAR_OFFSET, SEPTEMBER)
                + SEPTEMBER_DAY[(int) year];
    }

    @Override
    protected int handleGetExtendedYear() {
        return internalGet(newerField(EXTENDED_YEAR, YEAR), 1);
    }

    @Override
    protected int handleComputeMonthStart(int year, int month, boolean useMonth) {
        long normalizedYear = (long) year + Math.floorDiv(month, 13);
        return yearStart(normalizedYear) + 30 * Math.floorMod(month, 13) - 1;
    }

    @Override
    protected int handleGetMonthLength(int year, int month) {
        if (Math.floorMod(month, 13) == COMPLEMENTARY_DAYS) {
            long normalizedYear = (long) year + Math.floorDiv(month, 13);
            return yearStart(normalizedYear + 1) - yearStart(normalizedYear) - 360;
        }
        return 30;
    }

    @Override
    protected void handleComputeFields(int julianDay) {
        if (julianDay < yearStart(1) || julianDay >= yearStart(LAST_YEAR + 1)) {
            throw new RangeException("French Republican calendar day out of range: " + julianDay);
        }
        int year = getGregorianYear() - YEAR_OFFSET;
        if (julianDay < yearStart(year)) {
            year--;
        }
        int dayOfYear = julianDay - yearStart(year);
        internalSet(ERA, 0);
        internalSet(YEAR, year);
        internalSet(EXTENDED_YEAR, year);
        internalSet(MONTH, dayOfYear / 30);
        internalSet(ORDINAL_MONTH, dayOfYear / 30);
        internalSet(DAY_OF_MONTH, dayOfYear % 30 + 1);
        internalSet(DAY_OF_YEAR, dayOfYear + 1);
    }

    private static final class RangeException extends IllegalArgumentException {
        private static final long serialVersionUID = 1L;

        RangeException(String message) {
            super(message);
        }
    }

    @Override
    public void roll(int field, int amount) {
        if (field != YEAR) {
            super.roll(field, amount);
            return;
        }
        int offset = amount % LAST_YEAR;
        if (offset == 0) {
            // Preserve the resolved instant across a time-zone overlap.
            return;
        }
        // Era zero is bounded in this calendar.
        set(YEAR, Math.floorMod(get(YEAR) - 1 + offset, LAST_YEAR) + 1);
        pinField(DAY_OF_MONTH);
    }

    @Override
    public int fieldDifference(Date when, int field) {
        Calendar target = (Calendar) clone();
        target.setTime(when);
        target.complete();
        return super.fieldDifference(when, field);
    }

    @Override
    long fieldDifferenceProbe(long startMs, int field, int amount) {
        boolean lenient = isLenient();
        try {
            return super.fieldDifferenceProbe(startMs, field, amount);
        } catch (RangeException e) {
            // A trial step can overshoot the ephemeris even when the target is inside it.
            setLenient(lenient);
            return amount > 0 ? Long.MAX_VALUE : Long.MIN_VALUE;
        }
    }

    @Override
    public long getTimeInMillis() {
        // Calendar normally allows an instant to be read without resolving its local date fields.
        complete();
        return super.getTimeInMillis();
    }

    // The generic week limit search steps out of the supported era at the first and last week.
    @Override
    public int getActualMinimum(int field) {
        if (field == WEEK_OF_MONTH) {
            return weekNumber(1, get(DAY_OF_MONTH), get(DAY_OF_WEEK));
        }
        return super.getActualMinimum(field);
    }

    @Override
    public int getActualMaximum(int field) {
        switch (field) {
            case WEEK_OF_MONTH:
                return weekNumber(
                        getActualMaximum(DAY_OF_MONTH), get(DAY_OF_MONTH), get(DAY_OF_WEEK));
            case DAY_OF_WEEK_IN_MONTH:
                return (getActualMaximum(DAY_OF_MONTH) + 6) / 7;
            case WEEK_OF_YEAR:
                int year = get(YEAR_WOY);
                return (firstWeekStart(year + 1) - firstWeekStart(year)) / 7;
            default:
                return super.getActualMaximum(field);
        }
    }

    private int firstWeekStart(int year) {
        int start = yearStart(year);
        int precedingDays = Math.floorMod(julianDayToDayOfWeek(start) - getFirstDayOfWeek(), 7);
        int firstWeek = start - precedingDays;
        return 7 - precedingDays < getMinimalDaysInFirstWeek() ? firstWeek + 7 : firstWeek;
    }

    @Override
    protected int getLimit(int field, int type) {
        if (field == JULIAN_DAY) {
            return type <= GREATEST_MINIMUM ? yearStart(1) : yearStart(LAST_YEAR + 1) - 1;
        }
        return super.getLimit(field, type);
    }

    @Override
    protected int handleGetLimit(int field, int type) {
        boolean minimum = type <= GREATEST_MINIMUM;
        switch (field) {
            case ERA:
                return 0;
            case YEAR:
            case EXTENDED_YEAR:
                return minimum ? 1 : LAST_YEAR;
            case YEAR_WOY:
                return minimum ? 0 : LAST_YEAR + 1;
            case MONTH:
            case ORDINAL_MONTH:
                return minimum ? 0 : COMPLEMENTARY_DAYS;
            case WEEK_OF_YEAR:
                return minimum ? 1 : (type == LEAST_MAXIMUM ? 52 : 53);
            case DAY_OF_MONTH:
                return minimum ? 1 : (type == LEAST_MAXIMUM ? 5 : 30);
            case DAY_OF_YEAR:
                return minimum ? 1 : (type == LEAST_MAXIMUM ? 365 : 366);
            case DAY_OF_WEEK_IN_MONTH:
                return minimum ? -1 : (type == LEAST_MAXIMUM ? 1 : 5);
            default:
                throw new IllegalArgumentException("Unsupported calendar field: " + field);
        }
    }

    @Override
    public String getTemporalMonthCode() {
        return get(MONTH) == COMPLEMENTARY_DAYS ? "M13" : super.getTemporalMonthCode();
    }

    @Override
    public void setTemporalMonthCode(String monthCode) {
        if ("M13".equals(monthCode)) {
            set(MONTH, COMPLEMENTARY_DAYS);
            set(IS_LEAP_MONTH, 0);
        } else {
            super.setTemporalMonthCode(monthCode);
        }
    }
}
