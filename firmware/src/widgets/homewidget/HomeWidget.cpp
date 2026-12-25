#include "HomeWidget.h"

#include "Button.h"
#include "config_helper.h"
#include <WiFi.h>

const int welcomeScreen = 0;
const int clockScreen = 1;
const int apiScreen = 2;
const int wifiScreen = 3;
const int networkScreen = 4;

const uint16_t softGrey = 0xADB8; // #AAB6C2
const uint16_t trackGrey = 0x2187; // #26323D

const unsigned long wifiTimeout = 20000;
const unsigned long apiRefreshDelay = 300000; // Queue-Times refreshes its data every 5 minutes
const unsigned long apiRetryDelay = 30000;
const unsigned long timeSyncDelay = 60000;
const unsigned long timeRetryDelay = 5000;
const uint32_t networkTaskMemory = 10240; // Bytes. HTTPS needs a lot

const int ringOuterRadius = 117;
const int ringInnerRadius = 107;
const int spinnerLength = 100; // Degrees. Must be a multiple of spinnerStep
const int spinnerStep = 10;
const unsigned long spinnerDelay = 40;

HomeWidget::HomeWidget(ScreenManager &manager) : Widget(manager) {}

HomeWidget::~HomeWidget() {}

// Called again each time the widget is shown, so it must not start the Wi-Fi
void HomeWidget::setup() {
    configureColors();
}

// ---------- State: Wi-Fi first, then Queue-Times, then the time ----------

void HomeWidget::update(bool force) {
    const bool connected = WiFi.status() == WL_CONNECTED;

    finishJob();

    switch (m_wifiState) {
    case WifiState::Idle:
        startWifi();
        break;
    case WifiState::Connecting:
        if (connected) {
            onWifiConnected();
        } else if (millis() - m_connectingSince >= wifiTimeout) {
            startPortal();
        }
        break;
    case WifiState::Portal:
        m_wifiManager.process(); // Serves the configuration page
        if (WiFi.status() == WL_CONNECTED) {
            onWifiConnected();
        }
        break;
    case WifiState::Connected:
        if (connected) {
            loadData();
        } else {
            onWifiLost();
        }
        break;
    case WifiState::Lost:
        if (connected) {
            onWifiConnected();
        } else if (!m_jobRunning && isTimeKnown()) {
            m_time->updateTime(); // The internal clock keeps running
        }
        break;
    }
}

void HomeWidget::startWifi() {
    WiFi.mode(WIFI_STA);
    m_time = GlobalTime::getInstance();
    m_portalName = "Info-Orbs_" + WiFi.macAddress().substring(15);

    // Hold the right button while powering up to forget the saved network
    if (digitalRead(BUTTON_RIGHT) == Button::PRESSED_LEVEL) {
        Serial.println("Wifi settings reset");
        m_wifiManager.resetSettings();
        WiFi.mode(WIFI_STA);
    }

#if (defined WIFI_SSID && defined WIFI_PASS)
    m_networkName = WIFI_SSID;
    WiFi.begin(WIFI_SSID, WIFI_PASS);
#else
    if (!m_wifiManager.getWiFiIsSaved()) {
        startPortal();
        return;
    }
    m_networkName = m_wifiManager.getWiFiSSID(true);
    WiFi.begin(); // Uses the network saved by the ESP32
#endif

    m_connectingSince = millis();
    m_wifiState = WifiState::Connecting;
}

void HomeWidget::startPortal() {
    std::vector<const char *> menu = {"wifi"};
    m_wifiManager.setMenu(menu);
    m_wifiManager.setShowInfoUpdate(false);
    m_wifiManager.setShowInfoErase(false);
    m_wifiManager.setConfigPortalBlocking(false);
    m_wifiManager.setCleanConnect(true);
    m_wifiManager.setConnectRetries(5);
    m_wifiManager.setConnectTimeout(5);
    m_wifiManager.startConfigPortal(m_portalName.c_str());

    Serial.println("Configuration portal running");
    m_apiStatus = ApiStatus::Paused;
    m_wifiState = WifiState::Portal;
}

void HomeWidget::onWifiConnected() {
    m_networkName = WiFi.SSID();
    Serial.printf("Connected to WiFi, IP address: %s\n", WiFi.localIP().toString().c_str());
    m_apiStatus = ApiStatus::Loading;
    m_wifiState = WifiState::Connected;
}

void HomeWidget::onWifiLost() {
    Serial.println("WiFi connection lost");
    m_apiStatus = ApiStatus::Offline;
    m_wifiState = WifiState::Lost;
}

// One job at a time, so that draw() can show each result as soon as it arrives
void HomeWidget::loadData() {
    if (m_jobRunning) {
        return;
    }

    m_time->updateTime();

    const unsigned long timeDelay = m_timeSynced ? timeSyncDelay : timeRetryDelay;
    const unsigned long apiDelay = m_apiStatus == ApiStatus::Online ? apiRefreshDelay : apiRetryDelay;

    if (m_lastTimeSync == 0 || millis() - m_lastTimeSync >= timeDelay) {
        startJob(NetworkJob::Time);
    } else if (m_apiStatus == ApiStatus::Loading || millis() - m_lastApiCheck >= apiDelay) {
        startJob(NetworkJob::Api);
    }
}

