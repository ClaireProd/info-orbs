#include "Button.h"
#include "GlobalTime.h"
#include "ScreenManager.h"
#include "Utils.h"
#include "WidgetSet.h"
#include "config_helper.h"
#include "homewidget/HomeWidget.h"
#include "icons.h"
#include "settingswidget/SettingsWidget.h"
#include <Arduino.h>

TFT_eSPI tft = TFT_eSPI();

#ifdef WIDGET_CYCLE_DELAY
unsigned long m_widgetCycleDelay = WIDGET_CYCLE_DELAY * 1000; // Automatically cycle widgets every X seconds, set to 0 to disable
#else
unsigned long m_widgetCycleDelay = 0;
#endif
unsigned long m_widgetCycleDelayPrev = 0;

Button buttonLeft(BUTTON_LEFT);
Button buttonOK(BUTTON_OK);
Button buttonRight(BUTTON_RIGHT);

HomeWidget *homeWidget{nullptr};
SettingsWidget *settingsWidget{nullptr};

ScreenManager *sm;
WidgetSet *widgetSet;

/**
 * The ISR handlers must be static
 */
void isrButtonChangeLeft() { buttonLeft.isrButtonChange(); }
void isrButtonChangeMiddle() { buttonOK.isrButtonChange(); }
void isrButtonChangeRight() { buttonRight.isrButtonChange(); }

void setupButtons() {
    buttonLeft.begin();
    buttonOK.begin();
    buttonRight.begin();

    attachInterrupt(digitalPinToInterrupt(BUTTON_LEFT), isrButtonChangeLeft, CHANGE);
    attachInterrupt(digitalPinToInterrupt(BUTTON_OK), isrButtonChangeMiddle, CHANGE);
    attachInterrupt(digitalPinToInterrupt(BUTTON_RIGHT), isrButtonChangeRight, CHANGE);
}

void setup() {
    Serial.begin(115200);
    Serial.println();
    Serial.println("Starting up...");

    int fontSize = 150;

    setupButtons();

    sm = new ScreenManager(tft);
    sm->fillAllScreens(TFT_BLACK);

    std::vector<uint16_t> colors = {ORB_BLUE, ORB_GREEN, ORB_YELLOW, ORB_ORANGE, ORB_VIOLET};

    std::string str = "PARCS";

    for (std::size_t i = 0; i < str.size(); ++i) {
        char &c = str[i]; // Référence directe vers le caractère dans str

        delay(150);
        sm->setFontColor(colors[i % colors.size()]);
        sm->selectScreen(i % NUM_SCREENS);
        sm->drawCentreString(String(c), ScreenCenterX, ScreenCenterY, fontSize);
    }

    delay(1000);
    widgetSet = new WidgetSet(sm);
#ifdef GC9A01_DRIVER
    Serial.println("GC9A01 Driver");
#endif
#if HARDWARE == WOKWI
    Serial.println("Wokwi Build");
#endif
    pinMode(BUSY_PIN, OUTPUT);

    for (int i = 0; i < 5; i++) {
        sm->selectScreen(i);
        sm->fillScreen(TFT_BLACK);
        delay(100);
    }

    homeWidget = new HomeWidget(*sm);
    settingsWidget = new SettingsWidget(*sm);
    widgetSet->add(homeWidget);
    widgetSet->add(settingsWidget);
    widgetSet->drawCurrent(); // Everything is grey until the first update() starts the Wi-Fi

    m_widgetCycleDelayPrev = millis();
}

void checkCycleWidgets() {
    if (m_widgetCycleDelay > 0 && (m_widgetCycleDelayPrev == 0 || (millis() - m_widgetCycleDelayPrev) >= m_widgetCycleDelay)) {
        widgetSet->next();
        m_widgetCycleDelayPrev = millis();
    }
}

void checkButtons() {
    // Without Wi-Fi, navigation is locked: the press only goes to the current widget
    if (homeWidget->isWifiConnected() && buttonOK.pressedShort()) {
        // Middle short press cycles widgets forward
        Serial.println("Middle button short pressed -> switch to next Widget");
        m_widgetCycleDelayPrev = millis();
        widgetSet->next();
    } else {
        ButtonState leftState = buttonLeft.getState();
        ButtonState middleState = buttonOK.getState();
        ButtonState rightState = buttonRight.getState();

        // Everying else that is not BTN_NOTHING will be forwarded to the current widget
        if (leftState != BTN_NOTHING) {
            Serial.printf("Left button pressed, state=%d\n", leftState);
            m_widgetCycleDelayPrev = millis();
            widgetSet->buttonPressed(BUTTON_LEFT, leftState);
        } else if (middleState != BTN_NOTHING) {
            Serial.printf("Middle button pressed, state=%d\n", middleState);
            m_widgetCycleDelayPrev = millis();
            widgetSet->buttonPressed(BUTTON_OK, middleState);
        } else if (rightState != BTN_NOTHING) {
            Serial.printf("Right button pressed, state=%d\n", rightState);
            m_widgetCycleDelayPrev = millis();
            widgetSet->buttonPressed(BUTTON_RIGHT, rightState);
        }
    }
}

void loop() {
    // The home widget owns the Wi-Fi, so it is updated even when another widget is shown
    homeWidget->update();
    if (widgetSet->getCurrent() != homeWidget) {
        widgetSet->updateCurrent();
    }

    checkButtons();
    if (homeWidget->isWifiConnected()) {
        checkCycleWidgets();
    }

    if (homeWidget->isTimeKnown()) {
        widgetSet->updateBrightnessByTime(GlobalTime::getInstance()->getHour24());
    }
    widgetSet->drawCurrent();
}
