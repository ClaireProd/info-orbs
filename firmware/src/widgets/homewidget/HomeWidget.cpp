#include "HomeWidget.h"
#include "icons.h"

#include "config_helper.h"
#include <WiFi.h>

HomeWidget::HomeWidget(ScreenManager &manager) : Widget(manager) {}

void HomeWidget::setup() {
    m_time = GlobalTime::getInstance();
    configureColors();
}

// Called before setup(), so it must not use m_time
void HomeWidget::drawOffline() {
    configureColors();
    m_manager.setFont(DEFAULT_FONT);
    displayWelcome(0);
    displayClock(1);
    displayApiStatus(2);
}

void HomeWidget::draw(bool force) {
    m_manager.setFont(DEFAULT_FONT);
    m_time->updateTime();
    int clockStamp = getClockStamp();
    if (clockStamp != m_clockStamp || force) {
        displayClock(1);
        m_clockStamp = clockStamp;
    }

    if (force) {
        displayWelcome(0);
        displayClock(1);
    }

    if (force || isWifiConnected() != m_drawnWifiConnected) {
        displayWifiStatus(3, 4);
    }

    if (force || getVisibleApiStatus() != m_drawnApiStatus) {
        displayApiStatus(2);
    }
}

void HomeWidget::update(bool force) {
    bool pingDue = force || m_pingDelayPrev == 0 || (millis() - m_pingDelayPrev) >= m_pingDelay;
    if (!pingDue || m_pingRunning) {
        return;
    }

    m_pingDelayPrev = millis();
    m_pingRunning = true;

    if (xTaskCreatePinnedToCore(pingTask, "queueTimesPing", 8192, this, 1, nullptr, 0) != pdPASS) {
        Serial.println("Unable to start the Queue-Times task");
        m_pingRunning = false;
    }
}

void HomeWidget::pingTask(void *parameter) {
    HomeWidget *widget = static_cast<HomeWidget *>(parameter);

    uint32_t start = millis();
    widget->m_apiStatus = widget->getApiStatus() ? ApiStatus::Online : ApiStatus::Offline;
    Serial.printf("Queue-Times checked in %lu ms\n", (unsigned long) (millis() - start));

    widget->m_pingRunning = false;
    vTaskDelete(nullptr);
}

bool HomeWidget::getApiStatus() {
    HTTPClient http;
    http.begin(httpRequestAddress);
    int httpCode = http.GET();
    if (httpCode > 0) {
        JsonDocument doc;
        http.end();

        return httpCode == 200;
    }

    Serial.printf("HTTP request failed, error: %s\n", http.errorToString(httpCode).c_str());
    http.end();
    return false;
}

void HomeWidget::displayWelcome(int displayIndex) {
    const int gap = 10;
    const int greetingSize = 22;
    const int nameSize = 42;

    const int blockHeight = greetingSize + gap + nameSize;
    const int topY = (SCREEN_HEIGHT - blockHeight) / 2;

    const int greetingY = topY + greetingSize / 2;
    const int nameY = greetingY + greetingSize / 2 + gap + nameSize / 2;

    m_manager.selectScreen(displayIndex);
    m_manager.fillScreen(m_backgroundColor);

    m_manager.setFontColor(m_foregroundSoftColor);
    m_manager.drawCentreString("Bonjour", centre, greetingY, greetingSize);

    m_manager.setFontColor(m_foregroundColor);
    m_manager.drawCentreString(String(NAME), centre, nameY, nameSize);
}

void HomeWidget::displayClock(int displayIndex) {
    const int dateY = 60;
    const int clockY = 120;

    m_manager.selectScreen(displayIndex);
    m_manager.fillScreen(m_backgroundColor);

    if (!isTimeKnown()) {
        m_manager.setFontColor(m_foregroundColor);
        m_manager.drawCentreString("--:--", centre, clockY, 64);
        return;
    }

    m_manager.setFontColor(m_foregroundSoftColor);
    m_manager.drawCentreString(m_time->getDayAndMonth(), centre, dateY, 22);

    m_manager.setFontColor(m_foregroundColor);
    m_manager.drawString(m_time->getHourPadded(), centre - 10, clockY, 64, Align::MiddleRight);
    m_manager.drawString(":", centre, clockY, 64, Align::MiddleCenter);
    m_manager.drawString(m_time->getMinutePadded(), centre + 10, clockY, 64, Align::MiddleLeft);
}

