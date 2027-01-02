#include "../MainWindowInternal.hpp"

namespace aj159apexcontrol::mainwindow {

LRESULT CALLBACK metricsProc(HWND h, UINT m, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR) {
    if (m == WM_NCDESTROY) {
        RemoveWindowSubclass(h, metricsProc, id);
        return DefSubclassProc(h, m, wp, lp);
    }
    if (m == WM_NCHITTEST)
        return HTTRANSPARENT;
    if (m == WM_ERASEBKGND)
        return 1;
    if (m == gdi_engine_theme_changed()) {
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    if (m == WM_PAINT) {
        PaintScope ps(h);
        paint_frame(h, ps.dc(), [&](HDC dc) {
            RECT b{};
            GetClientRect(h, &b);
            auto t = theme_for_window(h);
            auto dpi = window_dpi(h);
            auto px = [dpi](int n) {
                return scale(n, dpi);
            };
            fill(dc, b, t.background);
            GdiOwner<HFONT> f(create_font(dpi));
            DrawContext c(dc, dpi, t);
            struct Metric {
                Glyph glyph;
                std::wstring text;
                bool battery = false;
            };
            std::array<Metric, 5> ms{};
            unsigned n = 0;
            if (headerDevices.active) {
                auto mode = *headerDevices.active;
                ms[n++] = {mode == Mode::Receiver ? Glyph::Radio
                           : mode == Mode::Cable  ? Glyph::Usb
                                                  : Glyph::Bluetooth,
                           mode == Mode::Receiver ? L"2.4 GHz"
                           : mode == Mode::Cable  ? L"USB"
                                                  : L"BT"};
                if (headerDevices.battery && aj159apexcontrol::supportsBattery(mode))
                    ms[n++] = {Glyph::Count, std::to_wstring(*headerDevices.battery) + L"%", true};
                if (headerDevices.dpi)
                    ms[n++] = {Glyph::Crosshair,
                               std::to_wstring(headerDevices.dpi->x) +
                                   (headerDevices.dpi->x == headerDevices.dpi->y
                                        ? L""
                                        : L"/" + std::to_wstring(headerDevices.dpi->y))};
                if (headerDevices.rate && aj159apexcontrol::supportsRate(mode))
                    ms[n++] = {Glyph::Activity, std::to_wstring(*headerDevices.rate) + L" Hz"};
                if (headerDevices.lod && *headerDevices.lod < 3) {
                    constexpr const wchar_t* l[] = {L"0,7 mm", L"1 mm", L"2 mm"};
                    ms[n++] = {Glyph::LiftOff, l[*headerDevices.lod]};
                }
            } else {
                c.text(b, loading ? L"Detectando…" : L"Sin mouse", f.get(), t.muted,
                       DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
                return;
            }
            DcState guard(dc);
            if (!guard)
                return;
            SelectObject(dc, f.get());
            std::array<int, 5> widths{};
            int total = 0;
            for (unsigned i = 0; i < n; ++i) {
                SIZE a{};
                GetTextExtentPoint32W(dc, ms[i].text.c_str(), static_cast<int>(ms[i].text.size()),
                                      &a);
                widths[i] = px(21) + a.cx;
                total += widths[i] + (i ? px(7) : 0);
            }
            int x = std::max(0, (static_cast<int>(b.right) - total) / 2);
            for (unsigned i = 0; i < n; ++i) {
                if (x + widths[i] > b.right)
                    break;
                const auto cy = b.bottom / 2;
                if (ms[i].battery)
                    draw_predator(dc, x + px(7), cy, px(14), PredatorGlyph::ExtraBatteryLevel,
                                  t.text, t.background, *headerDevices.battery);
                else
                    draw_ui_glyph(dc, x + px(7), cy, px(14), ms[i].glyph, t.text, t.background);
                c.text({x + px(18), 0, x + widths[i], b.bottom}, ms[i].text.c_str(), f.get(),
                       t.text);
                x += widths[i] + px(7);
            }
        });
        return 0;
    }
    return DefSubclassProc(h, m, wp, lp);
}

}
