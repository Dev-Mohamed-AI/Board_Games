#pragma once
#include <windows.h>
#include <string>
#include "Theme.h"

struct Rect {
    int x = 0, y = 0, width = 0, height = 0;

    bool contains(int px, int py) const {
        return px >= x && px <= (x + width) && py >= y && py <= (y + height);
    }
};

class RenderContext {
public:
    RenderContext(HDC hdc, int width, int height)
        : hdc_(hdc), width_(width), height_(height) {}

    HDC raw() const { return hdc_; }
    int width() const { return width_; }
    int height() const { return height_; }

    void clear(COLORREF color) {
        RECT r{0, 0, width_, height_};
        HBRUSH brush = CreateSolidBrush(color);
        FillRect(hdc_, &r, brush);
        DeleteObject(brush);
    }

    void drawRoundedRect(const Rect& r, int radius, COLORREF fill, COLORREF border, int borderWidth = 1) {
        HBRUSH brush = CreateSolidBrush(fill);
        HPEN pen = CreatePen(PS_SOLID, borderWidth, border);
        HGDIOBJ oldBrush = SelectObject(hdc_, brush);
        HGDIOBJ oldPen = SelectObject(hdc_, pen);

        RoundRect(hdc_, r.x, r.y, r.x + r.width, r.y + r.height, radius, radius);

        SelectObject(hdc_, oldBrush);
        SelectObject(hdc_, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);
    }

    void drawCircle(int cx, int cy, int radius, COLORREF fill, COLORREF border, int borderWidth = 1) {
        HBRUSH brush = CreateSolidBrush(fill);
        HPEN pen = CreatePen(PS_SOLID, borderWidth, border);
        HGDIOBJ oldBrush = SelectObject(hdc_, brush);
        HGDIOBJ oldPen = SelectObject(hdc_, pen);

        Ellipse(hdc_, cx - radius, cy - radius, cx + radius, cy + radius);

        SelectObject(hdc_, oldBrush);
        SelectObject(hdc_, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);
    }

    void drawText(const std::wstring& text, const Rect& r, COLORREF color, HFONT font,
                  UINT format = DT_CENTER | DT_VCENTER | DT_SINGLELINE) {
        RECT winRect{r.x, r.y, r.x + r.width, r.y + r.height};
        SetBkMode(hdc_, TRANSPARENT);
        SetTextColor(hdc_, color);
        HGDIOBJ oldFont = SelectObject(hdc_, font);

        DrawTextW(hdc_, text.c_str(), -1, &winRect, format);

        SelectObject(hdc_, oldFont);
    }

private:
    HDC hdc_;
    int width_;
    int height_;
};
