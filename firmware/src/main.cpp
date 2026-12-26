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

Button buttonLeft(BUTTON_LEFT);
Button buttonOK(BUTTON_OK);
Button buttonRight(BUTTON_RIGHT);

HomeWidget *homeWidget{nullptr};
SettingsWidget *settingsWidget{nullptr};

ScreenManager *sm;
WidgetSet *widgetSet;

// Holding OK opens the settings
const unsigned long holdVisibleDelay = 500; // Below, it is a short press: nothing is shown
const unsigned long holdDuration = 5000;
const int holdTotalSteps = NUM_SCREENS * Widget::holdStepsPerScreen;

unsigned long okPressedSince{0};
int holdStepsDrawn{0}; // 0: the progress is not on the screens
bool ignoreOkRelease{false};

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
}

void checkButtons() {
    ButtonState leftState = buttonLeft.getState();
    ButtonState middleState = buttonOK.getState();
    ButtonState rightState = buttonRight.getState();

    // The release that ends the 5 s hold must not act inside the settings
    if (ignoreOkRelease && middleState != BTN_NOTHING) {
        middleState = BTN_NOTHING;
        ignoreOkRelease = false;
    }

    // Without Wi-Fi, navigation is locked: the press only goes to the current widget
    if (homeWidget->isWifiConnected() && middleState == BTN_SHORT && widgetSet->getCurrent() != settingsWidget) {
        // Middle short press goes to the next widget
        Serial.println("Middle button short pressed -> switch to next Widget");
        widgetSet->next();
    } else {
        // Everying else that is not BTN_NOTHING will be forwarded to the current widget
        if (leftState != BTN_NOTHING) {
            Serial.printf("Left button pressed, state=%d\n", leftState);
            widgetSet->buttonPressed(BUTTON_LEFT, leftState);
        } else if (middleState != BTN_NOTHING) {
            Serial.printf("Middle button pressed, state=%d\n", middleState);
            widgetSet->buttonPressed(BUTTON_OK, middleState);
        } else if (rightState != BTN_NOTHING) {
            Serial.printf("Right button pressed, state=%d\n", rightState);
            widgetSet->buttonPressed(BUTTON_RIGHT, rightState);
        }
    }
}

void checkSettingsHold() {
    const bool isHolding = buttonOK.isPressed() && homeWidget->isWifiConnected() && widgetSet->getCurrent() != settingsWidget;

    if (!isHolding) {
        okPressedSince = millis();
        if (holdStepsDrawn > 0) {
            // Released too early: the current widget takes its screens back
            holdStepsDrawn = 0;
            widgetSet->setClearScreensOnDrawCurrent();
        }
        return;
    }

    const unsigned long heldTime = millis() - okPressedSince;
    if (heldTime < holdVisibleDelay) {
        return;
    }

    if (holdStepsDrawn == 0) {
        widgetSet->getCurrent()->drawHoldBackground();
    }

    // Draw only the steps that are missing since the last loop()
    const int targetSteps = min(heldTime, holdDuration) * holdTotalSteps / holdDuration;
    while (holdStepsDrawn < targetSteps) {
        widgetSet->getCurrent()->drawHoldStep(holdStepsDrawn);
        holdStepsDrawn++;
    }

    if (heldTime >= holdDuration) {
        Serial.println("Middle button held 5 s -> open settings");
        holdStepsDrawn = 0;
        ignoreOkRelease = true;
        settingsWidget->setup();
        widgetSet->goTo(settingsWidget);
    }
}

void loop() {
    // The home widget owns the Wi-Fi, so it is updated even when another widget is shown
    homeWidget->update();
    if (widgetSet->getCurrent() != homeWidget) {
        widgetSet->updateCurrent();
    }

    checkButtons();
    checkSettingsHold();

    if (holdStepsDrawn > 0) {
        return; // The progress is on the screens: the widget must not draw over it
    }

    if (homeWidget->isTimeKnown()) {
        widgetSet->updateBrightnessByTime(GlobalTime::getInstance()->getHour24());
    }
    widgetSet->drawCurrent();
}
