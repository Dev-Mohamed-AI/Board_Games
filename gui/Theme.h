#pragma once
#include <windows.h>
#include <string>

namespace Theme {
    // Modern Dark Mode Palette
    constexpr COLORREF Background   = RGB(15, 23, 42);   // #0F172A
    constexpr COLORREF Surface      = RGB(30, 41, 59);   // #1E293B
    constexpr COLORREF SurfaceHover = RGB(51, 65, 85);   // #334155
    constexpr COLORREF Border       = RGB(71, 85, 105);  // #475569

    // Text Colors
    constexpr COLORREF TextPrimary   = RGB(248, 250, 252); // #F8FAFC
    constexpr COLORREF TextSecondary = RGB(148, 163, 184); // #94A3B8
    constexpr COLORREF Warning       = RGB(250, 204, 21);  // Amber #FACC15

    // Player & Accent Colors
    constexpr COLORREF Player1      = RGB(56, 189, 248);  // Sky Blue #38BDF8
    constexpr COLORREF Player2      = RGB(251, 113, 133); // Coral Pink #FB7185
    constexpr COLORREF Accent       = RGB(99, 102, 241);  // Indigo #6366F1
    constexpr COLORREF LegalMove    = RGB(34, 197, 94);   // Green #22C55E
    constexpr COLORREF BlockedCell  = RGB(15, 23, 42);    // Dark for obstacles

    inline HFONT createFont(int height, int weight = FW_NORMAL) {
        return CreateFontW(
            height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI"
        );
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
