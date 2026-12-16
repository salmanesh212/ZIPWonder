// SPDX-License-Identifier: LicenseRef-ZipWonder-Proprietary
// Copyright (c) 2026 Mohamed Salmane SHAME. Tous droits réservés.
#include "palette.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

using zw::ui::contrastRatio;

class TestPalette : public QObject
{
    Q_OBJECT

private:
    zw::ui::TokenSet m_tokens;

    void checkPairs(const QHash<QString, QColor> &s, const char *scheme,
                    const QList<std::pair<const char *, const char *>> &pairs, double minimum)
    {
        for (const auto &[fg, bg] : pairs) {
            const QString f = QString::fromLatin1(fg), b = QString::fromLatin1(bg);
            QVERIFY2(s.contains(f) && s.contains(b), qPrintable(f + QStringLiteral(" / ") + b));
            const double r = contrastRatio(s.value(f), s.value(b));
            QVERIFY2(r >= minimum, qPrintable(QStringLiteral("%1 : %2 sur %3 = %4:1 (minimum %5)")
                                                  .arg(QLatin1String(scheme), f, b)
                                                  .arg(r, 0, 'f', 2).arg(minimum)));
        }
    }

private slots:
    void initTestCase()
    {
        QString error;
        QVERIFY2(zw::ui::loadTokens(QString::fromLatin1(zw::ui::Palette::kTokensPath), m_tokens, &error),
                 qPrintable(error));
    }

    void lightAndDarkDefineTheSameTokens()
    {
        QVERIFY(m_tokens.light.size() >= 20);
        auto l = m_tokens.light.keys();
        auto d = m_tokens.dark.keys();
        std::sort(l.begin(), l.end());
        std::sort(d.begin(), d.end());
        QCOMPARE(l, d);
    }

    void contrastFormula()
    {
        QCOMPARE(qRound(contrastRatio(Qt::black, Qt::white) * 100), 2100);
        QCOMPARE(contrastRatio(Qt::white, Qt::white), 1.0);
    }

    // Garde-fou d'accessibilité : WCAG 2.1 AA, 4,5:1 pour le texte, 3:1 pour les contours.
    void textContrastMeetsWcagAA_data()
    {
        QTest::addColumn<bool>("dark");
        QTest::newRow("clair") << false;
        QTest::newRow("sombre") << true;
    }
    void textContrastMeetsWcagAA()
    {
        QFETCH(bool, dark);
        const auto &s = dark ? m_tokens.dark : m_tokens.light;
        const char *name = dark ? "sombre" : "clair";
        checkPairs(s, name,
                   {{"ink", "bg"}, {"ink", "surface"}, {"ink-2", "surface"}, {"muted", "surface"},
                    {"muted", "bg"}, {"accent", "surface"}, {"accent-ink", "accent-tint"},
                    {"on-accent", "accent"}, {"on-primary", "primary"}, {"warn-ink", "warn-tint"},
                    {"danger", "surface"}, {"danger", "danger-tint"}},
                   4.5);
        checkPairs(s, name,
                   {{"control-border", "surface"}, {"control-border", "bg"}, {"focus", "surface"},
                    {"focus", "bg"}, {"warn-icon", "warn-tint"}},
                   3.0);
    }

    void modeSwitchChangesColours()
    {
        zw::ui::Palette p;
        QVERIFY(p.isValid());
        QSignalSpy spy(&p, &zw::ui::Palette::changed);
        p.setMode(QStringLiteral("light"));
        QVERIFY(!p.isDark());
        QCOMPARE(p.token(QStringLiteral("bg")), m_tokens.light.value(QStringLiteral("bg")));
        p.setMode(QStringLiteral("dark"));
        QVERIFY(p.isDark());
        QCOMPARE(p.colors().value(QStringLiteral("bg")).value<QColor>(), m_tokens.dark.value(QStringLiteral("bg")));
        QCOMPARE(spy.count(), 2);
        p.setMode(QStringLiteral("violet")); // refusé
        QCOMPARE(p.mode(), QStringLiteral("dark"));
        QCOMPARE(spy.count(), 2);
    }

    void rejectsMalformedTokenFiles()
    {
        QTemporaryDir dir;
        const auto write = [&](const char *name, const QByteArray &content) {
            const QString path = dir.filePath(QString::fromLatin1(name));
            QFile f(path);
            if (f.open(QIODevice::WriteOnly))
                f.write(content);
            return path;
        };
        zw::ui::TokenSet out;
        QString error;
        QVERIFY(!zw::ui::loadTokens(write("a.json", "{pas du json"), out, &error));
        QVERIFY(!zw::ui::loadTokens(write("b.json", R"({"light":{}})"), out, &error));
        QVERIFY(!zw::ui::loadTokens(write("c.json", R"({"light":{"bg":"rouge?"},"dark":{}})"), out, &error));
        QVERIFY(error.contains(QStringLiteral("bg")));
        QVERIFY(!zw::ui::loadTokens(dir.filePath(QStringLiteral("absent.json")), out, &error));
    }
};

QTEST_MAIN(TestPalette)
#include "tst_palette.moc"
