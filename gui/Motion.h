#pragma once
#include <QEasingCurve>
#include <QVariant>

class QObject;

namespace Motion {

// Windows 11 duration tokens (ms).
constexpr int kFastEr = 83;
constexpr int kFast = 167;
constexpr int kNormal = 250;
constexpr int kEntrance = 333;

QEasingCurve decelerate();
QEasingCurve accelerate();

bool systemAnimationsEnabled();
bool reduceMotion();
void setReduceMotion(bool reduce);
bool enabled();

// Interruptible property animation; retargets from current value if already running,
// or snaps immediately when Motion::enabled() is false.
void animate(QObject* target, const QByteArray& property, const QVariant& to,
             int durationMs = kFast, const QEasingCurve& curve = decelerate());

}  // namespace Motion
