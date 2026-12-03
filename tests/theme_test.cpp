#include <QtTest>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QPixmap>
#include <QTemporaryDir>
#include <QUuid>
#include "theme.h"

namespace {
const QByteArray kWin2kToml = R"TOML(
# Windows 2000 "Standard" color scheme.
mode = "light"
accent = "#0a246a"
selection = "#0a246a"
selection_background = "#0a246a"
selection_foreground = "#ffffff"
muted = "#808080"
background = "#ffffff"
dark_background = "#d4d0c8"
darker_background = "#808080"
lighter_background = "#d4d0c8"
foreground = "#000000"
dark_foreground = "#808080"
light_foreground = "#404040"
)TOML";

const QByteArray kWhiteToml = R"TOML(
mode = "light"
accent = "#6e6e6e"
selection = "#c0c0c0"
muted = "#808080"
background = "#ffffff"
dark_background = "#f5f5f5"
darker_background = "#e8e8e8"
lighter_background = "#c0c0c0"
foreground = "#000000"
dark_foreground = "#c0c0c0"
light_foreground = "#000000"
bright_foreground = "#000000"
)TOML";

const QByteArray kLatteToml = R"TOML(
mode = "light"
accent = "#1e66f5"
selection = "#ccd0da"
muted = "#acb0be"
background = "#eff1f5"
dark_background = "#e3e4e8"
darker_background = "#d7d8dc"
lighter_background = "#dce0e8"
foreground = "#4c4f69"
dark_foreground = "#9ca0b0"
light_foreground = "#5c5f77"
)TOML";

const QByteArray kMatteBlackToml = R"TOML(
mode = "dark"
accent = "#e68e0d"
selection = "#2a2a2a"
muted = "#333333"
background = "#121212"
dark_background = "#0d0d0d"
darker_background = "#090909"
lighter_background = "#1e1e1e"
foreground = "#bebebe"
dark_foreground = "#555555"
light_foreground = "#8a8a8d"
)TOML";

const QByteArray kJadeHorseToml = R"TOML(
mode = "dark"
accent = "#8bcbb1"
selection = "#2b5147"
muted = "#64887b"
background = "#142620"
dark_background = "#0f1e19"
darker_background = "#0a1713"
lighter_background = "#203b31"
foreground = "#dfede5"
dark_foreground = "#91ad9f"
light_foreground = "#bed6c9"
)TOML";

void verifyOpaquePixelsMatch(const QImage &rawImg, const QColor &expected) {
    QImage img = rawImg.convertToFormat(QImage::Format_ARGB32);
    int opaqueCount = 0;
    int transparentCount = 0;
    for (int y = 0; y < img.height(); ++y) {
        const QRgb *line = reinterpret_cast<const QRgb*>(img.constScanLine(y));
        for (int x = 0; x < img.width(); ++x) {
            const int alpha = qAlpha(line[x]);
            if (alpha == 0) {
                ++transparentCount;
            } else if (alpha >= 240) {
                ++opaqueCount;
                QVERIFY2(qAbs(qRed(line[x]) - expected.red()) <= 2
                         && qAbs(qGreen(line[x]) - expected.green()) <= 2
                         && qAbs(qBlue(line[x]) - expected.blue()) <= 2,
                         qPrintable(QString("Pixel (%1,%2) got rgb(%3,%4,%5) expected %6")
                                    .arg(x).arg(y).arg(qRed(line[x])).arg(qGreen(line[x])).arg(qBlue(line[x]))
                                    .arg(expected.name())));
            }
        }
    }
    QVERIFY(opaqueCount > 100);
    QVERIFY(transparentCount > 100);
}
}

