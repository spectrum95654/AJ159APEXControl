#include "AutomationInternal.hpp"

namespace aj159apexcontrol::automation {

void check(HRESULT hr, const char* what) {
    if (FAILED(hr)) {
        char b[16]{};
        std::snprintf(b, sizeof(b), "0x%08lX", static_cast<unsigned long>(hr));
        throw std::runtime_error(std::string(what) + " (" + b + ")");
    }
}

std::wstring processSid(HANDLE process) {
    Handle t;
    if (!OpenProcessToken(process, TOKEN_QUERY, &t.v))
        throw std::runtime_error("No se pudo abrir el token.");
    DWORD n = 0;
    GetTokenInformation(t.v, TokenUser, nullptr, 0, &n);
    if (!n)
        throw std::runtime_error("No se pudo leer SID.");
    std::vector<unsigned char> b(n);
    if (!GetTokenInformation(t.v, TokenUser, b.data(), n, &n))
        throw std::runtime_error("No se pudo leer usuario.");
    LocalString s;
    if (!ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(b.data())->User.Sid, &s.v))
        throw std::runtime_error("No se pudo convertir SID.");
    return s.v;
}

std::wstring sid() {
    return processSid(GetCurrentProcess());
}

void validateSid(const std::wstring& value) {
    PSID raw = nullptr;
    if (!ConvertStringSidToSidW(value.c_str(), &raw))
        throw std::runtime_error("SID de usuario inválido.");
    LocalFree(raw);
    if (value.find_first_not_of(L"S-0123456789") != std::wstring::npos)
        throw std::runtime_error("SID de usuario inválido.");
}

std::wstring exePath() {
    std::wstring p(32768, L'\0');
    DWORD n = GetModuleFileNameW(nullptr, p.data(), static_cast<DWORD>(p.size()));
    if (!n || n >= p.size())
        throw std::runtime_error("No se pudo identificar AjazzControl.exe.");
    p.resize(n);
    return p;
}

std::wstring xml(const std::wstring& s) {
    std::wstring out;
    for (auto c : s) {
        switch (c) {
            case L'&':
                out += L"&amp;";
                break;
            case L'<':
                out += L"&lt;";
                break;
            case L'>':
                out += L"&gt;";
                break;
            case L'\"':
                out += L"&quot;";
                break;
            case L'\'':
                out += L"&apos;";
                break;
            default:
                out += c;
        }
    }
    return out;
}

}
