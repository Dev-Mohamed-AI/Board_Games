#pragma once
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <string>

namespace Theme {
    // Modern Dark Mode Palette (GDI+ ARGB)
    inline const Gdiplus::Color Background    (255, 15,  23,  42);  // #0F172A
    inline const Gdiplus::Color BackgroundDeep(255, 10,  15,  30);  // #0A0F1E
    inline const Gdiplus::Color Surface       (255, 30,  41,  59);  // #1E293B
    inline const Gdiplus::Color SurfaceTop    (255, 36,  49,  70);  // Subtle card highlight
    inline const Gdiplus::Color SurfaceHover  (255, 51,  65,  85);  // #334155
    inline const Gdiplus::Color Border        (255, 71,  85,  105); // #475569
    inline const Gdiplus::Color BorderSubtle  (160, 71,  85,  105);

    // Text Colors
    inline const Gdiplus::Color TextPrimary   (255, 248, 250, 252); // #F8FAFC
    inline const Gdiplus::Color TextSecondary (255, 148, 163, 184); // #94A3B8
    inline const Gdiplus::Color Warning       (255, 250, 204, 21);  // Amber #FACC15
    inline const Gdiplus::Color WarningBg     (235, 55,  42,  18);

    // Player & Accent Colors
    inline const Gdiplus::Color Player1       (255, 56,  189, 248); // Sky Blue #38BDF8
    inline const Gdiplus::Color Player2       (255, 251, 113, 133); // Coral Pink #FB7185
    inline const Gdiplus::Color Accent        (255, 99,  102, 241); // Indigo #6366F1
    inline const Gdiplus::Color AccentDark    (255, 79,  70,  229); // Deep Indigo
    inline const Gdiplus::Color LegalMove     (255, 34,  197, 94);  // Green #22C55E
    inline const Gdiplus::Color BlockedCell   (255, 15,  23,  42);  // Dark for obstacles
    inline const Gdiplus::Color ModalScrim    (175, 8,   12,  24);  // Dimmed overlay

    inline Gdiplus::Color withAlpha(const Gdiplus::Color& c, BYTE alpha) {
        return Gdiplus::Color(alpha, c.GetR(), c.GetG(), c.GetB());
    }

    inline std::wstring toWide(const std::string& s) {
        if (s.empty()) return L"";
        int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
        std::wstring result(len, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &result[0], len);
        return result;
    }

    inline std::string toUtf8(const std::wstring& ws) {
        if (ws.empty()) return "";
        int len = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), static_cast<int>(ws.size()), nullptr, 0, nullptr, nullptr);
        std::string result(len, '\0');
        WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), static_cast<int>(ws.size()), &result[0], len, nullptr, nullptr);
        return result;
    }
}