class ThemeTest : public QObject {
    Q_OBJECT
private slots:
    void win2kTheme() {
        Theme theme;
        theme.loadFromData(kWin2kToml);
        const auto c = theme.colors();
        QVERIFY(theme.isLight());
        QCOMPARE(c["isLight"].toBool(), true);
        QCOMPARE(c["window"].toString(), QString("#d4d0c8"));
        QCOMPARE(c["panel"].toString(), QString("#d4d0c8"));
        QCOMPARE(c["background"].toString(), QString("#ffffff"));
        QCOMPARE(c["button"].toString(), QString("#d4d0c8"));
        QCOMPARE(c["border"].toString(), QString("#808080"));
        QCOMPARE(c["selection"].toString(), QString("#0a246a"));
        QCOMPARE(c["selectionForeground"].toString(), QString("#ffffff"));
        QCOMPARE(c["foreground"].toString(), QString("#000000"));
        QCOMPARE(c["accent"].toString(), QString("#0a246a"));
        QCOMPARE(c["accentText"].toString(), QString("#0a246a"));
        QCOMPARE(c["alternateBase"].toString(), QString("#f5f5f5"));
        QCOMPARE(theme.iconSource(), QString("image://themed/portalview?color=000000"));

        const QColor bg(c["background"].toString());
        const QColor panel(c["panel"].toString());
        const QColor mutedFg(c["mutedForeground"].toString());
        const QColor disabledFg(c["disabledForeground"].toString());
        QVERIFY(Theme::contrastRatio(mutedFg, bg) >= 4.5);
        QVERIFY(Theme::contrastRatio(mutedFg, panel) >= 4.5);
        QVERIFY(mutedFg != QColor("#000000"));
        QVERIFY(Theme::contrastRatio(disabledFg, bg) >= 3.0);
        QVERIFY(Theme::contrastRatio(disabledFg, panel) >= 3.0);
    }

    void whiteTheme() {
        Theme theme;
        theme.loadFromData(kWhiteToml);
        const auto c = theme.colors();
        QVERIFY(theme.isLight());
        QCOMPARE(c["window"].toString(), QString("#f5f5f5"));
        QCOMPARE(c["panel"].toString(), QString("#f5f5f5"));
        QCOMPARE(c["background"].toString(), QString("#ffffff"));
        QCOMPARE(c["button"].toString(), QString("#f5f5f5"));
        QCOMPARE(c["alternateBase"].toString(), QString("#f5f5f5"));
        QCOMPARE(c["border"].toString(), QString("#808080"));
        QCOMPARE(c["selection"].toString(), QString("#c0c0c0"));
        QCOMPARE(c["selectionForeground"].toString(), QString("#000000"));
        QCOMPARE(c["accentText"].toString(), QString("#6e6e6e"));

        const QColor mutedFg(c["mutedForeground"].toString());
        QVERIFY2(mutedFg != QColor("#000000"), "mutedForeground must not use light_foreground (#000000 on white)");
        QVERIFY(Theme::contrastRatio(mutedFg, QColor("#ffffff")) >= 4.5);
        QVERIFY(Theme::contrastRatio(mutedFg, QColor("#f5f5f5")) >= 4.5);
    }

    void catppuccinLatteTheme() {
        Theme theme;
        theme.loadFromData(kLatteToml);
        const auto c = theme.colors();
        QVERIFY(theme.isLight());
        QCOMPARE(c["panel"].toString(), QString("#e3e4e8"));
        QCOMPARE(c["background"].toString(), QString("#eff1f5"));
        QCOMPARE(c["button"].toString(), QString("#e3e4e8"));
        QCOMPARE(c["border"].toString(), QString("#acb0be"));
        QCOMPARE(c["selection"].toString(), QString("#ccd0da"));
        QVERIFY(Theme::contrastRatio(QColor(c["selectionForeground"].toString()), QColor(c["selection"].toString())) >= 4.5);
        QVERIFY(Theme::contrastRatio(QColor(c["accentText"].toString()), QColor(c["background"].toString())) >= 4.5);
        QVERIFY(Theme::contrastRatio(QColor(c["mutedForeground"].toString()), QColor(c["panel"].toString())) >= 4.5);
    }

