// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
//
// Entrées du menu contextuel de l'Explorateur de Windows 11 (IExplorerCommand), M8.
// Cette DLL est chargée DANS l'Explorateur (ou son processus de substitution COM) : elle ne lit aucune
// archive, n'utilise pas Qt et ne fait que lancer ZipWonder.exe, placé dans le même dossier qu'elle.
// Un plantage de ZipWonder ne peut donc pas faire tomber l'Explorateur.

#include "shell_logic.h"
#include "zw_shell_ids.h"

#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shlwapi.h>
#include <wrl/client.h>
#include <wrl/implements.h>
#include <wrl/module.h>

#include <string>
#include <vector>

using Microsoft::WRL::ClassicCom;
using Microsoft::WRL::ComPtr;
using Microsoft::WRL::InhibitRoOriginateError;
using Microsoft::WRL::Module;
using Microsoft::WRL::RuntimeClass;
using Microsoft::WRL::RuntimeClassFlags;
using zw::shell::Verb;

namespace {

HMODULE g_module = nullptr;

// Dossier de cette DLL : ZipWonder.exe est installé à côté.
std::wstring moduleFolder()
{
    std::wstring path(MAX_PATH, L'\0');
    for (;;) {
        const DWORD n = GetModuleFileNameW(g_module, path.data(), static_cast<DWORD>(path.size()));
        if (n == 0)
            return {};
        if (n < path.size()) {
            path.resize(n);
            break;
        }
        path.resize(path.size() * 2);
    }
    const size_t slash = path.find_last_of(L'\\');
    return slash == std::wstring::npos ? std::wstring() : path.substr(0, slash);
}

std::vector<std::wstring> selectionPaths(IShellItemArray *items)
{
    std::vector<std::wstring> paths;
    DWORD count = 0;
    if (!items || FAILED(items->GetCount(&count)))
        return paths;
    paths.reserve(count);
    for (DWORD i = 0; i < count; ++i) {
        ComPtr<IShellItem> item;
        if (FAILED(items->GetItemAt(i, &item)))
            continue;
        PWSTR name = nullptr;
        // Seuls les vrais fichiers du disque sont pris en charge (pas les éléments virtuels).
        if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &name)) && name) {
            paths.emplace_back(name);
            CoTaskMemFree(name);
        }
    }
    return paths;
}

zw::shell::Language currentLanguage()
{
    // Réglage enregistré par ZipWonder (QSettings : HKCU\Software\ZipWonder\ZipWonder\display, « language »).
    wchar_t value[16] = {};
    DWORD size = sizeof(value);
    std::wstring setting;
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\ZipWonder\\ZipWonder\\display", L"language", RRF_RT_REG_SZ,
                     nullptr, value, &size)
        == ERROR_SUCCESS)
        setting = value;
    return zw::shell::pickLanguage(setting, PRIMARYLANGID(GetUserDefaultUILanguage()));
}

// Écrit la liste des chemins dans un fichier temporaire (grandes sélections). Retourne son chemin.
std::wstring writeListFile(const std::vector<std::wstring> &paths)
{
    wchar_t tempDir[MAX_PATH + 1] = {};
    if (GetTempPathW(MAX_PATH + 1, tempDir) == 0)
        return {};
    GUID guid{};
    if (FAILED(CoCreateGuid(&guid)))
        return {};
    wchar_t guidText[40] = {};
    StringFromGUID2(guid, guidText, 40);
    const std::wstring file = std::wstring(tempDir) + L"zipwonder-liste-" + guidText + L".txt";
    const HANDLE h = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_TEMPORARY, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return {};
    const std::string content = zw::shell::listFileContent(paths);
    DWORD written = 0;
    const BOOL ok = WriteFile(h, content.data(), static_cast<DWORD>(content.size()), &written, nullptr);
    CloseHandle(h);
    if (!ok || written != content.size()) {
        DeleteFileW(file.c_str());
        return {};
    }
    return file;
}

