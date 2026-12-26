#ifndef SettingsWidget_H
#define SettingsWidget_H

#include "GlobalTime.h"
#include "Utils.h"
#include "Widget.h"
#include "config_helper.h"
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFiManager.h>
#include <atomic>

enum SettingsScreen {
    UNSET = -1,
    PARK,
    COASTER,
    LOOP,
    SAVE,
    INFOS
};

struct ParkInfo {
    uint16_t id;
    String name;
    String country;
};

struct CoasterInfo {
    uint16_t id;
    String name;
};

class SettingsWidget : public Widget {
public:
    SettingsWidget(ScreenManager &manager);
    ~SettingsWidget() override;
    void setup() override;
    void update(bool force = false) override;
    void draw(bool force = false) override;
    void buttonPressed(uint8_t buttonId, ButtonState state) override;
    String getName() override;
    bool isInCycle() override { return false; } // Only opened by holding OK

private:
    void displayPark(int displayIndex);
    void displayCoaster(int displayIndex);
    void displayLoop(int displayIndex);
    void displaySave(int displayIndex);
    void displayInfos(int displayIndex);
    void configureColors();

    ParkInfo m_parkInfo;
    ParkInfo m_drawnParkInfo;
    CoasterInfo m_coasterInfo;
    CoasterInfo m_drawnCoasterInfo;

    uint16_t m_totalParks = 0;
    uint16_t m_totalCoasters = 0;

    bool m_isLoop;
    bool m_drawnIsLoop;

    SettingsScreen m_drawnActiveScreen{SettingsScreen::UNSET};
    SettingsScreen m_activeScreen{SettingsScreen::PARK};

    Preferences m_preferences;
    ScreenMode m_screenMode = Dark;
    uint16_t m_foregroundColor;
    uint16_t m_foregroundSoftColor;
    uint16_t m_activeColor;
};
#endif // SettingsWidget