// Runs the job in its own task: loop() goes on, so the spinners and the buttons stay alive
void HomeWidget::startJob(NetworkJob job) {
    m_job = job;
    m_jobRunning = true;

    // Core 0, because loop() runs on core 1
    if (xTaskCreatePinnedToCore(runJob, "network", networkTaskMemory, this, 1, nullptr, 0) != pdPASS) {
        Serial.println("Not enough memory to start the network task");
        m_apiResult = ApiStatus::Offline;
        m_jobRunning = false;
    }
}

// Executed by the network task, not by loop(): it must not draw anything
void HomeWidget::runJob(void *widget) {
    HomeWidget *self = static_cast<HomeWidget *>(widget);

    if (self->m_job == NetworkJob::Time) {
        self->m_timeSynced = self->m_time->syncWithNetwork();
    } else {
        self->m_apiResult = self->getApiStatus();
    }

    self->m_jobRunning = false; // Last: from here, loop() may read the results
    vTaskDelete(nullptr); // A task must delete itself, it cannot simply return
}

// Called by loop(): collects the result once the task is done
void HomeWidget::finishJob() {
    if (m_job == NetworkJob::None || m_jobRunning) {
        return;
    }

    if (m_job == NetworkJob::Time) {
        m_lastTimeSync = millis();
    } else {
        m_lastApiCheck = millis();
        if (m_wifiState == WifiState::Connected) {
            m_apiStatus = m_apiResult;
        }
    }
    m_job = NetworkJob::None;
}

ApiStatus HomeWidget::getApiStatus() {
    HTTPClient http;
    http.begin(httpRequestAddress);
    const int httpCode = http.GET(); // Blocks the network task until the answer or the timeout
    http.end();

    Serial.printf("Queue-Times answered with code %d\n", httpCode); // Negative: no answer
    return httpCode == HTTP_CODE_OK ? ApiStatus::Online : ApiStatus::Offline;
}

// ---------- Display ----------

void HomeWidget::draw(bool force) {
    m_manager.setFont(DEFAULT_FONT);

    const int clockStamp = getClockStamp();
    const bool wifiChanged = force || m_wifiState != m_drawnWifiState;
    const bool apiChanged = force || m_apiStatus != m_drawnApiStatus;
    const bool clockChanged = wifiChanged || clockStamp != m_drawnClockStamp;

    m_drawnWifiState = m_wifiState;
    m_drawnApiStatus = m_apiStatus;
    m_drawnClockStamp = clockStamp;

    if (force) {
        displayWelcome(welcomeScreen);
    }
    if (wifiChanged) {
        displayWifiStatus(wifiScreen);
        displayNetwork(networkScreen);
    }
    if (clockChanged) {
        displayClock(clockScreen);
    }
    if (apiChanged) {
        displayApiStatus(apiScreen);
    }

    animateSpinners();
}

void HomeWidget::displayWelcome(int displayIndex) {
    clearDisplay(displayIndex);
    drawText("Bonjour", 92, 30, m_foregroundSoftColor);
    drawText(NAME, 134, 46, m_foregroundColor);
}

void HomeWidget::displayClock(int displayIndex) {
    clearDisplay(displayIndex);

    if (isTimeKnown()) {
        drawText(m_time->getDayAndMonth(), 70, 26, m_foregroundSoftColor);
        drawText(m_time->getHourPadded() + ":" + m_time->getMinutePadded(), 122, 68, m_foregroundColor);
        return;
    }

    String label = "En attente";
    if (isSpinning(displayIndex)) {
        drawSpinner();
        label = "Chargement";
    } else if (m_wifiState == WifiState::Portal || m_wifiState == WifiState::Lost) {
        label = "Heure inconnue";
    }
    drawText("--:--", 122, 68, m_foregroundSoftColor);
    drawText(label, 172, 22, m_foregroundSoftColor);
}

void HomeWidget::displayApiStatus(int displayIndex) {
    clearDisplay(displayIndex);

    if (m_apiStatus == ApiStatus::Paused) {
        drawText("Attentes", 84, 24, m_foregroundSoftColor);
        drawText("En pause", 122, 34, m_foregroundColor);
        drawText("sans Wi-Fi", 160, 24, m_foregroundSoftColor);
        return;
    }

    if (m_apiStatus == ApiStatus::Loading) {
        drawSpinner();
        drawText("Chargement", 96, 30, m_foregroundColor);
    } else if (m_apiStatus == ApiStatus::Online) {
        drawRing(ORB_GREEN);
        drawText("Connecté", 96, 36, m_foregroundColor);
    } else if (m_apiStatus == ApiStatus::Offline) {
        drawRing(ORB_ORANGE);
        drawText("Hors ligne", 96, 36, m_foregroundColor);
    } else {
        drawText("---", 96, 36, m_foregroundSoftColor);
    }

    drawText("Attentes", 62, 22, m_foregroundSoftColor);
    drawText("Powered by", 138, 20, m_foregroundSoftColor);
    drawText("Queue-Times.com", 162, 20, m_foregroundColor);
}

