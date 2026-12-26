#include "Widget.h"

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
