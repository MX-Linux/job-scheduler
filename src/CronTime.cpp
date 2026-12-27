/*
   Copyright (C) 2005 korewaisai
   korewaisai@yahoo.co.jp

   This program is free software; you can redistribute it and/or
   modify it under the terms of the GNU General Public License
   as published by the Free Software Foundation; either version 2
   of the License, or (at your option) any later version.
*/
#include "CronTime.h"

#include <QtCore>
#include <algorithm>
#include <ranges>

static const QStringList WeekNames = {"sun", "mon", "tue", "wed", "thu", "fri", "sat", "sun"};
static const QStringList MonthNames
    = {"jan", "feb", "mar", "apr", "may", "jun", "jul", "aug", "sep", "oct", "nov", "dec"};

inline QString upcaseHead(const QString &str)
{
    return str.at(0).toUpper() + str.mid(1);
}

CronTime::CronTime(const QString &tstr)
{
    bValid = false;
    QString str = tstr.toLower();
    if (!str.isEmpty() && str.at(0) == '@') {
        QString s = str.mid(1);
        if (s == QLatin1String("hourly")) {
            str = QStringLiteral("0 * * * *");
        } else if (s == QLatin1String("daily") || s == QLatin1String("midnight")) {
            str = QStringLiteral("0 0 * * *");
        } else if (s == QLatin1String("weekly")) {
            str = QStringLiteral("0 0 * * 0");
        } else if (s == QLatin1String("monthly")) {
            str = QStringLiteral("0 0 1 * *");
        } else if (s == QLatin1String("yearly") || s == QLatin1String("annually")) {
            str = QStringLiteral("0 0 1 1 *");
        } else if (s == QLatin1String("reboot")) {
            reboot = true;
            bValid = true;
            return;
        }
    }
    static const QRegularExpression separator(QStringLiteral("[ \\t]+"));
    QStringList slist = str.split(separator, Qt::SkipEmptyParts);

    if (slist.size() != 5) {
        qDebug() << "CronTime::CronTime Invalid Item count:" << slist.size();
        return;
    }
    minute = toBit(0, 60, slist.at(0));
    if (minute.isEmpty()) {
        qDebug() << "CronTime::CronTime Invalid Minute Format:" << slist.at(0);
        return;
    }
    hour = toBit(0, 24, slist.at(1));
    if (hour.isEmpty()) {
        qDebug() << "CronTime::CronTime Invalid Hour Format:" << slist.at(1);
        return;
    }
    day = toBit(1, 31, slist.at(2));
    if (day.isEmpty()) {
        qDebug() << "CronTime::CronTime Invalid Day Format:" << slist.at(2);
        return;
    }
    month = toBit(1, 12, slist.at(3), MonthNames);
    if (month.isEmpty()) {
        qDebug() << "CronTime::CronTime Invalid Month Format:" << slist.at(3);
        return;
    }
    week = toBit(0, 8, slist.at(4), WeekNames);
    if (week.isEmpty()) {
        qDebug() << "CronTime::CronTime Invalid Week Format:" << slist.at(4);
        return;
    }
    if (week.at(7)) {
        week[0] = true;
    }
    if (week.at(0)) {
        week[7] = true;
    }

    originalMinute = slist.at(0);
    originalHour = slist.at(1);
    originalDay = slist.at(2);
    fixedClockTime = !originalMinute.startsWith('*') && !originalHour.startsWith('*');
    originalWeek = slist.at(4);
    for (int i = 0; i < 7; ++i) {
        originalWeek.replace(WeekNames.at(i), QString::number(i));
    }
    originalMinuteBits = minute;
    originalHourBits = hour;
    originalDayBits = day;
    originalWeekBits = week;
    bValid = true;
}

bool CronTime::isValid() const
{
    return bValid;
}

QString CronTime::toString(bool literal) const
{
    if (!bValid) {
        return {};
    }
    if (reboot) {
        return QStringLiteral("@reboot");
    }

    // Debian cron treats leading '*' differently across clock changes.
    const QString minutes = minute == originalMinuteBits ? originalMinute : toString(minute, 0, originalMinute.startsWith('*'));
    const QString hours = hour == originalHourBits ? originalHour : toString(hour, 0, originalHour.startsWith('*'));
    // A leading '*' changes how cron combines the two day fields.
    const QString dom = day == originalDayBits ? originalDay : toString(day, 1, originalDay.startsWith('*'));
    const QString dow = week == originalWeekBits ? originalWeek : toString(week, 0, originalWeek.startsWith('*'));
    const QString months = toString(month, 1);
    return QStringList{minutes, hours, dom,
                       literal ? toMonthLiteral(months) : months, literal ? toWeekLiteral(dow) : dow}.join(' ');
}

