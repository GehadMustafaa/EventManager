#include "Motion.h"
#include <QAbstractAnimation>
#include <QHash>
#include <QPointF>
#include <QPointer>
#include <QPropertyAnimation>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {

bool g_reduceMotion = false;

struct AnimKey {
    QObject* target;
    QByteArray prop;
    bool operator==(const AnimKey& o) const { return target == o.target && prop == o.prop; }
};

size_t qHash(const AnimKey& k, size_t seed = 0) {
    return ::qHash(reinterpret_cast<quintptr>(k.target), seed) ^ ::qHash(k.prop, seed);
}

QHash<AnimKey, QPointer<QPropertyAnimation>> g_active;

}  // namespace

namespace Motion {

QEasingCurve decelerate() {
    QEasingCurve c(QEasingCurve::BezierSpline);
    c.addCubicBezierSegment(QPointF(0.0, 0.0), QPointF(0.0, 1.0), QPointF(1.0, 1.0));
    return c;
}

QEasingCurve accelerate() {
    QEasingCurve c(QEasingCurve::BezierSpline);
    c.addCubicBezierSegment(QPointF(1.0, 0.0), QPointF(1.0, 1.0), QPointF(1.0, 1.0));
    return c;
}

bool systemAnimationsEnabled() {
#ifdef Q_OS_WIN
    BOOL anim = TRUE;
    if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &anim, 0))
        return anim != FALSE;
#endif
    return true;
}

bool reduceMotion() { return g_reduceMotion; }

void setReduceMotion(bool reduce) { g_reduceMotion = reduce; }

bool enabled() { return !g_reduceMotion && systemAnimationsEnabled(); }

void animate(QObject* target, const QByteArray& property, const QVariant& to,
             int durationMs, const QEasingCurve& curve) {
    if (!target) return;
    const AnimKey key{target, property};
    if (auto existing = g_active.value(key)) {
        existing->stop();
        existing->deleteLater();
        g_active.remove(key);
    }

    if (!enabled() || durationMs <= 0) {
        target->setProperty(property.constData(), to);
        return;
    }

    auto* anim = new QPropertyAnimation(target, property, target);
    anim->setStartValue(target->property(property.constData()));
    anim->setEndValue(to);
    anim->setDuration(durationMs);
    anim->setEasingCurve(curve);
    QObject::connect(anim, &QAbstractAnimation::finished, target, [key, anim] {
        if (g_active.value(key) == anim)
            g_active.remove(key);
    });
    g_active.insert(key, anim);
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

}  // namespace Motion
