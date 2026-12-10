#include "Icons.h"
#include <QApplication>
#include <QPainter>
#include <QScreen>
#include <QSvgRenderer>
#include "Theme.h"

namespace {

qreal defaultDpr() {
    if (const QScreen* s = QApplication::primaryScreen())
        return s->devicePixelRatio();
    return 1.0;
}

QByteArray svgBody(Icons::Name name, bool filled) {
    using N = Icons::Name;
    switch (name) {
    case N::Calendar:
        if (filled) {
            return R"(<rect x="3" y="4.5" width="14" height="12.5" rx="2.5" fill="currentColor" opacity="0.18" stroke="currentColor" stroke-width="1.5"/>
                      <path d="M3 8.5h14M6.5 2.5v3M13.5 2.5v3" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/>)";
        }
        return R"(<rect x="3" y="4.5" width="14" height="12.5" rx="2.5" fill="none" stroke="currentColor" stroke-width="1.5"/>
                  <path d="M3 8.5h14M6.5 2.5v3M13.5 2.5v3" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/>)";
    case N::People:
        if (filled) {
            return R"(<circle cx="7.5" cy="6.5" r="2.75" fill="currentColor" opacity="0.22" stroke="currentColor" stroke-width="1.5"/>
                      <path d="M2.5 16c0-2.5 2.2-4.2 5-4.2s5 1.7 5 4.2" fill="currentColor" opacity="0.18" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/>
                      <circle cx="13.8" cy="7.2" r="2" fill="none" stroke="currentColor" stroke-width="1.5"/>
                      <path d="M13.8 11.8c2 .2 3.7 1.5 3.7 3.7" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/>)";
        }
        return R"(<circle cx="7.5" cy="6.5" r="2.75" fill="none" stroke="currentColor" stroke-width="1.5"/>
                  <path d="M2.5 16c0-2.5 2.2-4.2 5-4.2s5 1.7 5 4.2" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/>
                  <circle cx="13.8" cy="7.2" r="2" fill="none" stroke="currentColor" stroke-width="1.5"/>
                  <path d="M13.8 11.8c2 .2 3.7 1.5 3.7 3.7" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/>)";
    case N::Command:
        return R"(<rect x="2.5" y="3.5" width="15" height="13" rx="2.5" fill="none" stroke="currentColor" stroke-width="1.5"/>
                  <path d="M6 8l2.5 2L6 12M10.5 12H14" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round"/>)";
    case N::Save:
        return R"(<path d="M4 3.5h9.5L16.5 6.5V16a1.5 1.5 0 0 1-1.5 1.5H4A1.5 1.5 0 0 1 2.5 16V5A1.5 1.5 0 0 1 4 3.5Z" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linejoin="round"/>
                  <path d="M6 3.5v4.2h6.5V3.5M6 17.5v-5h8v5" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linejoin="round"/>)";
    case N::Moon:
        return R"(<path d="M15.8 12.2A6.2 6.2 0 0 1 7.8 4.2a6.2 6.2 0 1 0 8 8Z" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linejoin="round"/>)";
    case N::Contrast:
        return R"(<circle cx="10" cy="10" r="7" fill="none" stroke="currentColor" stroke-width="1.5"/>
                  <path d="M10 3a7 7 0 0 1 0 14V3Z" fill="currentColor"/>)";
    case N::ReduceMotion:
        return R"(<circle cx="10" cy="10" r="7" fill="none" stroke="currentColor" stroke-width="1.5" stroke-dasharray="2.5 2"/>
                  <circle cx="10" cy="10" r="2.5" fill="currentColor"/>)";
    case N::More:
        return R"(<circle cx="5" cy="10" r="1.4" fill="currentColor"/>
                  <circle cx="10" cy="10" r="1.4" fill="currentColor"/>
                  <circle cx="15" cy="10" r="1.4" fill="currentColor"/>)";
    case N::Plus:
        return R"(<path d="M10 4.2v11.6M4.2 10h11.6" stroke="currentColor" stroke-width="1.7" stroke-linecap="round"/>)";
    case N::Search:
        return R"(<circle cx="8.8" cy="8.8" r="5.3" fill="none" stroke="currentColor" stroke-width="1.5"/>
                  <path d="M12.8 12.8l3.7 3.7" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/>)";
    case N::Edit:
        return R"(<path d="M13.5 3.5l3 3-9.2 9.2-3.8.8.8-3.8 9.2-9.2Z" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linejoin="round"/>)";
    case N::Delete:
        return R"(<path d="M3.8 5.5h12.4M7.5 5.5V3.8h5v1.7M6 5.5l.7 10.5a1.2 1.2 0 0 0 1.2 1.1h4.2a1.2 1.2 0 0 0 1.2-1.1L14 5.5" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round"/>)";
    case N::Check:
        return R"(<path d="M4.2 10.3l3.8 3.8 7.8-8.2" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"/>)";
    case N::Clock:
        return R"(<circle cx="10" cy="10" r="7" fill="none" stroke="currentColor" stroke-width="1.5"/>
                  <path d="M10 6v4.2l2.8 1.8" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round"/>)";
    case N::Pin:
        return R"(<path d="M10 17.2s5-4.4 5-8.5a5 5 0 1 0-10 0c0 4.1 5 8.5 5 8.5Z" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linejoin="round"/>
                  <circle cx="10" cy="8.7" r="1.7" fill="none" stroke="currentColor" stroke-width="1.5"/>)";
    case N::Close:
        return R"(<path d="M5.2 5.2l9.6 9.6M14.8 5.2l-9.6 9.6" stroke="currentColor" stroke-width="1.6" stroke-linecap="round"/>)";
    case N::Alert:
        return R"(<path d="M10 3.2L2.8 16h14.4L10 3.2Z" fill="none" stroke="currentColor" stroke-width="1.5" stroke-linejoin="round"/>
                  <path d="M10 8v3.8" stroke="currentColor" stroke-width="1.6" stroke-linecap="round"/>
                  <circle cx="10" cy="14" r="0.9" fill="currentColor"/>)";
    }
    return {};
}

