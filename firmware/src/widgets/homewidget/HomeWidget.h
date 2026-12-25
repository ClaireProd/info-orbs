#ifndef HOMEWIDGET_H
#define HOMEWIDGET_H

#include "GlobalTime.h"
#include "Utils.h"
#include "Widget.h"
#include "config_helper.h"
#include <HTTPClient.h>
#include <WiFiManager.h>
#include <atomic>

enum class WifiState {
    Idle,
    Connecting,
    Connected,
    Lost,
    Portal
};

enum class ApiStatus {
    Unknown,
    Paused,
    Loading,
    Online,
    Offline
};

enum class NetworkJob {
    None,
    Time,
    Api
};

class HomeWidget : public Widget {
public:
    HomeWidget(ScreenManager &manager);
    ~HomeWidget() override;
    void setup() override;
    void update(bool force = false) override;
    void draw(bool force = false) override;
    void buttonPressed(uint8_t buttonId, ButtonState state) override;
    String getName() override;

    bool isWifiConnected() { return m_wifiState == WifiState::Connected; }
    bool isTimeKnown() { return m_time != nullptr && m_time->getYear() > 2000; } // 1970 until the first NTP answer

private:
    void startWifi();
    void startPortal();
    void onWifiConnected();
    void onWifiLost();
    void loadData();
    void startJob(NetworkJob job);
    void finishJob();
    static void runJob(void *widget);
    ApiStatus getApiStatus();

    void displayWelcome(int displayIndex);
    void displayClock(int displayIndex);
    void displayApiStatus(int displayIndex);
    void displayWifiStatus(int displayIndex);
    void displayNetwork(int displayIndex);

    void clearDisplay(int displayIndex);
    void drawText(const String &text, int y, int size, uint32_t color);
    void drawRing(uint32_t color);
    void drawSpinner();
    void animateSpinners();
    bool isSpinning(int displayIndex);

    int getClockStamp() { return isTimeKnown() ? m_time->getHour() * 60 + m_time->getMinute() : -1; }
    void configureColors();

    // What we know
    WifiState m_wifiState{WifiState::Idle};
    ApiStatus m_apiStatus{ApiStatus::Unknown};
    GlobalTime *m_time{nullptr}; // Set by startWifi(): it needs the network layer
    WiFiManager m_wifiManager;
    String m_networkName;
    String m_portalName;
    unsigned long m_connectingSince{0};
    unsigned long m_lastApiCheck{0};
    unsigned long m_lastTimeSync{0};

    // Shared with the network task: while m_jobRunning is true, loop() must not touch m_time or the results
    NetworkJob m_job{NetworkJob::None};
    std::atomic<bool> m_jobRunning{false};
    ApiStatus m_apiResult{ApiStatus::Offline};
    bool m_timeSynced{false};

    // What is on the screens, to redraw only what changed
    WifiState m_drawnWifiState{WifiState::Idle};
    ApiStatus m_drawnApiStatus{ApiStatus::Unknown};
    int m_drawnClockStamp{-1};
    int m_spinnerAngle{180}; // TFT_eSPI angles: 0 is at the bottom, clockwise
    unsigned long m_lastSpinnerStep{0};

    ScreenMode m_screenMode = Dark;
    uint16_t m_foregroundColor;
    uint16_t m_foregroundSoftColor;
    uint16_t m_backgroundColor;

    const int centre = SCREEN_WIDTH / 2;
    const String httpRequestAddress = "https://queue-times.com/parks.json";
};
#endif // HOMEWIDGET_H
