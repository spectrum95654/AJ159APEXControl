#include "../TftInternal.hpp"
#include <functional>

namespace aj159apexcontrol::tft {

namespace {

// Detiene la animación y ejecuta la operación en segundo plano. El texto que
// devuelve la tarea, o el error, se muestra al recibir TftFinished.
void startTftTask(HWND w, TftState* s, const wchar_t* status, const wchar_t* errorSuffix,
                  std::function<std::wstring()> task) {
    s->playing = false;
    KillTimer(w, 1);
    s->busy = true;
    tftEnabled(w, *s);
    if (status)
        set(w, IDC_TFT_FRAME, status);
    try {
        s->worker = std::thread([w, s, errorSuffix, task = std::move(task)] {
            try {
                s->result = task();
            } catch (const std::exception& e) {
                s->result = L"ERROR: " + widen(e.what()) + errorSuffix;
            }
            PostMessageW(w, TftFinished, 0, 0);
        });
    } catch (...) {
        s->busy = false;
        tftEnabled(w, *s);
        throw;
    }
}

} // namespace

INT_PTR uploadImages(HWND w, TftState* s) {
    const auto layer = selection(w, IDC_TFT_LAYER, 5);
    const auto delay = s->frames.size() > 1 ? number(text(w, IDC_TFT_DELAY), 255) : 0;
    if (s->frames.size() > 1 && !delay)
        throw std::runtime_error("Intervalo GIF mínimo: 1 ms.");
    startTftTask(w, s, L"Enviando imágenes...", L" Comprueba la conexión antes de reintentar.",
                 [w, s, layer, delay] {
                     OperationLock lock;
                     Hid h(Mode::Receiver);
                     Protocol p(h);
                     p.readTftVersion();
                     uploadTft(h, s->frames, layer, delay, tftProgress, w);
                     return std::wstring(L"Transferencia completada.");
                 });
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
    startTftTask(w, s, nullptr, L"", [w, s, rect, layer] {
        OperationLock lock;
        Hid h(Mode::Receiver);
        Protocol p(h);
        p.readTftVersion();
        uploadTft(h, s->frames, layer, 0, tftProgress, w, rect);
        return std::wstring(L"Región enviada; verifica visualmente la base.");
    });
    return TRUE;
}

INT_PTR clearDeviceImages(HWND w, TftState* s) {
    if (!confirm(
            w,
            L"Borrar imágenes y animaciones almacenadas en la base APEX. El software oficial usa borrado del chip de memoria de pantalla (AC); no hay lectura de respaldo ni garantía comprobada del alcance físico. No es reversible. ¿Continuar?"))
        return TRUE;
    startTftTask(w, s, L"Borrando imágenes...", L"", [] {
        OperationLock lock;
        Hid h(Mode::Receiver);
        Protocol p(h);
        p.clearTftImages();
        return std::wstring(L"Borrado aceptado por la base.");
    });
    return TRUE;
}

}
