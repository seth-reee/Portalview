#pragma once
#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIcon>
#include <QImage>
#include <QMap>
#include <QObject>
#include <QPainter>
#include <QPixmap>
#include <QQuickImageProvider>
#include <QRegularExpression>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QVariantMap>
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <optional>

class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap colors READ colors NOTIFY changed)
    Q_PROPERTY(bool isLight READ isLight NOTIFY changed)
    Q_PROPERTY(QString iconSource READ iconSource NOTIFY changed)
public:
    explicit Theme(QObject *parent = nullptr) : QObject(parent) {
        reload();
        auto timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, &Theme::reload);
        timer->start(2000);
    }

    QVariantMap colors() const { return m_colors; }
    bool isLight() const { return m_isLight; }
    QString iconSource() const { return m_iconSource; }

    Q_INVOKABLE void reload() {
        const QString path = resolveThemePath();
        QFile file(path);
        const QByteArray data = file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        if (m_initialized && path == m_path && data == m_data) return;
        m_initialized = true;
        m_path = path;
        m_data = data;
        applyToml(data);
    }

    void loadFromData(const QByteArray &data) {
        m_initialized = true;
        m_path.clear();
        m_data = data;
        applyToml(data);
    }

    static QString resolveThemePath() {
        const QString overrideDir = qEnvironmentVariable("PORTALVIEW_THEME_DIR").trimmed();
        if (!overrideDir.isEmpty()) {
            const QFileInfo info(overrideDir);
            if (info.isFile()) return info.filePath();
            const QString direct = QDir(overrideDir).filePath(QStringLiteral("colors.toml"));
            if (QFileInfo::exists(direct)) return direct;
            const QString nested = QDir(overrideDir).filePath(QStringLiteral("theme/colors.toml"));
            if (QFileInfo::exists(nested)) return nested;
            return direct;
        }
        const QString state = qEnvironmentVariable("XDG_STATE_HOME", QDir::homePath() + QStringLiteral("/.local/state"));
        return state + QStringLiteral("/omarchy/current/theme/colors.toml");
    }

    static double contrastRatio(const QColor &a, const QColor &b) {
        double l1 = relativeLuminance(a);
        double l2 = relativeLuminance(b);
        if (l1 < l2) std::swap(l1, l2);
        return (l1 + 0.05) / (l2 + 0.05);
    }

    static QImage tintImage(const QString &resourcePath, const QColor &tint, const QSize &requestedSize = QSize()) {
        QImage source(resourcePath);
        if (source.isNull()) return source;
        if (requestedSize.isValid() && !requestedSize.isEmpty()) {
            source = source.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
        QImage tinted = source.convertToFormat(QImage::Format_ARGB32_Premultiplied);
        QPainter painter(&tinted);
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(tinted.rect(), tint);
        painter.end();
        return tinted;
    }

    QIcon tintedIcon(const QString &resourcePath = QStringLiteral(":/icons/portalview.png")) const {
        const QColor fg(m_colors.value(QStringLiteral("foreground")).toString());
        const QImage img = tintImage(resourcePath, fg.isValid() ? fg : QColor(QStringLiteral("#bebebe")));
        if (img.isNull()) return QIcon(resourcePath);
        QIcon icon;
        for (int s : {16, 22, 24, 32, 48, 64, 128, 256}) {
            icon.addPixmap(QPixmap::fromImage(img.scaled(s, s, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
        }
        return icon;
    }

signals:
    void changed();

private:
    static double linearize(double c) {
        return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
    }

    static double relativeLuminance(const QColor &c) {
        return 0.2126 * linearize(c.redF()) + 0.7152 * linearize(c.greenF()) + 0.0722 * linearize(c.blueF());
    }

    static QColor blend(const QColor &from, const QColor &to, double t) {
        t = std::clamp(t, 0.0, 1.0);
        return QColor(
            static_cast<int>(std::lround(from.red() + (to.red() - from.red()) * t)),
            static_cast<int>(std::lround(from.green() + (to.green() - from.green()) * t)),
            static_cast<int>(std::lround(from.blue() + (to.blue() - from.blue()) * t))
        );
    }

    static QColor highestContrast(const QColor &against, std::initializer_list<QColor> candidates) {
        QColor best;
        double bestRatio = -1.0;
        for (const QColor &candidate : candidates) {
            if (!candidate.isValid()) continue;
            const double ratio = contrastRatio(candidate, against);
            if (ratio > bestRatio) {
                bestRatio = ratio;
                best = candidate;
            }
        }
        return best.isValid() ? best : QColor(Qt::black);
    }

    static QColor ensureContrast(const QColor &start, const QColor &target, const QColor &bg1, const QColor &bg2, double minRatio) {
        auto ok = [&](const QColor &c) {
            return contrastRatio(c, bg1) >= minRatio && contrastRatio(c, bg2) >= minRatio;
        };
        if (ok(start)) return start;
        double lo = 0.0, hi = 1.0;
        for (int i = 0; i < 16; ++i) {
            const double mid = 0.5 * (lo + hi);
            if (ok(blend(start, target, mid))) hi = mid;
            else lo = mid;
        }
        const QColor blended = blend(start, target, hi);
        if (ok(blended)) return blended;
        const QColor fallback = highestContrast(bg1, {target, QColor(Qt::black), QColor(Qt::white)});
        return ok(fallback) ? fallback : target;
    }

    static QColor ensureSelectionContrast(const QColor &start, const QColor &target,
                                          const QColor &bg, const QColor &altBg,
                                          double minBgRatio, double minAltRatio) {
        auto ok = [&](const QColor &c) {
            return contrastRatio(c, bg) >= minBgRatio && contrastRatio(c, altBg) >= minAltRatio;
        };
        if (ok(start)) return start;
        double lo = 0.0, hi = 1.0;
        for (int i = 0; i < 16; ++i) {
            const double mid = 0.5 * (lo + hi);
            if (ok(blend(start, target, mid))) hi = mid;
            else lo = mid;
        }
        return blend(start, target, hi);
    }

    static QMap<QString, QString> parseToml(const QByteArray &data) {
        QMap<QString, QString> values;
        static const QRegularExpression lineRe(QStringLiteral("^\\s*([A-Za-z0-9_]+)\\s*=\\s*(.+?)\\s*$"));
        static const QRegularExpression doubleQuotedRe(QStringLiteral("^\"([^\"]*)\"(?:\\s*(?:#.*)?)?$"));
        static const QRegularExpression singleQuotedRe(QStringLiteral("^'([^']*)'(?:\\s*(?:#.*)?)?$"));
        static const QRegularExpression bareHexRe(QStringLiteral("^(#[0-9A-Fa-f]{6})(?:\\s*(?:#.*)?)?$"));
        static const QRegularExpression bareWordRe(QStringLiteral("^([A-Za-z0-9_-]+)(?:\\s+#.*)?$"));

        for (QString line : QString::fromUtf8(data).split('\n')) {
            if (line.endsWith('\r')) line.chop(1);
            const QString trimmed = line.trimmed();
            if (trimmed.isEmpty() || trimmed.startsWith('#')) continue;
            const auto match = lineRe.match(trimmed);
            if (!match.hasMatch()) continue;
            const QString key = match.captured(1).toLower();
            const QString rhs = match.captured(2);
            QRegularExpressionMatch valMatch;
            if ((valMatch = doubleQuotedRe.match(rhs)).hasMatch()
                || (valMatch = singleQuotedRe.match(rhs)).hasMatch()
                || (valMatch = bareHexRe.match(rhs)).hasMatch()
                || (valMatch = bareWordRe.match(rhs)).hasMatch()) {
                values[key] = valMatch.captured(1).trimmed();
            }
        }
        return values;
    }

    static std::optional<QColor> parseHexColor(const QMap<QString, QString> &raw, const QString &key) {
        static const QRegularExpression hexRe(QStringLiteral("^#[0-9A-Fa-f]{6}$"));
        const auto it = raw.constFind(key);
        if (it == raw.constEnd() || !hexRe.match(it.value()).hasMatch()) return std::nullopt;
        const QColor c(it.value());
        return c.isValid() ? std::optional<QColor>(c) : std::nullopt;
    }

    void applyToml(const QByteArray &data) {
        const QMap<QString, QString> raw = parseToml(data);
        const auto rawBg = parseHexColor(raw, QStringLiteral("background"));
        const auto rawFg = parseHexColor(raw, QStringLiteral("foreground"));
        const QString rawMode = raw.value(QStringLiteral("mode")).toLower();

        QColor background;
        if (rawBg) {
            background = *rawBg;
        } else if (rawMode == QStringLiteral("light")) {
            background = QColor(QStringLiteral("#ffffff"));
        } else {
            background = QColor(QStringLiteral("#121212"));
        }

        const bool light = background.lightnessF() >= 0.5;
        m_isLight = light;

        const QColor foreground = rawFg
            ? *rawFg
            : (light ? QColor(QStringLiteral("#000000")) : QColor(QStringLiteral("#bebebe")));

        const auto rawDarkBg = parseHexColor(raw, QStringLiteral("dark_background"));
        const QColor panel = rawDarkBg
            ? *rawDarkBg
            : (light ? background.darker(106) : background.darker(125));

        const auto rawLighterBg = parseHexColor(raw, QStringLiteral("lighter_background"));
        const QColor surface = rawLighterBg
            ? *rawLighterBg
            : (light ? panel : blend(background, foreground, 0.08));

        const QColor button = light ? panel : surface;
        const QColor alternateBase = blend(background, foreground, 0.04);

        QColor border;
        const auto rawMuted = parseHexColor(raw, QStringLiteral("muted"));
        if (rawMuted && contrastRatio(*rawMuted, panel) >= 1.4) {
            border = *rawMuted;
        } else if (rawLighterBg && contrastRatio(*rawLighterBg, panel) >= 1.4) {
            border = *rawLighterBg;
        } else {
            border = blend(panel, foreground, light ? 0.35 : 0.25);
            if (contrastRatio(border, panel) < 1.4) {
                border = ensureContrast(border, foreground, panel, panel, 1.5);
            }
        }

        const auto rawAccent = parseHexColor(raw, QStringLiteral("accent"));
        const QColor accent = rawAccent
            ? *rawAccent
            : (light ? QColor(QStringLiteral("#0a246a")) : QColor(QStringLiteral("#e68e0d")));
        const QColor accentText = ensureContrast(accent, foreground, background, panel, 4.5);

        QColor selection;
        const auto rawSelection = parseHexColor(raw, QStringLiteral("selection"));
        const auto rawSelectionBg = parseHexColor(raw, QStringLiteral("selection_background"));
        if (rawSelection) {
            selection = *rawSelection;
        } else if (rawSelectionBg) {
            selection = *rawSelectionBg;
        } else {
            selection = blend(background, foreground, light ? 0.20 : 0.18);
        }
        selection = ensureSelectionContrast(selection, foreground, background, alternateBase, 1.35, 1.18);

        QColor selectionForeground;
        const auto rawSelectionFg = parseHexColor(raw, QStringLiteral("selection_foreground"));
        if (rawSelectionFg && contrastRatio(*rawSelectionFg, selection) >= 4.5) {
            selectionForeground = *rawSelectionFg;
        } else {
            selectionForeground = highestContrast(selection, {foreground, background, QColor(Qt::white), QColor(Qt::black)});
        }

        const auto rawDarkFg = parseHexColor(raw, QStringLiteral("dark_foreground"));
        QColor mutedForeground;
        if (rawDarkFg && contrastRatio(*rawDarkFg, background) >= 4.5 && contrastRatio(*rawDarkFg, panel) >= 4.5
            && contrastRatio(*rawDarkFg, foreground) >= 1.2) {
            mutedForeground = *rawDarkFg;
        } else {
            const QColor seed = (rawDarkFg && contrastRatio(*rawDarkFg, foreground) >= 1.2)
                ? *rawDarkFg
                : blend(foreground, panel, 0.45);
            mutedForeground = ensureContrast(seed, foreground, background, panel, 4.5);
        }

        QColor disabledForeground;
        if (rawDarkFg && contrastRatio(*rawDarkFg, background) >= 3.0 && contrastRatio(*rawDarkFg, panel) >= 3.0
            && contrastRatio(*rawDarkFg, foreground) >= 1.4) {
            disabledForeground = *rawDarkFg;
        } else {
            const QColor seed = (rawDarkFg && contrastRatio(*rawDarkFg, foreground) >= 1.2)
                ? *rawDarkFg
                : blend(foreground, panel, 0.58);
            disabledForeground = ensureContrast(seed, foreground, background, panel, 3.0);
        }

        const QColor lightRole = light ? background : blend(surface, foreground, 0.12);
        const QColor midlightRole = blend(panel, border, 0.45);
        const QColor darkRole = blend(border, foreground, 0.20);
        const QColor brightTextRole = highestContrast(darkRole, {foreground, background, QColor(Qt::white), QColor(Qt::black)});
        const QColor shadowRole(QStringLiteral("#000000"));

        m_colors = {
            {QStringLiteral("isLight"), light},
            {QStringLiteral("window"), panel.name()},
            {QStringLiteral("panel"), panel.name()},
            {QStringLiteral("background"), background.name()},
            {QStringLiteral("alternateBase"), alternateBase.name()},
            {QStringLiteral("surface"), surface.name()},
            {QStringLiteral("lighter_background"), surface.name()},
            {QStringLiteral("button"), button.name()},
            {QStringLiteral("border"), border.name()},
            {QStringLiteral("muted"), border.name()},
            {QStringLiteral("foreground"), foreground.name()},
            {QStringLiteral("mutedForeground"), mutedForeground.name()},
            {QStringLiteral("disabledForeground"), disabledForeground.name()},
            {QStringLiteral("light_foreground"), mutedForeground.name()},
            {QStringLiteral("selection"), selection.name()},
            {QStringLiteral("selectionForeground"), selectionForeground.name()},
            {QStringLiteral("accent"), accent.name()},
            {QStringLiteral("accentText"), accentText.name()},
            {QStringLiteral("light"), lightRole.name()},
            {QStringLiteral("midlight"), midlightRole.name()},
            {QStringLiteral("dark"), darkRole.name()},
            {QStringLiteral("brightText"), brightTextRole.name()},
            {QStringLiteral("shadow"), shadowRole.name()}
        };

        m_iconSource = QStringLiteral("image://themed/portalview?color=") + foreground.name().mid(1);
        emit changed();
    }

    bool m_initialized = false;
    bool m_isLight = false;
    QString m_path;
    QByteArray m_data;
    QVariantMap m_colors;
    QString m_iconSource;
};

class ThemedIconProvider : public QQuickImageProvider {
public:
    ThemedIconProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override {
        QString name = id;
        QColor tint(QStringLiteral("#bebebe"));
        const int queryPos = id.indexOf('?');
        if (queryPos >= 0) {
            name = id.left(queryPos);
            const QUrlQuery query(id.mid(queryPos + 1));
            QString colorParam = query.queryItemValue(QStringLiteral("color"), QUrl::FullyDecoded).trimmed();
            if (colorParam.size() == 6 && !colorParam.startsWith('#')) colorParam.prepend('#');
            const QColor parsed(colorParam);
            if (parsed.isValid()) tint = parsed;
        } else {
            const int slashPos = id.indexOf('/');
            if (slashPos >= 0) {
                name = id.left(slashPos);
                QString hex = id.mid(slashPos + 1).trimmed();
                if (hex.size() == 6 && !hex.startsWith('#')) hex.prepend('#');
                const QColor parsed(hex);
                if (parsed.isValid()) tint = parsed;
            }
        }
        const QString resource = (name == QStringLiteral("portalview") || name.isEmpty())
            ? QStringLiteral(":/icons/portalview.png")
            : QStringLiteral(":/icons/") + name + QStringLiteral(".png");
        QImage image = Theme::tintImage(resource, tint, requestedSize);
        if (size) *size = image.size();
        return image;
    }
};
