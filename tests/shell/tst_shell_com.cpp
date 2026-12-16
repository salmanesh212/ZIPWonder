// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
// M8 : la vraie DLL du menu contextuel, utilisée comme l'Explorateur l'utilise, sans rien enregistrer
// dans Windows : chargement, DllGetClassObject, IExplorerCommand (GetTitle, GetState, Invoke).
// Invoke lance le vrai ZipWonder.exe (hors écran, hérité de l'environnement du test) ; on vérifie le
// résultat sur le disque.
#include "../support/archive_builder.h"
#include "zw_shell_ids.h"

#include <QDirIterator>
#include <QTemporaryDir>
#include <QtTest>

#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;
using zw::formats::FormatId;

namespace {

using GetClassObjectFn = HRESULT(STDAPICALLTYPE *)(REFCLSID, REFIID, LPVOID *);

CLSID clsid(const char *text)
{
    CLSID id{};
    const std::wstring w = L"{" + QString::fromLatin1(text).toStdWString() + L"}";
    CLSIDFromString(w.c_str(), &id);
    return id;
}

ComPtr<IShellItemArray> itemsFor(const QStringList &paths)
{
    std::vector<PIDLIST_ABSOLUTE> pidls;
    for (const QString &p : paths) {
        PIDLIST_ABSOLUTE pidl = nullptr;
        if (SUCCEEDED(SHParseDisplayName(reinterpret_cast<const wchar_t *>(QDir::toNativeSeparators(p).utf16()), nullptr,
                                         &pidl, 0, nullptr)))
            pidls.push_back(pidl);
    }
    ComPtr<IShellItemArray> items;
    SHCreateShellItemArrayFromIDLists(UINT(pidls.size()), const_cast<LPCITEMIDLIST *>(
                                          reinterpret_cast<LPCITEMIDLIST const *>(pidls.data())),
                                      &items);
    for (PIDLIST_ABSOLUTE p : pidls)
        CoTaskMemFree(p);
    return items;
}

QString takeString(LPWSTR s)
{
    const QString out = QString::fromWCharArray(s);
    CoTaskMemFree(s);
    return out;
}

} // namespace

class TstShellCom : public QObject
{
    Q_OBJECT

    QTemporaryDir m_tmp;
    HMODULE m_dll = nullptr;
    GetClassObjectFn m_getClassObject = nullptr;

    ComPtr<IExplorerCommand> command(const char *id)
    {
        ComPtr<IClassFactory> factory;
        ComPtr<IExplorerCommand> cmd;
        if (FAILED(m_getClassObject(clsid(id), IID_PPV_ARGS(&factory))))
            return cmd;
        factory->CreateInstance(nullptr, IID_PPV_ARGS(&cmd));
        return cmd;
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_tmp.isValid());
        // Le ZipWonder.exe lancé par Invoke hérite de cet environnement : profil de test, rendu hors écran.
        qputenv("ZIPWONDER_TEST_PROFILE", "1");
        qputenv("QT_QPA_PLATFORM", "offscreen");
        QVERIFY(SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)));
        // La DLL et ZipWonder.exe sont côte à côte dans le dossier de build (ZW_BUILD_DIR).
        const QString dll = QStringLiteral(ZW_BUILD_DIR "/ZipWonderShell.dll");
        m_dll = LoadLibraryW(reinterpret_cast<const wchar_t *>(QDir::toNativeSeparators(dll).utf16()));
        QVERIFY2(m_dll, qPrintable(dll));
        m_getClassObject = reinterpret_cast<GetClassObjectFn>(GetProcAddress(m_dll, "DllGetClassObject"));
        QVERIFY(m_getClassObject);
        QVERIFY(GetProcAddress(m_dll, "DllCanUnloadNow"));
    }

    void cleanupTestCase()
    {
        CoUninitialize();
    }

    void unknownClassIsRefused()
    {
        ComPtr<IClassFactory> factory;
        QCOMPARE(m_getClassObject(clsid("00000000-0000-0000-0000-000000000001"), IID_PPV_ARGS(&factory)),
                 CLASS_E_CLASSNOTAVAILABLE);
    }

    void statesFollowTheSelection()
    {
        const QString zip = m_tmp.filePath(QStringLiteral("photos.zip"));
        QCOMPARE(zwtest::build(FormatId::Zip, zip, {zwtest::file(QStringLiteral("a.txt"))}), QString());
        const QString txt = m_tmp.filePath(QStringLiteral("notes.txt"));
        QVERIFY(zwtest::writeFile(txt, "x"));

        const ComPtr<IShellItemArray> archive = itemsFor({zip});
        const ComPtr<IShellItemArray> plain = itemsFor({txt, m_tmp.path()});
        QVERIFY(archive && plain);
        struct Row { const char *id; bool onArchive; bool onPlain; };
        const Row rows[] = {{ZW_CLSID_COMPRESS, false, true}, {ZW_CLSID_EXTRACT_HERE, true, false},
                            {ZW_CLSID_EXTRACT_TO, true, false}, {ZW_CLSID_OPEN, true, false}};
        for (const Row &r : rows) {
            const ComPtr<IExplorerCommand> cmd = command(r.id);
            QVERIFY2(cmd, r.id);
            EXPCMDSTATE state{};
            QCOMPARE(cmd->GetState(archive.Get(), FALSE, &state), S_OK);
            QCOMPARE(state == ECS_ENABLED, r.onArchive);
            QCOMPARE(cmd->GetState(plain.Get(), FALSE, &state), S_OK);
            QCOMPARE(state == ECS_ENABLED, r.onPlain);
            LPWSTR title = nullptr;
            QCOMPARE(cmd->GetTitle(archive.Get(), &title), S_OK);
            QVERIFY(!takeString(title).isEmpty());
            LPWSTR icon = nullptr;
            QCOMPARE(cmd->GetIcon(archive.Get(), &icon), S_OK);
            QVERIFY(takeString(icon).endsWith(QStringLiteral("ZipWonder.exe,0")));
            GUID canonical{};
            QCOMPARE(cmd->GetCanonicalName(&canonical), S_OK);
            QVERIFY(IsEqualGUID(canonical, clsid(r.id)));
        }
    }

    // Clic sur « Extraire vers "photos" » : ZipWonder.exe est lancé, extrait, puis se ferme seul.
    void invokeExtractToRunsZipWonder()
    {
        QDir().mkpath(m_tmp.filePath(QStringLiteral("clic")));
        const QString zip = m_tmp.filePath(QStringLiteral("clic/été 2026.zip"));
        QCOMPARE(zwtest::build(FormatId::Zip, zip, {zwtest::file(QStringLiteral("d/b.txt"), "bonjour")}), QString());
        const ComPtr<IExplorerCommand> cmd = command(ZW_CLSID_EXTRACT_TO);
        QVERIFY(cmd);
        const ComPtr<IShellItemArray> items = itemsFor({zip});
        QCOMPARE(cmd->Invoke(items.Get(), nullptr), S_OK);
        const QString extracted = m_tmp.filePath(QStringLiteral("clic/été 2026/d/b.txt"));
        QTRY_VERIFY_WITH_TIMEOUT(QFileInfo::exists(extracted), 30000);
        QCOMPARE(zwtest::readFile(extracted), QByteArray("bonjour"));
    }
};

QTEST_GUILESS_MAIN(TstShellCom)
#include "tst_shell_com.moc"
