// © 2026 Unicode, Inc. and others.
// License & terms of use: http://www.unicode.org/copyright.html
package com.ibm.icu.dev.test.calendar;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertThrows;

import com.ibm.icu.text.DateFormat;
import com.ibm.icu.text.DateIntervalFormat;
import com.ibm.icu.util.Calendar;
import com.ibm.icu.util.DateInterval;
import com.ibm.icu.util.TimeZone;
import com.ibm.icu.util.ULocale;

import org.junit.Test;

import java.text.ParseException;
import java.time.Instant;
import java.time.LocalDate;
import java.util.Date;

public class FrenchRepublicanTest {
    private static final long DAY = 86400000L;

    private static Calendar calendar() {
        return Calendar.getInstance(TimeZone.GMT_ZONE, ULocale.forLanguageTag("fr-u-ca-frrev"));
    }

    private static void assertDate(LocalDate civil, int year, int month, int day) {
        Calendar cal = calendar();
        long millis = civil.toEpochDay() * DAY;
        cal.setTimeInMillis(millis);
        assertEquals(year, cal.get(Calendar.YEAR));
        assertEquals(month, cal.get(Calendar.MONTH) + 1);
        assertEquals(day, cal.get(Calendar.DATE));
        assertEquals(year + 1791, cal.getRelatedYear());
        cal.clear();
        cal.setLenient(false);
        cal.set(year, month - 1, day);
        assertEquals(millis, cal.getTimeInMillis());
    }

    @Test
    public void conversion() {
        assertEquals("frrev", calendar().getType());
        assertDate(LocalDate.of(1792, 9, 22), 1, 1, 1);
        assertDate(LocalDate.of(1794, 7, 27), 2, 11, 9);
        assertDate(LocalDate.of(1795, 9, 22), 3, 13, 6);
        assertDate(LocalDate.of(1806, 1, 1), 14, 4, 11);
        assertDate(LocalDate.of(1935, 9, 23), 144, 1, 1);
        assertDate(LocalDate.of(1997, 9, 23), 206, 1, 1);
        assertDate(LocalDate.of(2026, 12, 2), 235, 3, 11);
        assertDate(LocalDate.of(2101, 9, 22), 309, 13, 6);
    }

    @Test
    public void complementaryDays() {
        Calendar cal = calendar();
        cal.clear();
        cal.set(3, 11, 30);
        cal.add(Calendar.MONTH, 1);
        assertEquals(6, cal.get(Calendar.DATE));
        assertEquals("M13", cal.getTemporalMonthCode());
        cal.add(Calendar.YEAR, 1);
        assertEquals(5, cal.get(Calendar.DATE));
        assertEquals(5, cal.getActualMaximum(Calendar.DAY_OF_MONTH));
        cal.add(Calendar.DATE, 1);
        assertEquals(5, cal.get(Calendar.YEAR));
        assertEquals(0, cal.get(Calendar.MONTH));
        assertEquals(1, cal.get(Calendar.DATE));
        cal.clear();
        cal.setLenient(false);
        cal.set(1, 0, 6);
        cal.setTemporalMonthCode("M13");
        assertThrows(IllegalArgumentException.class, cal::getTimeInMillis);
    }

    @Test
    public void frenchLongDates() throws ParseException {
        DateFormat format =
                DateFormat.getDateInstance(
                        DateFormat.LONG, ULocale.forLanguageTag("fr-u-ca-frrev"));
        format.setTimeZone(TimeZone.GMT_ZONE);
        format.setLenient(false);
        assertFormat(format, LocalDate.of(1792, 9, 22), "1 vendémiaire an 1");
        assertFormat(format, LocalDate.of(1795, 9, 22), "6 sans-culottide an 3");
        assertFormat(format, LocalDate.of(2026, 12, 2), "11 frimaire an 235");
    }

    @Test
    public void skeletons() throws ParseException {
        LocalDate civil = LocalDate.of(2026, 12, 2);
        for (String language : new String[] {"fr", "en"}) {
            ULocale locale = ULocale.forLanguageTag(language + "-u-ca-frrev");
            boolean french = language.equals("fr");
            DateFormat full = DateFormat.getInstanceForSkeleton("yMMMMd", locale);
            full.setTimeZone(TimeZone.GMT_ZONE);
            full.setLenient(false);
            assertFormat(full, civil, french ? "11 frimaire an 235" : "Frimaire 11, Year 235");
            DateFormat year = DateFormat.getInstanceForSkeleton("y", locale);
            year.setTimeZone(TimeZone.GMT_ZONE);
            assertEquals(
                    french ? "an 235" : "Year 235",
                    year.format(new Date(civil.toEpochDay() * DAY)));

            DateIntervalFormat range = DateIntervalFormat.getInstance("yMMMd", locale);
            range.setTimeZone(TimeZone.GMT_ZONE);
            DateInterval interval =
                    new DateInterval(
                            LocalDate.of(2026, 9, 1).toEpochDay() * DAY, civil.toEpochDay() * DAY);
            assertEquals(
                    french
                            ? "15 fructidor an 234\u2009–\u200911 frimaire an 235"
                            : "Fructidor 15, Year 234\u2009–\u2009Frimaire 11, Year 235",
                    range.format(interval));
        }
    }

