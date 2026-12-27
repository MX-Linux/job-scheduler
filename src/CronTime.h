/*
   Copyright (C) 2005 korewaisai
   korewaisai@yahoo.co.jp

   This program is free software; you can redistribute it and/or
   modify it under the terms of the GNU General Public License
   as published by the Free Software Foundation; either version 2
   of the License, or (at your option) any later version.
*/
#pragma once

#include <QBitArray>
#include <QDateTime>
#include <QStringList>

class CronTime
{
public:
    explicit CronTime(const QString &tstr);

    [[nodiscard]] QDateTime getNextTime(const QDateTime &dtime, bool debianClock = false) const;
    [[nodiscard]] bool isValid() const;
    [[nodiscard]] bool isReboot() const { return reboot; }
    [[nodiscard]] QString toString(bool literal = false) const;

    QBitArray minute;
    QBitArray hour;
    QBitArray day;
    QBitArray month;
    QBitArray week;
    static bool isFill(const QBitArray &bit);

private:
    bool reboot = false;
    bool fixedClockTime = false;
    bool bValid;
    QString originalMinute;
    QString originalHour;
    QString originalDay;
    QString originalWeek;
    QBitArray originalMinuteBits;
    QBitArray originalHourBits;
    QBitArray originalDayBits;
    QBitArray originalWeekBits;
    QDateTime nextCalendarTime(const QDateTime &dtime) const;

    static QBitArray toBit(int start, int num, const QString &field, const QStringList &names = {});
    static QString toString(const QBitArray &bit, int start, bool allowSteppedWildcard = true);
    static QString toTimeString(int start, int cnt, int interval);
    static QString toWeekLiteral(const QString &str);
    static QString toMonthLiteral(const QString &str);
};