QBitArray CronTime::toBit(int start, int num, const QString &field, const QStringList &names)
{
    static const QRegularExpression term(
        QStringLiteral(R"(\A(\*|[0-9]+|[a-z]{3})(?:-([0-9]+|[a-z]{3}))?(?:/([0-9]+))?\z)"));
    const auto endpoint = [&](const QString &token) {
        bool ok = false;
        const int value = token.toInt(&ok);
        if (ok) {
            return value - start;
        }
        return static_cast<int>(names.indexOf(token));
    };

    QBitArray bits(num);
    for (const QString &part : field.split(',')) {
        const auto match = term.match(part);
        if (!match.hasMatch()) {
            return {};
        }
        const bool wildcard = match.captured(1) == QLatin1String("*");
        const bool range = !match.captured(2).isEmpty();
        const bool stepped = !match.captured(3).isEmpty();
        if ((wildcard && range) || (stepped && !wildcard && !range)) {
            return {};
        }
        const int first = wildcard ? 0 : endpoint(match.captured(1));
        int last = wildcard ? num - 1 : first;
        if (range) {
            last = endpoint(match.captured(2));
        }
        const int step = stepped ? match.captured(3).toInt() : 1;
        if (first < 0 || last < first || last >= num || step < 1) {
            return {};
        }
        for (int i = first; i <= last; ++i) {
            if ((i - first) % step == 0) {
                bits.setBit(i);
            }
        }
    }
    return bits;
}

QString CronTime::toTimeString(int start, int cnt, int interval)
{

    if (cnt == 1) {
        return QStringLiteral("%1").arg(start);
    }

    if (cnt == 2) {
        return QStringLiteral("%1,%2").arg(start).arg(start + interval);
    }

    if (interval == 1) {
        return QStringLiteral("%1-%2").arg(start).arg(start + cnt - 1);
    }

    return QStringLiteral("%1-%2/%3").arg(start).arg(start + (cnt - 1) * interval).arg(interval);
}

QString CronTime::toString(const QBitArray &bit, int start, bool allowSteppedWildcard)
{
    if (isFill(bit)) {
        return "*";
    }

    QStringList lst;
    int size = bit.size();
    if (size == 8) {
        size = 7;
    }
    int cnt = 0;
    int space_cnt = 0;
    int interval_cnt = 0;
    int first_pnt = 0;
    for (int i : std::views::iota(0, size)) {
        if (bit.at(i)) {
            if (cnt == 0) {
                first_pnt = i;
            } else if (cnt == 1) {
                interval_cnt = space_cnt;
            } else if (space_cnt != interval_cnt) {
                lst << toTimeString(first_pnt + start, cnt, interval_cnt + 1);
                first_pnt = i;
                interval_cnt = 0;
                cnt = 0;
            }
            cnt++;
            space_cnt = 0;
        } else {
            space_cnt++;
        }
    }
    if (allowSteppedWildcard && first_pnt == 0 && cnt > 2 && ((interval_cnt + 1) * cnt) >= size) {
        lst << QStringLiteral("*/%1").arg(interval_cnt + 1);
    } else {
        lst << toTimeString(first_pnt + start, cnt, interval_cnt + 1);
    }

    QString ret;
    for (const QString &s : std::as_const(lst)) {
        if (!ret.isEmpty()) {
            ret += ',';
        }
        ret += s;
    }

    return ret;
}

bool CronTime::isFill(const QBitArray &bit)
{
    bool ret = true;
    for (int i : std::views::iota(0, bit.size())) {
        if (!bit.at(i)) {
            ret = false;
            break;
        }
    }
    return ret;
}