    void minimalLightAndTomlSyntax() {
        const QByteArray minimalToml = R"TOML(
# Minimal light theme using single quotes, bare hex, and trailing comments
background = '#ffffff' # pure white base
foreground = #111111 # near-black text
)TOML";
        Theme theme;
        theme.loadFromData(minimalToml);
        const auto c = theme.colors();
        QVERIFY(theme.isLight());
        QCOMPARE(c["background"].toString(), QString("#ffffff"));
        QCOMPARE(c["foreground"].toString(), QString("#111111"));
        QCOMPARE(c["panel"].toString(), QColor("#ffffff").darker(106).name());
        QCOMPARE(c["button"].toString(), c["panel"].toString());
        // Ensure no stale dark defaults (#1e1e1e, #333333, #121212) leaked in.
        QVERIFY(QColor(c["panel"].toString()).lightnessF() > 0.8);
        QVERIFY(QColor(c["button"].toString()).lightnessF() > 0.8);
        QVERIFY(QColor(c["selection"].toString()).lightnessF() > 0.5);
        QVERIFY(Theme::contrastRatio(QColor(c["border"].toString()), QColor(c["panel"].toString())) >= 1.4);
        QVERIFY(Theme::contrastRatio(QColor(c["selection"].toString()), QColor(c["background"].toString())) >= 1.35);
        QVERIFY(Theme::contrastRatio(QColor(c["selectionForeground"].toString()), QColor(c["selection"].toString())) >= 4.5);
        QVERIFY(Theme::contrastRatio(QColor(c["mutedForeground"].toString()), QColor(c["panel"].toString())) >= 4.5);
        QVERIFY(Theme::contrastRatio(QColor(c["accentText"].toString()), QColor(c["background"].toString())) >= 4.5);
    }

    void darkThemes() {
        Theme theme;
        theme.loadFromData(kMatteBlackToml);
        auto c = theme.colors();
        QVERIFY(!theme.isLight());
        QCOMPARE(c["panel"].toString(), QString("#0d0d0d"));
        QCOMPARE(c["background"].toString(), QString("#121212"));
        QCOMPARE(c["button"].toString(), QString("#1e1e1e"));
        QCOMPARE(c["border"].toString(), QString("#333333"));
        QCOMPARE(c["accentText"].toString(), QString("#e68e0d"));
        QVERIFY(Theme::contrastRatio(QColor(c["selection"].toString()), QColor(c["background"].toString())) >= 1.35);
        QVERIFY(Theme::contrastRatio(QColor(c["selectionForeground"].toString()), QColor(c["selection"].toString())) >= 4.5);
        QVERIFY(Theme::contrastRatio(QColor(c["mutedForeground"].toString()), QColor(c["background"].toString())) >= 4.5);

        theme.loadFromData(kJadeHorseToml);
        c = theme.colors();
        QVERIFY(!theme.isLight());
        QCOMPARE(c["panel"].toString(), QString("#0f1e19"));
        QCOMPARE(c["background"].toString(), QString("#142620"));
        QCOMPARE(c["button"].toString(), QString("#203b31"));
        QCOMPARE(c["border"].toString(), QString("#64887b"));
        QCOMPARE(c["selection"].toString(), QString("#2b5147"));
        QCOMPARE(c["mutedForeground"].toString(), QString("#91ad9f"));
        QVERIFY(Theme::contrastRatio(QColor(c["selectionForeground"].toString()), QColor(c["selection"].toString())) >= 4.5);
    }

    void envOverrideReloadsLive() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QDir(dir.path()).mkpath("theme");
        const QString tomlPath = dir.filePath("theme/colors.toml");
        {
            QFile f(tomlPath);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(kWin2kToml);
        }
        qputenv("PORTALVIEW_THEME_DIR", dir.path().toUtf8());
        Theme theme;
        QCOMPARE(theme.colors()["window"].toString(), QString("#d4d0c8"));
        QCOMPARE(theme.colors()["selection"].toString(), QString("#0a246a"));

        QSignalSpy spy(&theme, &Theme::changed);
        {
            QFile f(tomlPath);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            f.write(kMatteBlackToml);
        }
        theme.reload();
        QCOMPARE(spy.count(), 1);
        QVERIFY(!theme.isLight());
        QCOMPARE(theme.colors()["window"].toString(), QString("#0d0d0d"));
        qunsetenv("PORTALVIEW_THEME_DIR");
    }

    void tintedIconAndImageProvider() {
        const QImage blackImg = Theme::tintImage(QStringLiteral(":/icons/portalview.png"), QColor("#000000"), QSize(42, 42));
        QVERIFY(!blackImg.isNull());
        QCOMPARE(blackImg.size(), QSize(42, 42));
        verifyOpaquePixelsMatch(blackImg, QColor("#000000"));

        ThemedIconProvider provider;
        QSize outSize;
        const QImage navyImg = provider.requestImage(QStringLiteral("portalview?color=0a246a"), &outSize, QSize(72, 72));
        QVERIFY(!navyImg.isNull());
        QCOMPARE(outSize, QSize(72, 72));
        verifyOpaquePixelsMatch(navyImg, QColor("#0a246a"));

        Theme theme;
        theme.loadFromData(kWin2kToml);
        const QIcon icon = theme.tintedIcon();
        QVERIFY(!icon.isNull());
        verifyOpaquePixelsMatch(icon.pixmap(48, 48).toImage(), QColor("#000000"));
    }
};

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("PortalviewTests");
    QCoreApplication::setApplicationName("theme-" + QUuid::createUuid().toString(QUuid::WithoutBraces));
    ThemeTest test;
    return QTest::qExec(&test, argc, argv);
}
#include "theme_test.moc"
