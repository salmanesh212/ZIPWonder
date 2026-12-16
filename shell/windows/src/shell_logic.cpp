// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "shell_logic.h"

#include <algorithm>
#include <cwctype>

namespace zw::shell {

namespace {

// Extensions reconnues, de la plus longue à la plus courte pour que « .tar.gz » passe avant « .gz ».
// « .gz » et « .bz2 » seuls ne sont pas proposés : ZipWonder ne sait pas encore les extraire (ADR-0004).
const wchar_t *const kArchiveSuffixes[] = {L".tar.bz2", L".tar.gz", L".tbz2", L".tgz", L".tbz", L".tar", L".zip"};

std::wstring lower(std::wstring s)
{
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    return s;
}

std::wstring fileName(const std::wstring &path)
{
    const size_t slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? path : path.substr(slash + 1);
}

bool endsWith(const std::wstring &s, const std::wstring &suffix)
{
    return s.size() > suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

bool allArchives(const std::vector<std::wstring> &selection)
{
    return !selection.empty()
           && std::all_of(selection.begin(), selection.end(), [](const std::wstring &p) { return looksLikeArchive(p); });
}

void appendUtf8(std::string &out, char32_t cp)
{
    if (cp < 0x80) {
        out += static_cast<char>(cp);
    } else if (cp < 0x800) {
        out += static_cast<char>(0xC0 | (cp >> 6));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        out += static_cast<char>(0xE0 | (cp >> 12));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    } else {
        out += static_cast<char>(0xF0 | (cp >> 18));
        out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (cp & 0x3F));
    }
}

} // namespace

bool looksLikeArchive(const std::wstring &path)
{
    const std::wstring name = lower(fileName(path));
    for (const wchar_t *suffix : kArchiveSuffixes) {
        if (endsWith(name, suffix))
            return true;
    }
    return false;
}

std::wstring archiveBaseName(const std::wstring &path)
{
    const std::wstring name = fileName(path);
    const std::wstring low = lower(name);
    for (const wchar_t *suffix : kArchiveSuffixes) {
        const std::wstring s(suffix);
        if (endsWith(low, s))
            return name.substr(0, name.size() - s.size());
    }
    const size_t dot = name.find_last_of(L'.');
    return dot == std::wstring::npos || dot == 0 ? name : name.substr(0, dot);
}

bool isVerbVisible(Verb verb, const std::vector<std::wstring> &selection)
{
    if (selection.empty())
        return false;
    const bool archives = allArchives(selection);
    switch (verb) {
    case Verb::Compress:
        return !archives;
    case Verb::ExtractHere:
    case Verb::ExtractTo:
        return archives;
    case Verb::Open:
        return archives && selection.size() == 1;
    }
    return false;
}

std::wstring verbTitle(Verb verb, Language language, const std::vector<std::wstring> &selection)
{
    const bool single = selection.size() == 1;
    const std::wstring name = single ? archiveBaseName(selection.front()) : std::wstring();
    // Isolation bidirectionnelle (U+2068 FSI ... U+2069 PDI) : un nom latin ne casse pas une phrase arabe.
    // Construite par valeur : MSVC refuse ces caracteres dans le source (protection « Trojan Source »).
    const std::wstring isolated = std::wstring(1, wchar_t(0x2068)) + name + std::wstring(1, wchar_t(0x2069));
    switch (language) {
    case Language::French:
        switch (verb) {
        case Verb::Compress:
            return L"Compresser avec ZipWonder";
        case Verb::ExtractHere:
            return L"Extraire ici";
        case Verb::ExtractTo:
            return single ? L"Extraire vers « " + name + L" »" : L"Extraire chacune dans son dossier";
        case Verb::Open:
            return L"Ouvrir avec ZipWonder";
        }
        break;
    case Language::English:
        switch (verb) {
        case Verb::Compress:
            return L"Compress with ZipWonder";
        case Verb::ExtractHere:
            return L"Extract here";
        case Verb::ExtractTo:
            return single ? L"Extract to “" + name + L"”" : L"Extract each to its own folder";
        case Verb::Open:
            return L"Open with ZipWonder";
        }
        break;
    case Language::Arabic:
        switch (verb) {
        case Verb::Compress:
            return L"ضغط باستخدام ZipWonder";
        case Verb::ExtractHere:
            return L"استخراج هنا";
        case Verb::ExtractTo:
            return single ? L"استخراج إلى «" + isolated + L"»"
                          : L"استخراج كل أرشيف "
                            L"في مجلده";
        case Verb::Open:
            return L"فتح باستخدام ZipWonder";
        }
        break;
    }
    return {};
}

const wchar_t *verbOption(Verb verb)
{
    switch (verb) {
    case Verb::Compress:
        return L"--compress";
    case Verb::ExtractHere:
        return L"--extract-here";
    case Verb::ExtractTo:
        return L"--extract-to";
    case Verb::Open:
        return L"--open";
    }
    return L"";
}

std::wstring quoteArgument(const std::wstring &argument)
{
    if (!argument.empty() && argument.find_first_of(L" \t\n\v\"") == std::wstring::npos)
        return argument;
    std::wstring out = L"\"";
    size_t backslashes = 0;
    for (const wchar_t c : argument) {
        if (c == L'\\') {
            ++backslashes;
            continue;
        }
        if (c == L'"') {
            out.append(backslashes * 2 + 1, L'\\');
        } else {
            out.append(backslashes, L'\\');
        }
        backslashes = 0;
        out += c;
    }
    out.append(backslashes * 2, L'\\');  // avant le guillemet final, les \ doivent être doublés
    out += L'"';
    return out;
}

std::wstring buildCommandLine(const std::wstring &exePath, Verb verb, const std::vector<std::wstring> &paths,
                              size_t maxLength)
{
    std::wstring line = quoteArgument(exePath) + L' ' + verbOption(verb) + L" --";
    for (const std::wstring &p : paths) {
        line += L' ';
        line += quoteArgument(p);
        if (line.size() > maxLength)
            return {};
    }
    return line;
}

std::wstring buildListCommandLine(const std::wstring &exePath, Verb verb, const std::wstring &listFile)
{
    return quoteArgument(exePath) + L' ' + verbOption(verb) + L" --list " + quoteArgument(listFile);
}

std::string listFileContent(const std::vector<std::wstring> &paths)
{
    std::string out;
    for (const std::wstring &p : paths) {
        for (size_t i = 0; i < p.size(); ++i) {
            char32_t cp = p[i];
            if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < p.size() && p[i + 1] >= 0xDC00 && p[i + 1] <= 0xDFFF) {
                cp = 0x10000 + ((cp - 0xD800) << 10) + (static_cast<char32_t>(p[i + 1]) - 0xDC00);
                ++i;
            }
            if (cp == U'\n' || cp == U'\r')
                continue;  // un chemin Windows ne contient jamais de saut de ligne
            appendUtf8(out, cp);
        }
        out += '\n';
    }
    return out;
}

Language pickLanguage(const std::wstring &zipWonderSetting, unsigned short windowsPrimaryLanguage)
{
    if (zipWonderSetting == L"fr")
        return Language::French;
    if (zipWonderSetting == L"en")
        return Language::English;
    if (zipWonderSetting == L"ar")
        return Language::Arabic;
    if (windowsPrimaryLanguage == 0x0C)
        return Language::French;
    if (windowsPrimaryLanguage == 0x01)
        return Language::Arabic;
    return Language::English;
}

} // namespace zw::shell
