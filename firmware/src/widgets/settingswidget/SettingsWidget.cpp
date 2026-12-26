#include "SettingsWidget.h"

#include "Button.h"
#include "config_helper.h"
#include <WiFi.h>

const int parkScreen = 0;
const int coasterScreen = 1;
const int loopScreen = 2;
const int saveScreen = 3;
const int infosScreen = 4;

SettingsWidget::SettingsWidget(ScreenManager &manager) : Widget(manager) {}

SettingsWidget::~SettingsWidget() {}

void SettingsWidget::setup() {
    configureColors();
}

void SettingsWidget::update(bool force) {
}

void SettingsWidget::draw(bool force) {
    if (force) {
        displayPark(parkScreen);
        displayCoaster(coasterScreen);
        displayLoop(loopScreen);
        displaySave(saveScreen);
        displayInfos(infosScreen);
    }
}

void SettingsWidget::buttonPressed(uint8_t buttonId, ButtonState state) {
}

String SettingsWidget::getName() {
    return "Settings";
}

void SettingsWidget::displayCoaster(int displayIndex) {
}

void SettingsWidget::displayLoop(int displayIndex) {
}

void SettingsWidget::displaySave(int displayIndex) {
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
