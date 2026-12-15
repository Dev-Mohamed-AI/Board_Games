#pragma once
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include "Theme.h"

struct Rect {
    int x = 0, y = 0, width = 0, height = 0;

    bool contains(int px, int py) const {
        return px >= x && px <= (x + width) && py >= y && py <= (y + height);
    }
};

enum class TextAlign {
    Left,
    Center,
    Right
};

// Keeps the font objects (and the text layout formats) alive between paints, so
// drawText no longer builds a Gdiplus::Font on every call.
// GDI+ objects must be destroyed before GdiplusShutdown, so WinMain calls
// FontCache::release() once the message loop has ended.
class FontCache {
public:
    static FontCache& instance() {
        FontCache*& p = slot();
        if (!p) p = new FontCache();
        return *p;
    }

    static void release() {
        FontCache*& p = slot();
        delete p;
        p = nullptr;
    }

    const Gdiplus::Font& font(float sizePx, bool bold) {
        int key = static_cast<int>(sizePx * 10.0f + 0.5f) * 2 + (bold ? 1 : 0);
        auto it = fonts_.find(key);
        if (it == fonts_.end()) {
            std::unique_ptr<Gdiplus::Font> f(new Gdiplus::Font(
                family_, sizePx,
                bold ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular,
                Gdiplus::UnitPixel));
            it = fonts_.emplace(key, std::move(f)).first;
        }
        return *it->second;
    }

    const Gdiplus::StringFormat& format(TextAlign align) {
        return *formats_[static_cast<int>(align)];
    }

private:
    FontCache() {
        ownedFamily_.reset(new Gdiplus::FontFamily(L"Segoe UI"));
        family_ = ownedFamily_->IsAvailable()
            ? ownedFamily_.get()
            : Gdiplus::FontFamily::GenericSansSerif();

        for (int i = 0; i < 3; ++i) {
            formats_[i].reset(new Gdiplus::StringFormat());
            Gdiplus::StringFormat& fmt = *formats_[i];
            if (i == static_cast<int>(TextAlign::Left)) {
                fmt.SetAlignment(Gdiplus::StringAlignmentNear);
            } else if (i == static_cast<int>(TextAlign::Right)) {
                fmt.SetAlignment(Gdiplus::StringAlignmentFar);
            } else {
                fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
            }
            fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
            fmt.SetFormatFlags(Gdiplus::StringFormatFlagsNoWrap);
            fmt.SetTrimming(Gdiplus::StringTrimmingEllipsisCharacter);
        }
    }

    FontCache(const FontCache&) = delete;
    FontCache& operator=(const FontCache&) = delete;

    static FontCache*& slot() {
        static FontCache* p = nullptr;
        return p;
    }

    std::unique_ptr<Gdiplus::FontFamily> ownedFamily_;
    const Gdiplus::FontFamily* family_ = nullptr;
    std::map<int, std::unique_ptr<Gdiplus::Font>> fonts_;
    std::unique_ptr<Gdiplus::StringFormat> formats_[3];
};