void HomeWidget::displayApiStatus(int displayIndex) {
    // Read the shared value only once, so colour and text always match
    ApiStatus status = getVisibleApiStatus();
    m_drawnApiStatus = status;

    uint32_t ringColor = TFT_DARKGREY;
    String label = "En attente";
    if (status == ApiStatus::Online) {
        ringColor = TFT_GREEN;
        label = "Connecté";
    } else if (status == ApiStatus::Offline) {
        ringColor = TFT_RED;
        label = "Hors ligne";
    }

    drawStatusRing(displayIndex, ringColor);

    m_manager.setFontColor(m_foregroundSoftColor);
    m_manager.drawCentreString("Attentes", centre, 60, 22);
    m_manager.drawCentreString("Powered by", centre, 135, 16);

    m_manager.setFontColor(m_foregroundColor);
    m_manager.drawCentreString(label, centre, 95, 30);
    m_manager.drawCentreString("Queue-Times.com", centre, 162, 16);
}

void HomeWidget::displayWifiStatus(int displayWifiIndex, int displayNetworkIndex) {
    bool connected = isWifiConnected();
    m_drawnWifiConnected = connected;

    drawStatusRing(displayWifiIndex, connected ? TFT_GREEN : TFT_RED);

    m_manager.setFontColor(m_foregroundSoftColor);
    m_manager.drawCentreString("Wi-Fi", centre, 60, 22);

    m_manager.setFontColor(m_foregroundColor);
    m_manager.drawCentreString(connected ? "Connecté" : "Hors ligne", centre, 105, 30);
    if (connected) {
        // A network name can have 32 characters: shrink it to stay inside the ring
        m_manager.drawFittedString(WiFi.SSID(), centre, 150, 180, 26, Align::MiddleCenter);
    }

    m_manager.selectScreen(displayNetworkIndex);
    m_manager.fillScreen(m_backgroundColor);

    m_manager.setFontColor(m_foregroundSoftColor);
    m_manager.drawCentreString("Adresse IP", centre, 90, 22);

    m_manager.setFontColor(m_foregroundColor);
    m_manager.drawCentreString(connected ? WiFi.localIP().toString() : "---.---.---.---", centre, 130, 26);
}

void HomeWidget::drawStatusRing(int displayIndex, uint32_t color) {
    m_manager.selectScreen(displayIndex);
    m_manager.fillScreen(m_backgroundColor);
    m_manager.fillCircle(centre, centre, 120, color);
    m_manager.fillCircle(centre, centre, 110, m_backgroundColor);
}

bool HomeWidget::isWifiConnected() {
    return WiFi.status() == WL_CONNECTED;
}

bool HomeWidget::isTimeKnown() {
    return m_time != nullptr && m_time->getYear() >= 2026;
}

ApiStatus HomeWidget::getVisibleApiStatus() {
    return isWifiConnected() ? m_apiStatus.load() : ApiStatus::Unknown;
}

int HomeWidget::getClockStamp() {
    if (!isTimeKnown()) {
        return -1;
    }
    return m_time->getHour() * 60 + m_time->getMinute();
}

void HomeWidget::buttonPressed(uint8_t buttonId, ButtonState state) {}

void HomeWidget::configureColors() {
#ifdef SCREEN_MODE
    m_screenMode = SCREEN_MODE;
#endif
    m_foregroundColor = m_screenMode == Light ? TFT_BLACK : TFT_WHITE;
    m_backgroundColor = m_screenMode == Light ? TFT_WHITE : TFT_BLACK;
    m_foregroundSoftColor = TFT_DARKGREY;
    // NOTE: In Light mode, we draw decorative black chunks and display the high and low on them in white.
    // It does not make sense to have glaring white chunks in dark mode, so we don't draw them at all,
    // and display the high and low in white too.
    m_invertedForegroundColor = m_screenMode == Light ? m_backgroundColor : m_foregroundColor;
    m_invertedBackgroundColor = m_screenMode == Light ? m_foregroundColor : m_backgroundColor;
    m_invertedSoftForegroundColor = TFT_DARKGREY;

    m_manager.setBackgroundColor(m_backgroundColor);
}

String HomeWidget::getName() {
    return "Home";
}
