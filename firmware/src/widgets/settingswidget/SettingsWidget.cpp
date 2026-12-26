#include "SettingsWidget.h"

#include "Button.h"
#include "config_helper.h"
#include <WiFi.h>

SettingsWidget::SettingsWidget(ScreenManager &manager) : Widget(manager) {}

SettingsWidget::~SettingsWidget() {}

void SettingsWidget::setup() {
    configureColors();
}

void SettingsWidget::update(bool force) {
}

void SettingsWidget::draw(bool force) {
    if (force) {
        displayPark(SettingsScreen::PARK);
        displayCoaster(SettingsScreen::COASTER);
        displayLoop(SettingsScreen::LOOP);
        displaySave(SettingsScreen::SAVE);
        displayInfos(SettingsScreen::INFOS);
    }

    Serial.printf("SettingsWidget::draw() - activeScreen: %d, drawnActiveScreen: %d\n", static_cast<int>(m_activeScreen), static_cast<int>(m_drawnActiveScreen));

    if (m_activeScreen != m_drawnActiveScreen) {
        m_drawnActiveScreen = m_activeScreen;

        switch (m_activeScreen) {
        case SettingsScreen::PARK:
            displaySave(SettingsScreen::SAVE);
            displayPark(SettingsScreen::PARK);
            break;
        case SettingsScreen::COASTER:
            displayPark(SettingsScreen::PARK);
            displayCoaster(SettingsScreen::COASTER);
            break;
        case SettingsScreen::LOOP:
            displayCoaster(SettingsScreen::COASTER);
            displayLoop(SettingsScreen::LOOP);
            break;
        case SettingsScreen::SAVE:
            displayLoop(SettingsScreen::LOOP);
            displaySave(SettingsScreen::SAVE);
            break;
        default:
            break;
        }
    }
}

String SettingsWidget::getName() {
    return "Settings";
}

void SettingsWidget::displayCoaster(int displayIndex) {
    m_manager.selectScreen(displayIndex);
    bool isActive = m_activeScreen == SettingsScreen::COASTER;
    drawRing(isActive ? m_activeColor : m_backgroundColor);
}

void SettingsWidget::displayLoop(int displayIndex) {
    m_manager.selectScreen(displayIndex);
    bool isActive = m_activeScreen == SettingsScreen::LOOP;
    drawRing(isActive ? m_activeColor : m_backgroundColor);
}

void SettingsWidget::displaySave(int displayIndex) {
    m_manager.selectScreen(displayIndex);
    bool isActive = m_activeScreen == SettingsScreen::SAVE;
    drawRing(isActive ? m_activeColor : m_backgroundColor);
}

void SettingsWidget::displayInfos(int displayIndex) {
    m_manager.selectScreen(displayIndex);
    m_manager.fillScreen(m_backgroundColor);

    drawText("Aide", 52, 22, m_foregroundSoftColor);
    drawText("‹ ›", 88, 32, m_foregroundColor);
    drawText("changer", 116, 22, m_foregroundSoftColor);
    drawText("OK", 152, 28, m_foregroundColor);
    drawText("valider", 180, 22, m_foregroundSoftColor);
}

void SettingsWidget::displayPark(int displayIndex) {
    m_manager.selectScreen(displayIndex);
    m_manager.fillScreen(m_backgroundColor);

    bool isActive = m_activeScreen == SettingsScreen::PARK;

    if (m_parkInfo.id != m_drawnParkInfo.id) {
        m_drawnParkInfo = m_parkInfo;
    }
    drawText("Parc", 46, 22, isActive ? m_activeColor : m_foregroundSoftColor);
    drawRing(isActive ? m_activeColor : m_backgroundColor);

    m_manager.setFontColor(m_foregroundColor);
    m_manager.drawFittedString(m_drawnParkInfo.name, SCREEN_WIDTH / 2, 110, 150, 68);
    m_manager.drawFittedString("‹ 36 / 46 ›", SCREEN_WIDTH / 2, 190, 100, 22);

    m_manager.setFontColor(m_foregroundSoftColor);
    m_manager.drawFittedString(m_drawnParkInfo.country, SCREEN_WIDTH / 2, 160, 150, 22);
}

void SettingsWidget::configureColors() {
#ifdef SCREEN_MODE
    m_screenMode = SCREEN_MODE;
#endif
    m_foregroundColor = m_screenMode == Light ? TFT_BLACK : TFT_WHITE;
    m_backgroundColor = m_screenMode == Light ? TFT_WHITE : TFT_BLACK;
    m_foregroundSoftColor = ORB_LIGHT_GRAY;
    m_activeColor = ORB_BLUE;
}

void SettingsWidget::buttonPressed(uint8_t buttonId, ButtonState state) {
    if (state == BTN_NOTHING) {
        return;
    }

    switch (buttonId) {
    case BUTTON_LEFT:
        if (state == BTN_SHORT) {
            // Handle short press on button 0
        }
        break;
    case BUTTON_OK:
        if (state == BTN_SHORT) {
            m_activeScreen = static_cast<SettingsScreen>((m_activeScreen + 1) % 4);
        }
        break;
    case BUTTON_RIGHT:
        if (state == BTN_SHORT) {
            // Handle short press on button 2
        }
        break;
    }
}
