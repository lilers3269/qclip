#pragma once

#include "ui/theme.h"

#include <QAbstractButton>
#include <QList>
#include <QPair>
#include <QWidget>

class QButtonGroup;
class QLabel;
class QPropertyAnimation;
class QToolButton;

namespace qclip {

// macOS / iOS-style smooth animated toggle switch
class ToggleSwitch : public QAbstractButton {
    Q_OBJECT
    Q_PROPERTY(qreal knobPos READ knobPos WRITE setKnobPos)
public:
    explicit ToggleSwitch(QWidget *parent = nullptr);

    void setPaletteColors(const ThemePalette &palette);
    qreal knobPos() const { return m_knobPos; }
    void setKnobPos(qreal pos);

    QSize sizeHint() const override { return QSize(42, 24); }

protected:
    void paintEvent(QPaintEvent *e) override;
    void checkStateSet() override;
    void nextCheckState() override;

private:
    void animateTo(qreal target);

    qreal m_knobPos = 0.0;
    QPropertyAnimation *m_anim = nullptr;
    QColor m_accent = QColor("#38BDF8");
    QColor m_trackOff = QColor("#475569");
    QColor m_thumb = QColor("#FFFFFF");
};

// Sleek [ - | 500 条 | + ] stepper completely immune to UOS DTK QSpinBox glitches
class NumberStepper : public QWidget {
    Q_OBJECT
public:
    NumberStepper(int minVal, int maxVal, int step, const QString &suffix, QWidget *parent = nullptr);

    int value() const { return m_value; }
    void setValue(int val);
    void setPaletteColors(const ThemePalette &palette);

signals:
    void valueChanged(int value);

protected:
    void wheelEvent(QWheelEvent *e) override;

private:
    void updateDisplay();

    int m_min;
    int m_max;
    int m_step;
    int m_value;
    QString m_suffix;
    QToolButton *m_minusBtn = nullptr;
    QToolButton *m_plusBtn = nullptr;
    QLabel *m_valueLabel = nullptr;
};

// Modern macOS / Linear segmented pill selector
class SegmentedControl : public QWidget {
    Q_OBJECT
public:
    explicit SegmentedControl(QWidget *parent = nullptr);

    void setOptions(const QList<QPair<QString, int>> &options);
    void setCurrentData(int data);
    int currentData() const;
    void setPaletteColors(const ThemePalette &palette);

signals:
    void currentDataChanged(int data);

private:
    QButtonGroup *m_group = nullptr;
    QList<QPair<QString, int>> m_options;
};

} // namespace qclip