QDateTime CronTime::getNextTime(const QDateTime &dtime, bool debianClock) const
{
    if (reboot || !bValid || !dtime.isValid()) {
        return {};
    }
    const QTimeZone zone = dtime.timeZone();
    if (!debianClock || !fixedClockTime || !zone.hasTransitions()) {
        return nextCalendarTime(dtime);
    }

    // Match the wall-clock fields on a calendar without gaps or repeated hours.
    // Then map that nominal time to the instant Debian cron will run it.
    QDateTime wall = nextCalendarTime(QDateTime(dtime.date(), dtime.time(), QTimeZone::utc()));
    while (wall.isValid()) {
        QDateTime next(wall.date(), wall.time(), zone);
        const auto transitions = zone.transitions(wall.addDays(-1), wall.addDays(1));
        for (const auto &transition : transitions) {
            const auto utc = transition.atUtc;
            const int oldOffset = zone.offsetFromUtc(utc.addSecs(-1));
            const int shift = transition.offsetFromUtc - oldOffset;
            const auto before = utc.addSecs(oldOffset);
            const auto after = utc.addSecs(transition.offsetFromUtc);
            if (wall < std::min(before, after) || wall >= std::max(before, after)) {
                continue;
            }
            if (std::abs(shift) >= 3 * 3600) {
                return nextCalendarTime(dtime);
            }
            if (shift > 0) {
                return utc.toTimeZone(zone);
            }
            // Only the first occurrence of a repeated local minute runs.
            next = wall.addSecs(-oldOffset).toTimeZone(zone);
            if (next <= dtime) {
                wall = before.addSecs(-60);
            }
            break;
        }
        if (next.isValid() && next > dtime) {
            return next;
        }
        wall = nextCalendarTime(wall);
    }
    return {};
}

QDateTime CronTime::nextCalendarTime(const QDateTime &dtime) const
{
    QDateTime tm = dtime.addMSecs(60000 - dtime.time().second() * 1000 - dtime.time().msec());
    QTime clear(0, 0);
    // Cron uses the spelling of the two day fields to choose OR versus AND.
    // A stepped wildcard and an explicit range can select identical bits.
    const bool bothDayFieldsRestricted = !originalDay.startsWith('*') && !originalWeek.startsWith('*');
    if (!bothDayFieldsRestricted) {
        static constexpr int maxDaysInMonth[12] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        bool possible = false;
        for (int m = 0; m < 12 && !possible; ++m) {
            if (!month.at(m)) {
                continue;
            }
            for (int d = 0; d < maxDaysInMonth[m]; ++d) {
                if (day.at(d)) {
                    possible = true;
                    break;
                }
            }
        }
        if (!possible) {
            return QDateTime();
        }
    }

    const int maxIterations = 10000;
    for (int i : std::views::iota(0, maxIterations)) {
        if (!month.at(tm.date().month() - 1)) {
            tm = tm.addMonths(1);
            tm.setTime(clear);
            tm.setDate(QDate(tm.date().year(), tm.date().month(), 1));
            continue;
        }

        const bool domMatch = day.at(tm.date().day() - 1);
        const bool dowMatch = week.at(tm.date().dayOfWeek());
        const bool dayMatch = bothDayFieldsRestricted ? (domMatch || dowMatch) : (domMatch && dowMatch);

        if (!dayMatch) {
            tm = tm.addDays(1);
            tm.setTime(clear);
            continue;
        } else if (!hour.at(tm.time().hour())) {
            tm = tm.addSecs(60 * (60 - tm.time().minute()));
            continue;
        } else if (!minute.at(tm.time().minute())) {
            tm = tm.addSecs(60);
            continue;
        }
        return tm;
    }
    return QDateTime();
}

QString CronTime::toWeekLiteral(const QString &str)
{
    QString ret = str;
    if (!str.contains(QRegularExpression(QStringLiteral("[/*]")))) {
        int sp = 0;
        int ep = 0;
        while (true) {
            if ((sp = ret.indexOf(QRegularExpression(QStringLiteral("[0-9]")))) == -1) {
                break;
            }
            if ((ep = ret.indexOf(QRegularExpression(QStringLiteral("[,-]")), sp)) == -1) {
                ep = ret.length();
            }
            int n = ret.mid(sp, ep - sp).toInt();
            if (n == 7 && sp > 0 && ret.at(sp - 1) == '-') {
                // "Sun" parses as zero and would turn 5-7 into a descending range.
                return str;
            }
            ret = ret.replace(sp, ep - sp, upcaseHead(WeekNames.at(n)));
        }
    }
    return ret;
}

QString CronTime::toMonthLiteral(const QString &str)
{
    QString ret = str;
    if (!str.contains(QRegularExpression(QStringLiteral("[/*]")))) {
        int sp = 0;
        int ep = 0;
        while (true) {
            if ((sp = ret.indexOf(QRegularExpression(QStringLiteral("[0-9]")))) == -1) {
                break;
            }
            if ((ep = ret.indexOf(QRegularExpression(QStringLiteral("[,-]")), sp)) == -1) {
                ep = ret.length();
            }

            int n = ret.mid(sp, ep - sp).toInt() - 1;
            ret = ret.replace(sp, ep - sp, upcaseHead(MonthNames.at(n)));
        }
    }
    return ret;
}