QByteArray illustrationSvg(Icons::Illustration kind, const QString& stroke,
                           const QString& accent, const QString& softFill) {
    using I = Icons::Illustration;
    QString inner;
    switch (kind) {
    case I::NoEvents:
        inner = QString(
            R"(<rect x="18" y="22" width="60" height="54" rx="8" fill="%3" stroke="%1" stroke-width="1.8"/>
               <path d="M18 36h60" stroke="%1" stroke-width="1.8"/>
               <path d="M33 15v12M63 15v12" stroke="%1" stroke-width="1.8" stroke-linecap="round"/>
               <circle cx="64" cy="64" r="14" fill="%2"/>
               <path d="M64 58v12M58 64h12" stroke="#ffffff" stroke-width="2" stroke-linecap="round"/>)")
            .arg(stroke, accent, softFill);
        break;
    case I::NoAttendees:
        inner = QString(
            R"(<circle cx="38" cy="36" r="10" fill="%3" stroke="%1" stroke-width="1.8"/>
               <path d="M22 68c0-9 7-15 16-15s16 6 16 15" fill="%3" stroke="%1" stroke-width="1.8" stroke-linecap="round"/>
               <circle cx="63" cy="40" r="8" fill="none" stroke="%2" stroke-width="1.8" stroke-dasharray="3 3"/>
               <path d="M54 68c2-6.5 7-10 13-10 6 0 11 3.5 13 10" fill="none" stroke="%2" stroke-width="1.8" stroke-linecap="round" stroke-dasharray="3 3"/>)")
            .arg(stroke, accent, softFill);
        break;
    case I::NoMatches:
        inner = QString(
            R"(<rect x="20" y="26" width="44" height="44" rx="7" fill="none" stroke="%1" stroke-width="1.6" stroke-dasharray="4 3"/>
               <circle cx="52" cy="50" r="16" fill="%3" stroke="%2" stroke-width="2"/>
               <path d="M64 62l13 13" stroke="%2" stroke-width="2.4" stroke-linecap="round"/>)")
            .arg(stroke, accent, softFill);
        break;
    case I::NoSelection:
        inner = QString(
            R"(<rect x="18" y="24" width="60" height="48" rx="8" fill="%3" stroke="%1" stroke-width="1.6"/>
               <path d="M29 38h24M29 48h36M29 58h20" stroke="%1" stroke-width="1.8" stroke-linecap="round"/>
               <circle cx="66" cy="38" r="5" fill="%2"/>)")
            .arg(stroke, accent, softFill);
        break;
    case I::Unavailable:
        inner = QString(
            R"(<path d="M48 20L18 72h60L48 20Z" fill="%3" stroke="%2" stroke-width="1.8" stroke-linejoin="round"/>
               <path d="M48 39v16" stroke="%2" stroke-width="2.2" stroke-linecap="round"/>
               <circle cx="48" cy="62" r="1.8" fill="%2"/>)")
            .arg(stroke, accent, softFill);
        break;
    }
    return QString(R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 96 96">%1</svg>)").arg(inner).toUtf8();
}

}  // namespace

