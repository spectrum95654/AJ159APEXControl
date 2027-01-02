#include "../TftInternal.hpp"

namespace aj159apexcontrol::tft {

INT_PTR openImages(HWND w, TftState* s, int id) {
    wchar_t path[32768]{};
    OPENFILENAMEW of{};
    of.lStructSize = sizeof(of);
    of.hwndOwner = GetAncestor(w, GA_ROOTOWNER);
    of.lpstrFilter = L"Imágenes\0*.png;*.jpg;*.jpeg;*.bmp;*.gif\0Todos\0*.*\0";
    of.lpstrFile = path;
    of.nMaxFile = static_cast<DWORD>(std::size(path));
    of.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&of))
        return TRUE;
    unsigned delay = 50;
    auto f = loadImage(path, delay);
    resetHistory(*s);
    KillTimer(w, 1);
    s->playing = false;
    if (id == IDC_TFT_APPEND && !s->frames.empty()) {
        if (s->frames.size() + f.size() > TftMaxFrames)
            throw std::runtime_error("Máximo 194 fotogramas.");
        s->index = static_cast<unsigned>(s->frames.size());
        s->frames.insert(s->frames.end(), f.begin(), f.end());
        delay = s->delay;
    } else {
        s->frames = std::move(f);
        s->index = 0;
    }
    s->delay = delay;
    set(w, IDC_TFT_DELAY, std::to_wstring(delay));
    if (s->frames.size() > 1) {
        SendDlgItemMessageW(w, IDC_TFT_LAYER, CB_SETCURSEL, 0, 0);
        s->playing = true;
        SetTimer(w, 1, delay, nullptr);
    }
    preview(w, *s);
    tftEnabled(w, *s);
    set(w, IDC_RESULT, L"");
    return TRUE;
}

INT_PTR loadOrSaveDesign(HWND w, TftState* s, int id) {
    const auto path = filePath(w, id == IDC_TFT_SAVE, L"Diseño TFT APEX\0*.ajt\0\0", L"ajt");
    if (path.empty())
        return TRUE;
    if (id == IDC_TFT_SAVE) {
        if (!s->frames.empty())
            saveDesign(path, *s);
    } else {
        loadDesign(path, *s);
        resetHistory(*s);
        s->playing = false;
        KillTimer(w, 1);
        set(w, IDC_TFT_DELAY, std::to_wstring(s->delay));
        preview(w, *s);
        tftEnabled(w, *s);
    }
    return TRUE;
}

INT_PTR exportGif(HWND w, TftState* s) {
    auto path = filePath(w, true, L"GIF\0*.gif\0\0", L"gif");
    if (!path.empty()) {
        auto data = encodeTftGif(s->frames, s->delay);
        std::ofstream f(std::filesystem::path(path), std::ios::binary | std::ios::trunc);
        f.write(reinterpret_cast<const char*>(data.data()), data.size());
        if (!f)
            throw std::runtime_error("No se guardó GIF.");
        set(w, IDC_RESULT, L"GIF exportado con paleta de 256 colores.");
    }
    return TRUE;
}

}
