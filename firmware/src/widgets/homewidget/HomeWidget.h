#ifndef HOMEWIDGET_H
#define HOMEWIDGET_H

#include "GlobalTime.h"
#include "Utils.h"
#include "Widget.h"
#include "config_helper.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <TJpg_Decoder.h>
#include <atomic>

enum class ApiStatus { Unknown,
                       Online,
                       Offline };

class HomeWidget : public Widget {
public:
    HomeWidget(ScreenManager &manager);
    void setup() override;
    void update(bool force = false) override;
    void draw(bool force = false) override;
    String getName() override;
    void drawOffline();

private:
    void displayWelcome(int displayIndex);
    void displayClock(int displayIndex);
    void displayApiStatus(int displayIndex);
    void displayWifiStatus(int displayWifiIndex, int displayNetworkIndex);
    void drawStatusRing(int displayIndex, uint32_t color);
    bool isWifiConnected();
    bool isTimeKnown();
    ApiStatus getVisibleApiStatus();
    bool getApiStatus();
    static void pingTask(void *parameter);
    int getClockStamp();
    void configureColors();
    void buttonPressed(uint8_t buttonId, ButtonState state);

    GlobalTime *m_time{nullptr}; // Set by setup(), once WiFi is started
    int8_t m_mode;

    ScreenMode m_screenMode = Dark;
    uint16_t m_foregroundColor;
    uint16_t m_foregroundSoftColor;
    uint16_t m_backgroundColor;
    uint16_t m_invertedForegroundColor;
    uint16_t m_invertedSoftForegroundColor;
    uint16_t m_invertedBackgroundColor;

    const long m_pingDelay = 300000; // 5 minutes
    unsigned long m_pingDelayPrev = 0;

    std::atomic<ApiStatus> m_apiStatus{ApiStatus::Unknown};
    std::atomic<bool> m_pingRunning{false};
    ApiStatus m_drawnApiStatus = ApiStatus::Unknown;
    bool m_drawnWifiConnected = false;

    const int centre = SCREEN_WIDTH / 2;

    int m_clockStamp = 0;

    const String httpRequestAddress = "https://queue-times.com/parks.json";
};
#endif // HOMEWIDGET_H
