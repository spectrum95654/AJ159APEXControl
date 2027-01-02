#include "../TftInternal.hpp"

namespace aj159apexcontrol::tft {

INT_PTR uploadImages(HWND w, TftState* s) {
    const auto layer = selection(w, IDC_TFT_LAYER, 5);
    const auto delay = s->frames.size() > 1 ? number(text(w, IDC_TFT_DELAY), 255) : 0;
    if (s->frames.size() > 1 && !delay)
        throw std::runtime_error("Intervalo GIF mínimo: 1 ms.");
    s->playing = false;
    KillTimer(w, 1);
    s->busy = true;
    tftEnabled(w, *s);
    set(w, IDC_TFT_FRAME, L"Enviando imágenes...");
    try {
        s->worker = std::thread([w, s, layer, delay] {
            try {
                OperationLock lock;
                Hid h(Mode::Receiver);
                Protocol p(h);
                p.readTftVersion();
                uploadTft(h, s->frames, layer, delay, tftProgress, w);
                s->result = L"Transferencia completada.";
            } catch (const std::exception& e) {
                s->result =
                    L"ERROR: " + widen(e.what()) + L" Comprueba la conexión antes de reintentar.";
            }
            PostMessageW(w, TftFinished, 0, 0);
        });
    } catch (...) {
        s->busy = false;
        tftEnabled(w, *s);
        throw;
    }
    return TRUE;
}

INT_PTR uploadRegion(HWND w, TftState* s) {
    if (!s->regionValid) {
        s->eraserSelected = false;
        s->tool = 3;
        set(w, IDC_RESULT, L"Arrastra una región y pulsa Enviar región de nuevo.");
        return TRUE;
    }
    if (!confirm(
            w,
            L"Transferencia parcial experimental. La base podría borrar o reemplazar la capa completa. ¿Continuar?"))
        return TRUE;
    const auto rect = s->region;
    const auto layer = selection(w, IDC_TFT_LAYER, 5);
    s->playing = false;
    KillTimer(w, 1);
    s->busy = true;
    tftEnabled(w, *s);
    try {
        s->worker = std::thread([w, s, rect, layer] {
            try {
                OperationLock lock;
                Hid h(Mode::Receiver);
                Protocol p(h);
                p.readTftVersion();
                uploadTft(h, s->frames, layer, 0, tftProgress, w, rect);
                s->result = L"Región enviada; verifica visualmente la base.";
            } catch (const std::exception& e) {
                s->result = L"ERROR: " + widen(e.what());
            }
            PostMessageW(w, TftFinished, 0, 0);
        });
    } catch (...) {
        s->busy = false;
        tftEnabled(w, *s);
        throw;
    }
    return TRUE;
}

INT_PTR clearDeviceImages(HWND w, TftState* s) {
    if (!confirm(
            w,
            L"Borrar imágenes y animaciones almacenadas en la base APEX. El software oficial usa borrado del chip de memoria de pantalla (AC); no hay lectura de respaldo ni garantía comprobada del alcance físico. No es reversible. ¿Continuar?"))
        return TRUE;
    s->playing = false;
    KillTimer(w, 1);
    s->busy = true;
    tftEnabled(w, *s);
    set(w, IDC_TFT_FRAME, L"Borrando imágenes...");
    try {
        s->worker = std::thread([w, s] {
            try {
                OperationLock lock;
                Hid h(Mode::Receiver);
                Protocol p(h);
                p.clearTftImages();
                s->result = L"Borrado aceptado por la base.";
            } catch (const std::exception& e) {
                s->result = L"ERROR: " + widen(e.what());
            }
            PostMessageW(w, TftFinished, 0, 0);
        });
    } catch (...) {
        s->busy = false;
        tftEnabled(w, *s);
        throw;
    }
    return TRUE;
}

}