namespace Icons {

QPixmap pixmap(Name name, int logicalSize, const QColor& color, bool filled, qreal dpr) {
    const qreal scale = dpr > 0.0 ? dpr : defaultDpr();
    const int px = qMax(1, qRound(logicalSize * scale));
    QPixmap pm(px, px);
    pm.setDevicePixelRatio(scale);
    pm.fill(Qt::transparent);

    QByteArray svg = QByteArrayLiteral("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 20 20\">") +
                     svgBody(name, filled) + QByteArrayLiteral("</svg>");
    svg.replace("currentColor", color.name(QColor::HexRgb).toLatin1());

    QSvgRenderer renderer(svg);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    renderer.render(&p, QRectF(0, 0, logicalSize, logicalSize));
    return pm;
}

QIcon icon(Name name, int logicalSize, const QColor& color, bool filled) {
    QIcon ic;
    ic.addPixmap(pixmap(name, logicalSize, color, filled, 1.0));
    ic.addPixmap(pixmap(name, logicalSize, color, filled, 2.0));
    return ic;
}

QIcon themeIcon(Name name, int logicalSize, const char* colorRole, bool filled) {
    return icon(name, logicalSize, Theme::color(colorRole), filled);
}

QPixmap illustration(Illustration kind, int logicalSize, qreal dpr) {
    if (Theme::highContrast()) {
        const Name fallback = kind == Illustration::NoEvents      ? Name::Calendar
                              : kind == Illustration::NoAttendees ? Name::People
                              : kind == Illustration::NoMatches   ? Name::Search
                              : kind == Illustration::Unavailable ? Name::Alert
                                                                  : Name::Calendar;
        return pixmap(fallback, 40, Theme::color("text"), false, dpr);
    }
    const qreal scale = dpr > 0.0 ? dpr : defaultDpr();
    const int px = qMax(1, qRound(logicalSize * scale));
    QPixmap pm(px, px);
    pm.setDevicePixelRatio(scale);
    pm.fill(Qt::transparent);

    const QString stroke = Theme::color("border-strong").name();
    const QString accent = (kind == Illustration::Unavailable) ? Theme::color("danger").name()
                                                               : Theme::color("accent").name();
    const QString softFill = (kind == Illustration::Unavailable) ? Theme::color("danger-bg").name()
                                                                 : Theme::color("accent-bg").name();
    const QByteArray svg = illustrationSvg(kind, stroke, accent, softFill);
    QSvgRenderer renderer(svg);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    renderer.render(&p, QRectF(0, 0, logicalSize, logicalSize));
    return pm;
}

}  // namespace Icons
