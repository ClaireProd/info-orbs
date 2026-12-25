#ifndef TIME_H
#define TIME_H

#include "config_helper.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <NTPClient.h>
#include <TimeLib.h>

// Define locales
#define EN 0
#define DE 1
#define FR 2

#if LOCALE == DE // German
const char LOC_MONTH[12][10] = {"Januar", "Februar", "Maerz", "April", "Mai", "Juni", "Juli", "August", "September", "Oktober", "November", "Dezember"}; // Define german for month
const char LOC_WEEKDAY[7][11] = {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"}; // Define german for weekday
const char LOC_WEEKDAY_SHORT[7][5] = {"So.", "Mo.", "Di.", "Mi.", "Do.", "Fr.", "Sa."}; // German short weekday
const char LOC_MONTH_SHORT[12][6] = {"Jan.", "Feb.", "Maer.", "Apr.", "Mai", "Jun.", "Jul.", "Aug.", "Sep.", "Okt.", "Nov.", "Dez."}; // German short month
const String LOC_FORMAT_DAYMONTH = "%a %d. %B"; // in strftime format
const String LOC_LANG = "de";
#elif LOCALE == FR // French
const char LOC_MONTH[12][10] = {"Janvier", "Fevrier", "Mars", "Avril", "Mai", "Juin", "Juillet", "Aout", "Septembre", "Octobre", "Novembre", "Decembre"}; // Define french for month
const char LOC_WEEKDAY[7][11] = {"Dimanche", "Lundi", "Mardi", "Mercredi", "Jeudi", "Vendredi", "Samedi"}; // Define french for weekday, Sunday first like weekday()
const char LOC_WEEKDAY_SHORT[7][5] = {"Dim.", "Lun.", "Mar.", "Mer.", "Jeu.", "Ven.", "Sam."}; // French short weekday
const char LOC_MONTH_SHORT[12][6] = {"jan.", "fév.", "mars", "avril", "mai", "juin", "juil.", "août", "sept.", "oct.", "nov.", "déc."}; // French short month (no accents, like the other tables)
const String LOC_FORMAT_DAYMONTH = "%a %d %b"; // in strftime format
const String LOC_LANG = "fr";
#else // English
const char LOC_MONTH[12][10] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"}; // Define english for month
const char LOC_WEEKDAY[7][11] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"}; // Define english for weekday
const char LOC_WEEKDAY_SHORT[7][5] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"}; // English short weekday
const char LOC_MONTH_SHORT[12][6] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"}; // English short month
const String LOC_FORMAT_DAYMONTH = "%a %d %b"; // in strftime format, this will be overriden if WEATHER_UNITS_METRIC is not set
const String LOC_LANG = "en";
#endif

class GlobalTime {
public:
    static GlobalTime *getInstance();

    bool syncWithNetwork(); // Blocks while waiting for the servers
    void updateTime(); // Never blocks
    void getHourAndMinute(int &hour, int &minute);
    int getHour();
    int getHour24();
    String getHourPadded();
    int getMinute();
    String getMinutePadded();
    time_t getUnixEpoch();
    int getSecond();
    int getDay();
    int getMonth();
    String getMonthName();
    int getYear();
    String getTime();
    String getWeekday();
    String getDayAndMonth();
    bool isPM();
    bool getFormat24Hour();
    bool setFormat24Hour(bool format24hour);

private:
    GlobalTime();
    ~GlobalTime();

    static GlobalTime *m_instance;

    time_t m_unixEpoch;
    int m_hour = 0;
    int m_hour24 = 0;
    int m_minute = 0;
    int m_second = 0;
    int m_day = 0;
    int m_month = 0;
    String m_monthName;
    int m_year = 0;
    String m_time;
    String m_weekday;
    int m_timeZoneOffset = -1; // A value that will be overwritten by the API
    unsigned long m_nextTimeZoneUpdate = 0;

    WiFiUDP m_udp;
    NTPClient *m_timeClient{nullptr};

    unsigned long m_oneSecond = 1000;
    unsigned long m_updateTimer = 0;

    bool m_format24hour{FORMAT_24_HOUR};

    void getTimeZoneOffsetFromAPI();
};

#endif
