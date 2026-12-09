#include "ui/modern_controls.h"
#include "ui/icons.h"

#include <QButtonGroup>
#include <QEasingCurve>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QToolButton>
#include <QWheelEvent>

namespace qclip {

// ===================== ToggleSwitch =====================

ToggleSwitch::ToggleSwitch(QWidget *parent)
    : QAbstractButton(parent)
{
    setCheckable(true);
    setFocusPolicy(Qt::NoFocus);
    setCursor(Qt::PointingHandCursor);
    setFixedSize(42, 24);

    m_anim = new QPropertyAnimation(this, "knobPos", this);
    m_anim->setDuration(150);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
}

void ToggleSwitch::setPaletteColors(const ThemePalette &palette)
{
    m_accent = palette.accent;
    m_trackOff = palette.dark ? QColor("#334155") : QColor("#CBD5E1");
    m_thumb = QColor("#FFFFFF");
    update();
}

void ToggleSwitch::setKnobPos(qreal pos)
{
    m_knobPos = pos;
    update();
}

void ToggleSwitch::animateTo(qreal target)
{
    m_anim->stop();
    m_anim->setStartValue(m_knobPos);
    m_anim->setEndValue(target);
    m_anim->start();
}

void ToggleSwitch::checkStateSet()
{
    QAbstractButton::checkStateSet();
    m_knobPos = isChecked() ? 1.0 : 0.0;
    update();
}

void ToggleSwitch::nextCheckState()
{
    QAbstractButton::nextCheckState();
    animateTo(isChecked() ? 1.0 : 0.0);
}

void ToggleSwitch::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal w = width();
    const qreal h = height();
    const qreal r = h / 2.0;

    // Blend track color smoothly
    QColor track;
    if (!isEnabled()) {
        track = m_trackOff;
        track.setAlpha(110);
    } else {
        track.setRedF(m_trackOff.redF() + (m_accent.redF() - m_trackOff.redF()) * m_knobPos);
        track.setGreenF(m_trackOff.greenF() + (m_accent.greenF() - m_trackOff.greenF()) * m_knobPos);
        track.setBlueF(m_trackOff.blueF() + (m_accent.blueF() - m_trackOff.blueF()) * m_knobPos);
    }

    p.setPen(Qt::NoPen);
    p.setBrush(track);
    p.drawRoundedRect(QRectF(0, 0, w, h), r, r);

    const qreal margin = 3.0;
    const qreal d = h - margin * 2.0;
    const qreal x = margin + (w - d - margin * 2.0) * m_knobPos;

    // Subtle thumb shadow
    p.setBrush(QColor(0, 0, 0, 35));
    p.drawEllipse(QRectF(x, margin + 1.0, d, d));

    p.setBrush(isEnabled() ? m_thumb : QColor(255, 255, 255, 170));
    p.drawEllipse(QRectF(x, margin, d, d));
}

// ===================== NumberStepper =====================

NumberStepper::NumberStepper(int minVal, int maxVal, int step, const QString &suffix, QWidget *parent)
    : QWidget(parent)
    , m_min(minVal)
    , m_max(maxVal)
    , m_step(qMax(1, step))
    , m_value(minVal)
    , m_suffix(suffix)
{
    setObjectName("numberStepper");
    setFixedHeight(34);
    setMinimumWidth(148);

    auto *lay = new QHBoxLayout(this);
    lay->setContentsMargins(3, 3, 3, 3);
    lay->setSpacing(4);

    m_minusBtn = new QToolButton(this);
    m_minusBtn->setObjectName("stepperBtn");
    m_minusBtn->setFocusPolicy(Qt::NoFocus);
    m_minusBtn->setFixedSize(28, 28);
    m_minusBtn->setCursor(Qt::PointingHandCursor);
    m_minusBtn->setAutoRepeat(true);
    m_minusBtn->setAutoRepeatDelay(300);
    m_minusBtn->setAutoRepeatInterval(70);
    connect(m_minusBtn, &QToolButton::clicked, this, [this]() {
        setValue(m_value - m_step);
    });

    m_valueLabel = new QLabel(this);
    m_valueLabel->setObjectName("stepperValue");
    m_valueLabel->setAlignment(Qt::AlignCenter);
    m_valueLabel->setMinimumWidth(72);

    m_plusBtn = new QToolButton(this);
    m_plusBtn->setObjectName("stepperBtn");
    m_plusBtn->setFocusPolicy(Qt::NoFocus);
    m_plusBtn->setFixedSize(28, 28);
    m_plusBtn->setCursor(Qt::PointingHandCursor);
    m_plusBtn->setAutoRepeat(true);
    m_plusBtn->setAutoRepeatDelay(300);
    m_plusBtn->setAutoRepeatInterval(70);
    connect(m_plusBtn, &QToolButton::clicked, this, [this]() {
        setValue(m_value + m_step);
    });

    lay->addWidget(m_minusBtn);
    lay->addWidget(m_valueLabel, 1);
    lay->addWidget(m_plusBtn);

    updateDisplay();
}