HRESULT launchZipWonder(Verb verb, const std::vector<std::wstring> &paths)
{
    const std::wstring folder = moduleFolder();
    if (folder.empty() || paths.empty())
        return E_FAIL;
    const std::wstring exe = folder + L"\\ZipWonder.exe";
    std::wstring command = zw::shell::buildCommandLine(exe, verb, paths);
    if (command.empty()) {
        const std::wstring list = writeListFile(paths);
        if (list.empty())
            return E_FAIL;
        command = zw::shell::buildListCommandLine(exe, verb, list);
    }
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    // Le dossier de travail est celui de ZipWonder, jamais celui de la sélection.
    if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr, folder.c_str(), &si, &pi))
        return HRESULT_FROM_WIN32(GetLastError());
    // Laisse ZipWonder passer au premier plan (l'Explorateur en a le droit au moment du clic).
    AllowSetForegroundWindow(pi.dwProcessId);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return S_OK;
}

HRESULT copyString(const std::wstring &text, LPWSTR *out)
{
    return SHStrDupW(text.c_str(), out);
}

// Self : la classe finale, qui porte le CLSID (motif CRTP).
template<class Self, Verb V>
class Command : public RuntimeClass<RuntimeClassFlags<ClassicCom | InhibitRoOriginateError>, IExplorerCommand>
{
public:
    IFACEMETHODIMP GetTitle(IShellItemArray *items, LPWSTR *name) override
    {
        *name = nullptr;
        return copyString(zw::shell::verbTitle(V, currentLanguage(), selectionPaths(items)), name);
    }

    IFACEMETHODIMP GetIcon(IShellItemArray *, LPWSTR *icon) override
    {
        // Icône de ZipWonder.exe (ressource 1), placée à côté de la DLL.
        *icon = nullptr;
        const std::wstring folder = moduleFolder();
        if (folder.empty())
            return E_NOTIMPL;
        return copyString(folder + L"\\ZipWonder.exe,0", icon);
    }

    IFACEMETHODIMP GetToolTip(IShellItemArray *, LPWSTR *tip) override
    {
        *tip = nullptr;
        return E_NOTIMPL;
    }

    IFACEMETHODIMP GetCanonicalName(GUID *guid) override
    {
        *guid = __uuidof(Self);
        return S_OK;
    }

    IFACEMETHODIMP GetState(IShellItemArray *items, BOOL, EXPCMDSTATE *state) override
    {
        *state = zw::shell::isVerbVisible(V, selectionPaths(items)) ? ECS_ENABLED : ECS_HIDDEN;
        return S_OK;
    }

    IFACEMETHODIMP Invoke(IShellItemArray *items, IBindCtx *) override
    {
        const std::vector<std::wstring> paths = selectionPaths(items);
        if (!zw::shell::isVerbVisible(V, paths))
            return S_OK;
        return launchZipWonder(V, paths);
    }

    IFACEMETHODIMP GetFlags(EXPCMDFLAGS *flags) override
    {
        *flags = ECF_DEFAULT;
        return S_OK;
    }

    IFACEMETHODIMP EnumSubCommands(IEnumExplorerCommand **commands) override
    {
        *commands = nullptr;
        return E_NOTIMPL;
    }
};

class __declspec(uuid(ZW_CLSID_COMPRESS)) CompressCommand final : public Command<CompressCommand, Verb::Compress> {};
class __declspec(uuid(ZW_CLSID_EXTRACT_HERE)) ExtractHereCommand final
    : public Command<ExtractHereCommand, Verb::ExtractHere> {};
class __declspec(uuid(ZW_CLSID_EXTRACT_TO)) ExtractToCommand final : public Command<ExtractToCommand, Verb::ExtractTo> {};
class __declspec(uuid(ZW_CLSID_OPEN)) OpenCommand final : public Command<OpenCommand, Verb::Open> {};

CoCreatableClass(CompressCommand)
CoCreatableClass(ExtractHereCommand)
CoCreatableClass(ExtractToCommand)
CoCreatableClass(OpenCommand)

} // namespace

STDAPI DllCanUnloadNow()
{
    return Module<Microsoft::WRL::InProc>::GetModule().GetObjectCount() == 0 ? S_OK : S_FALSE;
}

STDAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, LPVOID *ppv)
{
    return Module<Microsoft::WRL::InProc>::GetModule().GetClassObject(rclsid, riid, ppv);
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
        DisableThreadLibraryCalls(module);
    }
    return TRUE;
}
