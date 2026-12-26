#ifndef WIDGET_H
#define WIDGET_H

#include "Button.h"
#include "ScreenManager.h"
#include "config_helper.h"

class Widget {
public:
    Widget(ScreenManager &manager);
    virtual ~Widget() = default;
    virtual void setup() = 0;
    virtual void update(bool force = false) = 0;
    virtual void draw(bool force = false) = 0;
    virtual void buttonPressed(uint8_t buttonId, ButtonState state) = 0;
    virtual String getName() = 0;
    virtual bool isInCycle() { return true; }
    void setBusy(bool busy);

    static const int holdStepsPerScreen = 36;
    void drawHoldBackground();
    void drawHoldStep(int step);

protected:
    void drawText(const String &text, int y, int size, uint32_t color);
    void clearDisplay(int displayIndex);
    void drawRing(uint32_t color);
    void drawSpinner();
    void animateSpinners();
    virtual bool isSpinning(int displayIndex) { return false; }

    ScreenManager &m_manager;
    uint16_t m_backgroundColor{TFT_BLACK};

private:
    int m_spinnerAngle{180}; // TFT_eSPI angles: 0 is at the bottom, clockwise
    unsigned long m_lastSpinnerStep{0};
};
#endif // WIDGET_H