class RenderContext {
public:
    RenderContext(HDC hdc, int width, int height)
        : hdc_(hdc), width_(width), height_(height), gfx_(hdc) {
        gfx_.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        gfx_.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
        gfx_.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);
        gfx_.SetCompositingQuality(Gdiplus::CompositingQualityHighQuality);
    }

    HDC raw() const { return hdc_; }
    Gdiplus::Graphics& graphics() { return gfx_; }
    int width() const { return width_; }
    int height() const { return height_; }

    void clear(const Gdiplus::Color& color) {
        gfx_.Clear(color);
    }

    void clearGradient(const Gdiplus::Color& topColor, const Gdiplus::Color& bottomColor) {
        if (width_ <= 0 || height_ <= 0) return;
        Gdiplus::RectF rf(0.0f, 0.0f, static_cast<Gdiplus::REAL>(width_), static_cast<Gdiplus::REAL>(height_));
        Gdiplus::LinearGradientBrush brush(rf, topColor, bottomColor, Gdiplus::LinearGradientModeVertical);
        gfx_.FillRectangle(&brush, rf);
    }

    void fillRect(const Rect& r, const Gdiplus::Color& fill) {
        if (r.width <= 0 || r.height <= 0) return;
        Gdiplus::SolidBrush brush(fill);
        gfx_.FillRectangle(&brush,
                           static_cast<Gdiplus::REAL>(r.x),
                           static_cast<Gdiplus::REAL>(r.y),
                           static_cast<Gdiplus::REAL>(r.width),
                           static_cast<Gdiplus::REAL>(r.height));
    }

    void drawShadow(const Rect& r, float radius, int offsetY = 4, BYTE alpha = 85) {
        if (r.width <= 0 || r.height <= 0) return;
        Rect sr{ r.x + 2, r.y + offsetY, r.width, r.height };
        Gdiplus::GraphicsPath path;
        addRoundedRectPath(path, toRectF(sr), radius);
        Gdiplus::SolidBrush brush(Gdiplus::Color(alpha, 0, 0, 0));
        gfx_.FillPath(&brush, &path);
    }

    void drawRoundedRect(const Rect& r, float radius,
                         const Gdiplus::Color& fill,
                         const Gdiplus::Color& border,
                         float borderWidth = 1.0f) {
        if (r.width <= 0 || r.height <= 0) return;
        Gdiplus::GraphicsPath path;
        addRoundedRectPath(path, toRectF(r), radius);

        if (fill.GetAlpha() > 0) {
            Gdiplus::SolidBrush brush(fill);
            gfx_.FillPath(&brush, &path);
        }
        if (borderWidth > 0.0f && border.GetAlpha() > 0) {
            Gdiplus::Pen pen(border, borderWidth);
            pen.SetAlignment(Gdiplus::PenAlignmentInset);
            gfx_.DrawPath(&pen, &path);
        }
    }

    void drawRoundedRectGradient(const Rect& r, float radius,
                                 const Gdiplus::Color& topFill,
                                 const Gdiplus::Color& bottomFill,
                                 const Gdiplus::Color& border,
                                 float borderWidth = 1.0f) {
        if (r.width <= 0 || r.height <= 0) return;
        Gdiplus::RectF rf = toRectF(r);
        Gdiplus::GraphicsPath path;
        addRoundedRectPath(path, rf, radius);

        Gdiplus::LinearGradientBrush brush(rf, topFill, bottomFill, Gdiplus::LinearGradientModeVertical);
        gfx_.FillPath(&brush, &path);

        if (borderWidth > 0.0f && border.GetAlpha() > 0) {
            Gdiplus::Pen pen(border, borderWidth);
            pen.SetAlignment(Gdiplus::PenAlignmentInset);
            gfx_.DrawPath(&pen, &path);
        }
    }

    void drawCircle(float cx, float cy, float radius,
                    const Gdiplus::Color& fill,
                    const Gdiplus::Color& border,
                    float borderWidth = 1.0f) {
        if (radius <= 0.0f) return;
        float x = cx - radius;
        float y = cy - radius;
        float d = radius * 2.0f;

        if (fill.GetAlpha() > 0) {
            Gdiplus::SolidBrush brush(fill);
            gfx_.FillEllipse(&brush, x, y, d, d);
        }
        if (borderWidth > 0.0f && border.GetAlpha() > 0) {
            Gdiplus::Pen pen(border, borderWidth);
            gfx_.DrawEllipse(&pen, x, y, d, d);
        }
    }

    void drawDisc(float cx, float cy, float radius,
                  const Gdiplus::Color& mainColor,
                  const Gdiplus::Color& border,
                  float borderWidth = 1.5f) {
        if (radius <= 0.0f) return;
        float x = cx - radius;
        float y = cy - radius;
        float d = radius * 2.0f;

        Gdiplus::Color light(
            mainColor.GetAlpha(),
            static_cast<BYTE>((std::min)(255, static_cast<int>(mainColor.GetR()) + 38)),
            static_cast<BYTE>((std::min)(255, static_cast<int>(mainColor.GetG()) + 38)),
            static_cast<BYTE>((std::min)(255, static_cast<int>(mainColor.GetB()) + 38))
        );
        Gdiplus::Color dark(
            mainColor.GetAlpha(),
            static_cast<BYTE>((std::max)(0, static_cast<int>(mainColor.GetR()) - 32)),
            static_cast<BYTE>((std::max)(0, static_cast<int>(mainColor.GetG()) - 32)),
            static_cast<BYTE>((std::max)(0, static_cast<int>(mainColor.GetB()) - 32))
        );

        Gdiplus::RectF rf(x, y, d, d);
        Gdiplus::LinearGradientBrush grad(rf, light, dark, Gdiplus::LinearGradientModeForwardDiagonal);
        gfx_.FillEllipse(&grad, rf);

        // Inner subtle specular ring
        float innerR = radius * 0.76f;
        Gdiplus::Pen innerPen(Gdiplus::Color(55, 255, 255, 255), 1.5f);
        gfx_.DrawEllipse(&innerPen, cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);

        if (borderWidth > 0.0f && border.GetAlpha() > 0) {
            Gdiplus::Pen pen(border, borderWidth);
            gfx_.DrawEllipse(&pen, rf);
        }
    }

    void drawPolygon(const Gdiplus::PointF* pts, int count,
                     const Gdiplus::Color& fill,
                     const Gdiplus::Color& border,
                     float borderWidth = 1.5f) {
        if (!pts || count < 3) return;
        if (fill.GetAlpha() > 0) {
            Gdiplus::SolidBrush brush(fill);
            gfx_.FillPolygon(&brush, pts, count);
        }
        if (borderWidth > 0.0f && border.GetAlpha() > 0) {
            Gdiplus::Pen pen(border, borderWidth);
            gfx_.DrawPolygon(&pen, pts, count);
        }
    }

    void drawText(const std::wstring& text, const Rect& r,
                  const Gdiplus::Color& color,
                  float fontSizePx,
                  bool bold = false,
                  TextAlign align = TextAlign::Center) {
        if (text.empty() || r.width <= 0 || r.height <= 0) return;

        // The font and the layout format come from the cache (created once).
        FontCache& cache = FontCache::instance();
        const Gdiplus::Font& font = cache.font(fontSizePx, bold);
        const Gdiplus::StringFormat& fmt = cache.format(align);

        Gdiplus::SolidBrush brush(color);
        Gdiplus::RectF rf = toRectF(r);
        gfx_.DrawString(text.c_str(), -1, &font, rf, &fmt, &brush);
    }

    void drawLine(float x1, float y1, float x2, float y2,
                  const Gdiplus::Color& color, float width = 1.0f) {
        Gdiplus::Pen pen(color, width);
        pen.SetStartCap(Gdiplus::LineCapRound);
        pen.SetEndCap(Gdiplus::LineCapRound);
        gfx_.DrawLine(&pen, x1, y1, x2, y2);
    }

    void drawArc(float cx, float cy, float radius, float startAngle, float sweepAngle,
                 const Gdiplus::Color& color, float width = 1.0f) {
        if (radius <= 0.0f) return;
        Gdiplus::Pen pen(color, width);
        pen.SetStartCap(Gdiplus::LineCapRound);
        pen.SetEndCap(Gdiplus::LineCapRound);
        gfx_.DrawArc(&pen, cx - radius, cy - radius, radius * 2.0f, radius * 2.0f,
                     startAngle, sweepAngle);
    }

private:
    static Gdiplus::RectF toRectF(const Rect& r) {
        return Gdiplus::RectF(
            static_cast<Gdiplus::REAL>(r.x),
            static_cast<Gdiplus::REAL>(r.y),
            static_cast<Gdiplus::REAL>(r.width),
            static_cast<Gdiplus::REAL>(r.height)
        );
    }

    static void addRoundedRectPath(Gdiplus::GraphicsPath& path, const Gdiplus::RectF& rect, float radius) {
        float d = (std::min)(radius * 2.0f, (std::min)(rect.Width, rect.Height));
        if (d <= 0.5f) {
            path.AddRectangle(rect);
            return;
        }
        Gdiplus::RectF arc(rect.X, rect.Y, d, d);
        path.AddArc(arc, 180.0f, 90.0f);
        arc.X = rect.GetRight() - d;
        path.AddArc(arc, 270.0f, 90.0f);
        arc.Y = rect.GetBottom() - d;
        path.AddArc(arc, 0.0f, 90.0f);
        arc.X = rect.X;
        path.AddArc(arc, 90.0f, 90.0f);
        path.CloseFigure();
    }

    HDC hdc_;
    int width_;
    int height_;
    Gdiplus::Graphics gfx_;
};
