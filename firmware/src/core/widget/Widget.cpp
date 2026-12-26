#include "Widget.h"

const int ringOuterRadius = 117;
const int ringInnerRadius = 107;
const int spinnerLength = 100; // Degrees. Must be a multiple of spinnerStep
const int spinnerStep = 10;
const unsigned long spinnerDelay = 40;

Widget::Widget(ScreenManager &manager) : m_manager(manager) {}

void Widget::drawText(const String &text, int y, int size, uint32_t color) {
    m_manager.setFontColor(color);
    m_manager.drawCentreString(text, SCREEN_WIDTH / 2, y, size);
}

void Widget::setBusy(bool busy) {
    if (busy) {
        digitalWrite(BUSY_PIN, HIGH);
    } else {
        digitalWrite(BUSY_PIN, LOW);
    }
}

void Widget::clearDisplay(int displayIndex) {
    m_manager.selectScreen(displayIndex);
    m_manager.fillScreen(m_backgroundColor);
}

void Widget::drawRing(uint32_t color) {
    m_manager.drawArc(SCREEN_WIDTH / 2, SCREEN_WIDTH / 2, ringOuterRadius, ringInnerRadius, 0, 360, color, m_backgroundColor);
}

void Widget::drawHoldBackground() {
    for (int i = 0; i < NUM_SCREENS; i++) {
        m_manager.selectScreen(i);
        drawRing(ORB_DARK_GRAY);
    }
}

void Widget::drawHoldStep(int step) {
    const int stepAngle = 360 / holdStepsPerScreen;
    const int start = (180 + (step % holdStepsPerScreen) * stepAngle) % 360; // 180 is the top

    m_manager.selectScreen(step / holdStepsPerScreen);
    m_manager.drawArc(SCREEN_WIDTH / 2, SCREEN_WIDTH / 2, ringOuterRadius, ringInnerRadius, start, start + stepAngle, ORB_YELLOW, m_backgroundColor);
}

void Widget::drawSpinner() {
    const int head = (m_spinnerAngle + spinnerLength) % 360;
    drawRing(ORB_DARK_GRAY);
    m_manager.drawArc(SCREEN_WIDTH / 2, SCREEN_WIDTH / 2, ringOuterRadius, ringInnerRadius, m_spinnerAngle, head, ORB_BLUE, m_backgroundColor);
}

void Widget::animateSpinners() {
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
            m_manager.drawArc(SCREEN_WIDTH / 2, SCREEN_WIDTH / 2, ringOuterRadius, ringInnerRadius, head, head + spinnerStep, ORB_BLUE, m_backgroundColor);
            m_manager.drawArc(SCREEN_WIDTH / 2, SCREEN_WIDTH / 2, ringOuterRadius, ringInnerRadius, tail, tail + spinnerStep, ORB_DARK_GRAY, m_backgroundColor);
        }
    }
}