void NumberStepper::setValue(int val)
{
    const int clamped = qBound(m_min, val, m_max);
    if (m_value != clamped) {
        m_value = clamped;
        updateDisplay();
        emit valueChanged(m_value);
    } else {
        updateDisplay();
    }
}

void NumberStepper::updateDisplay()
{
    m_valueLabel->setText(m_suffix.isEmpty() ? QString::number(m_value)
                                             : QString("%1 %2").arg(m_value).arg(m_suffix));
    m_minusBtn->setEnabled(m_value > m_min);
    m_plusBtn->setEnabled(m_value < m_max);
}

void NumberStepper::wheelEvent(QWheelEvent *e)
{
    const int delta = e->angleDelta().y();
    if (delta > 0) setValue(m_value + m_step);
    else if (delta < 0) setValue(m_value - m_step);
    e->accept();
}

void NumberStepper::setPaletteColors(const ThemePalette &p)
{
    m_minusBtn->setIcon(makeVectorIcon(VectorIcon::Minus, 14, p.textPrimary, 1.8));
    m_minusBtn->setIconSize(QSize(14, 14));
    m_plusBtn->setIcon(makeVectorIcon(VectorIcon::Plus, 14, p.textPrimary, 1.8));
    m_plusBtn->setIconSize(QSize(14, 14));

    setStyleSheet(QString(R"(
        QWidget#numberStepper {
            background-color: %1;
            border: 1px solid %2;
            border-radius: 8px;
        }
        QToolButton#stepperBtn {
            background-color: %3;
            border: none;
            border-radius: 6px;
        }
        QToolButton#stepperBtn:hover {
            background-color: %4;
        }
        QToolButton#stepperBtn:disabled {
            opacity: 0.4;
        }
        QLabel#stepperValue {
            color: %5;
            font-size: 13px;
            font-weight: 600;
            background: transparent;
        }
    )")
        .arg(p.surfaceBg.name(),
             p.windowBorder.name(),
             p.cardBg.name(),
             p.cardHoverBg.name(),
             p.textPrimary.name()));
}

// ===================== SegmentedControl =====================

SegmentedControl::SegmentedControl(QWidget *parent)
    : QWidget(parent)
{
    setObjectName("segmentedRoot");
    setFixedHeight(34);
    m_group = new QButtonGroup(this);
    m_group->setExclusive(true);

    auto *lay = new QHBoxLayout(this);
    lay->setContentsMargins(3, 3, 3, 3);
    lay->setSpacing(3);
}

void SegmentedControl::setOptions(const QList<QPair<QString, int>> &options)
{
    m_options = options;
    auto *lay = static_cast<QHBoxLayout *>(layout());
    while (QLayoutItem *child = lay->takeAt(0)) {
        if (child->widget()) child->widget()->deleteLater();
        delete child;
    }

    for (int i = 0; i < options.size(); ++i) {
        auto *btn = new QPushButton(options.at(i).first, this);
        btn->setObjectName("segBtn");
        btn->setCheckable(true);
        btn->setFocusPolicy(Qt::NoFocus);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFixedHeight(28);
        btn->setProperty("segData", options.at(i).second);
        m_group->addButton(btn, i);
        lay->addWidget(btn, 1);
        connect(btn, &QPushButton::clicked, this, [this, data = options.at(i).second]() {
            emit currentDataChanged(data);
        });
    }
}

void SegmentedControl::setCurrentData(int data)
{
    for (QAbstractButton *b : m_group->buttons()) {
        if (b->property("segData").toInt() == data) {
            b->setChecked(true);
            break;
        }
    }
}

int SegmentedControl::currentData() const
{
    if (QAbstractButton *b = m_group->checkedButton()) {
        return b->property("segData").toInt();
    }
    return m_options.isEmpty() ? 0 : m_options.first().second;
}

void SegmentedControl::setPaletteColors(const ThemePalette &p)
{
    const QString accentText = p.dark && p.accent.lightness() > 165 ? "#0B1220" : "#FFFFFF";
    setStyleSheet(QString(R"(
        QWidget#segmentedRoot {
            background-color: %1;
            border: 1px solid %2;
            border-radius: 9px;
        }
        QPushButton#segBtn {
            background: transparent;
            color: %3;
            border: none;
            outline: none;
            border-radius: 6px;
            padding: 0px 10px;
            font-size: 12px;
            font-weight: 500;
        }
        QPushButton#segBtn:hover {
            color: %4;
        }
        QPushButton#segBtn:checked {
            background-color: %5;
            color: %6;
            font-weight: 700;
        }
    )")
        .arg(p.surfaceBg.name(),
             p.windowBorder.name(),
             p.textSecondary.name(),
             p.textPrimary.name(),
             p.accent.name(),
             accentText));
}

} // namespace qclip