    private static void assertFormat(DateFormat format, LocalDate civil, String text)
            throws ParseException {
        Date instant = new Date(civil.toEpochDay() * DAY);
        assertEquals(text, format.format(instant));
        assertEquals(instant, format.parse(text));
    }

    @Test
    public void fieldDifferencesAtBothEnds() {
        LocalDate first = LocalDate.of(1792, 9, 22);
        LocalDate last = LocalDate.of(2101, 9, 22);
        assertDifference(first.plusDays(3), first, Calendar.DATE, -3, first);
        assertDifference(last.minusDays(3), last, Calendar.DATE, 3, last);
        assertDifference(first, last, Calendar.MONTH, 4016, last.minusDays(5));
        assertDifference(last, first, Calendar.MONTH, -4016, first.plusDays(5));
        assertDifference(first, last, Calendar.YEAR, 308, LocalDate.of(2100, 9, 22));
        assertDifference(last, first, Calendar.YEAR, -308, LocalDate.of(1793, 9, 21));
        assertDifference(last.minusDays(3), last, Calendar.MONTH, 0, last.minusDays(3));
        Calendar cal = calendar();
        cal.setTimeInMillis(first.toEpochDay() * DAY);
        Date outside = new Date(last.plusDays(1).toEpochDay() * DAY);
        assertThrows(
                IllegalArgumentException.class, () -> cal.fieldDifference(outside, Calendar.DATE));
        assertEquals(first.toEpochDay() * DAY, cal.getTimeInMillis());
    }

    private static void assertDifference(
            LocalDate start, LocalDate target, int field, int delta, LocalDate reached) {
        for (boolean lenient : new boolean[] {false, true}) {
            Calendar cal = calendar();
            cal.setLenient(lenient);
            cal.setTimeInMillis(start.toEpochDay() * DAY);
            assertEquals(delta, cal.fieldDifference(new Date(target.toEpochDay() * DAY), field));
            assertEquals(reached.toEpochDay() * DAY, cal.getTimeInMillis());
            assertEquals(lenient, cal.isLenient());
        }
    }

    @Test
    public void rollYearWrapsWithinEra() {
        Calendar cal = calendar();
        cal.clear();
        cal.setLenient(false);
        cal.set(1, 3, 17, 14, 25, 36);
        long first = cal.getTimeInMillis();

        cal.roll(Calendar.YEAR, -1);
        assertEquals(309, cal.get(Calendar.YEAR));
        assertEquals(3, cal.get(Calendar.MONTH));
        assertEquals(17, cal.get(Calendar.DATE));
        assertEquals(14, cal.get(Calendar.HOUR_OF_DAY));

        cal.roll(Calendar.YEAR, 1);
        assertEquals(first, cal.getTimeInMillis());
        cal.roll(Calendar.YEAR, -309);
        assertEquals(first, cal.getTimeInMillis());
        cal.roll(Calendar.YEAR, 310);
        assertEquals(2, cal.get(Calendar.YEAR));
    }

    @Test
    public void rollYearKeepsInstantAfterFullCycle() {
        Calendar cal = calendar();
        cal.setTimeZone(TimeZone.getTimeZone("Europe/Paris"));
        long instant = Instant.parse("2026-10-25T00:15:00Z").toEpochMilli();
        for (int amount : new int[] {309, -309}) {
            cal.setTimeInMillis(instant);
            cal.roll(Calendar.YEAR, amount);
            assertEquals(instant, cal.getTimeInMillis());
        }
    }

    @Test
    public void rollYearPinsComplementaryDay() {
        Calendar cal = calendar();
        cal.clear();
        cal.setLenient(false);
        cal.set(309, 12, 6);
        cal.roll(Calendar.YEAR, 1);
        assertEquals(1, cal.get(Calendar.YEAR));
        assertEquals(12, cal.get(Calendar.MONTH));
        assertEquals(5, cal.get(Calendar.DATE));
    }

    @Test
    public void boundaries() {
        Calendar cal = calendar();
        cal.setTimeInMillis(LocalDate.of(1792, 9, 22).toEpochDay() * DAY);
        assertEquals(1, cal.get(Calendar.YEAR));
        assertEquals(0, cal.get(Calendar.YEAR_WOY));
        assertEquals(52, cal.getActualMaximum(Calendar.WEEK_OF_YEAR));
        cal.setTimeInMillis(LocalDate.of(2101, 9, 22).toEpochDay() * DAY);
        assertEquals(1, cal.getActualMaximum(Calendar.DAY_OF_WEEK_IN_MONTH));
        assertEquals(1, cal.getActualMaximum(Calendar.WEEK_OF_MONTH));
        cal.setTimeInMillis(LocalDate.of(1792, 9, 22).toEpochDay() * DAY - 1);
        assertThrows(IllegalArgumentException.class, cal::getTimeInMillis);
        cal.clear();
        cal.set(309, 12, 7);
        assertThrows(IllegalArgumentException.class, cal::getTimeInMillis);
        cal.clear();
        cal.set(Calendar.JULIAN_DAY, cal.getMaximum(Calendar.JULIAN_DAY) + 1);
        assertThrows(IllegalArgumentException.class, cal::getTimeInMillis);
    }
}