void HomeWidget::displayWifiStatus(int displayIndex) {
    clearDisplay(displayIndex);
    drawText("Wi-Fi", 80, 24, m_foregroundSoftColor);

    // A network name can have 32 characters: cut what does not fit in the circle
    String detail = m_networkName.length() > 14 ? m_networkName.substring(0, 13) + "…" : m_networkName;

    switch (m_wifiState) {
    case WifiState::Idle:
        drawText("---", 120, 38, m_foregroundSoftColor);
        break;
    case WifiState::Connecting:
        drawSpinner();
        drawText("Connexion", 120, 38, m_foregroundColor);
        break;
    case WifiState::Connected:
        drawRing(ORB_GREEN);
        drawText("Connecté", 120, 38, m_foregroundColor);
        break;
    case WifiState::Lost:
        drawRing(ORB_ORANGE);
        drawText("Hors ligne", 120, 36, m_foregroundColor);
        break;
    case WifiState::Portal:
        drawRing(ORB_YELLOW);
        drawText("Configurer", 120, 36, m_foregroundColor);
        detail = "avec ton tél.";
        break;
    }
    drawText(detail, 160, 22, m_foregroundSoftColor);
}

void HomeWidget::displayNetwork(int displayIndex) {
    clearDisplay(displayIndex);

    if (m_wifiState == WifiState::Portal) {
        drawText("Rejoins", 62, 24, m_foregroundSoftColor);
        drawText(m_portalName, 98, 28, ORB_BLUE);
        drawText("puis ouvre", 138, 24, m_foregroundSoftColor);
        drawText("192.168.4.1", 174, 28, m_foregroundColor);
        return;
    }

    drawText("Adresse IP", 88, 24, m_foregroundSoftColor);
    if (m_wifiState == WifiState::Connected) {
        drawText(WiFi.localIP().toString(), 128, 26, m_foregroundColor);
    } else if (m_wifiState == WifiState::Lost) {
        drawText("Aucune", 126, 32, m_foregroundSoftColor);
    } else {
        drawText("---.---.--.--", 128, 26, m_foregroundSoftColor);
    }
}

// ---------- Drawing helpers ----------

void HomeWidget::clearDisplay(int displayIndex) {
    m_manager.selectScreen(displayIndex);
    m_manager.fillScreen(m_backgroundColor);
}

// The last "false" turns off the font scaling (x1.37), so sizes are the same pixels as in the mockups
void HomeWidget::drawText(const String &text, int y, int size, uint32_t color) {
    if (text.isEmpty()) {
        return;
    }
    m_manager.drawString(text, centre, y, size, Align::MiddleCenter, color, m_backgroundColor, false);
}

void HomeWidget::drawRing(uint32_t color) {
    m_manager.drawArc(centre, centre, ringOuterRadius, ringInnerRadius, 0, 360, color, m_backgroundColor);
}

void HomeWidget::drawSpinner() {
    const int head = (m_spinnerAngle + spinnerLength) % 360;
    drawRing(trackGrey);
    m_manager.drawArc(centre, centre, ringOuterRadius, ringInnerRadius, m_spinnerAngle, head, ORB_BLUE, m_backgroundColor);
}

void HomeWidget::animateSpinners() {
    if (millis() - m_lastSpinnerStep < spinnerDelay) {
        return;
    }
    m_lastSpinnerStep = millis();

    const int tail = m_spinnerAngle;
    const int head = (tail + spinnerLength) % 360;
    m_spinnerAngle = (tail + spinnerStep) % 360;

    for (int i = 0; i < NUM_SCREENS; i++) {
        if (isSpinning(i)) {
            m_manager.selectScreen(i);
            m_manager.drawArc(centre, centre, ringOuterRadius, ringInnerRadius, head, head + spinnerStep, ORB_BLUE, m_backgroundColor);
            m_manager.drawArc(centre, centre, ringOuterRadius, ringInnerRadius, tail, tail + spinnerStep, trackGrey, m_backgroundColor);
        }
    }
}

bool HomeWidget::isSpinning(int displayIndex) {
    switch (displayIndex) {
    case clockScreen:
        return m_wifiState == WifiState::Connected && !isTimeKnown();
    case apiScreen:
        return m_apiStatus == ApiStatus::Loading;
    case wifiScreen:
        return m_wifiState == WifiState::Connecting;
    default:
        return false;
    }
}

void HomeWidget::buttonPressed(uint8_t buttonId, ButtonState state) {}

void HomeWidget::configureColors() {
#ifdef SCREEN_MODE
    m_screenMode = SCREEN_MODE;
#endif
    m_foregroundColor = m_screenMode == Light ? TFT_BLACK : TFT_WHITE;
    m_backgroundColor = m_screenMode == Light ? TFT_WHITE : TFT_BLACK;
    m_foregroundSoftColor = softGrey;
}

String HomeWidget::getName() {
    return "Home";
}
