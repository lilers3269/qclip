#include "ui/preview_popup.h"
#include "core/database.h"

#include <QColor>
#include <QDateTime>
#include <QEasingCurve>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QPropertyAnimation>
#include <QScreen>
#include <QScrollArea>
#include <QVBoxLayout>

namespace qclip {

PreviewPopup::PreviewPopup(Database *db, QWidget *parent)
    : QWidget(parent)
    , m_db(db)
    , m_palette(getThemePalette(QStringLiteral("dusk_blue")))
{
    setWindowFlags(Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAttribute(Qt::WA_ShowWithoutActivating, true);
    setFocusPolicy(Qt::NoFocus);
    setFixedWidth(400);
    setMaximumHeight(460);

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);

    m_root = new QWidget(this);
    m_root->setObjectName("previewRoot");
    outer->addWidget(m_root);

    auto *lay = new QVBoxLayout(m_root);
    lay->setContentsMargins(14, 12, 14, 10);
    lay->setSpacing(8);

    // Header row
    auto *hdr = new QHBoxLayout();
    hdr->setSpacing(8);
    m_headerBadge = new QLabel(m_root);
    m_headerBadge->setObjectName("previewBadge");
    hdr->addWidget(m_headerBadge);
    hdr->addStretch();
    m_metaRight = new QLabel(m_root);
    m_metaRight->setObjectName("previewMeta");
    hdr->addWidget(m_metaRight);
    lay->addLayout(hdr);

    // Optional note & tags
    m_noteLabel = new QLabel(m_root);
    m_noteLabel->setObjectName("previewNote");
    m_noteLabel->setWordWrap(true);
    m_noteLabel->hide();
    lay->addWidget(m_noteLabel);

    m_tagsLabel = new QLabel(m_root);
    m_tagsLabel->setObjectName("previewTags");
    m_tagsLabel->setWordWrap(true);
    m_tagsLabel->setTextFormat(Qt::RichText);
    m_tagsLabel->hide();
    lay->addWidget(m_tagsLabel);

    // Color preview box
    m_colorBox = new QLabel(m_root);
    m_colorBox->setFixedHeight(64);
    m_colorBox->setAlignment(Qt::AlignCenter);
    m_colorBox->hide();
    lay->addWidget(m_colorBox);

    // Image preview
    m_imageLabel = new QLabel(m_root);
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->hide();
    lay->addWidget(m_imageLabel);

    // Text scroll area
    m_scrollArea = new QScrollArea(m_root);
    m_scrollArea->setObjectName("previewScroll");
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setMaximumHeight(290);

    m_textLabel = new QLabel(m_scrollArea);
    m_textLabel->setObjectName("previewText");
    m_textLabel->setWordWrap(true);
    m_textLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_textLabel->setTextFormat(Qt::PlainText);
    m_scrollArea->setWidget(m_textLabel);
    lay->addWidget(m_scrollArea, 1);

    // Footer metadata
    m_footerLabel = new QLabel(m_root);
    m_footerLabel->setObjectName("previewFooter");
    lay->addWidget(m_footerLabel);

    m_fadeAnim = new QPropertyAnimation(this, "windowOpacity", this);
    m_fadeAnim->setEasingCurve(QEasingCurve::OutCubic);

    setPalette(m_palette);
}

QString PreviewPopup::formatSize(qint64 bytes)
{
    if (bytes < 1024) return QString("%1 B").arg(bytes);
    if (bytes < 1024 * 1024) return QString("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    return QString("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
}

void PreviewPopup::setPalette(const ThemePalette &p)
{
    m_palette = p;
    const QString accentText = p.dark && p.accent.lightness() > 165 ? "#0B1220" : "#FFFFFF";
    setStyleSheet(QString(R"(
        QWidget#previewRoot {
            background-color: %1;
            border: 1.5px solid %2;
            border-radius: 12px;
        }
        QLabel#previewBadge {
            background-color: %6;
            color: %7;
            border-radius: 6px;
            padding: 2px 8px;
            font-size: 11px;
            font-weight: 700;
        }
        QLabel#previewMeta, QLabel#previewFooter {
            color: %5;
            font-size: 11px;
        }
        QLabel#previewNote {
            color: %8;
            font-size: 12px;
            font-weight: 600;
        }
        QScrollArea#previewScroll {
            background: transparent;
        }
        QLabel#previewText {
            color: %3;
            background-color: %4;
            border-radius: 8px;
            padding: 8px 10px;
            font-size: 12px;
        }
    )")
        .arg(p.windowBg.name())      // %1
        .arg(p.accent.name())        // %2
        .arg(p.textPrimary.name())   // %3
        .arg(p.cardBg.name())        // %4
        .arg(p.textSecondary.name()) // %5
        .arg(p.accent.name())        // %6
        .arg(accentText)             // %7
        .arg(p.noteColor.name()));   // %8
}

void PreviewPopup::showForItem(const ClipItem &item,
                               const QRect &anchorWindowRect,
                               const QPoint &anchorGlobalPos,
                               bool animated)
{
    QString typeStr;
    switch (item.type) {
    case ClipType::Image: typeStr = QStringLiteral("图片预览"); break;
    case ClipType::Files: typeStr = QStringLiteral("文件列表"); break;
    case ClipType::Color: typeStr = QStringLiteral("颜色值"); break;
    case ClipType::Link:  typeStr = QStringLiteral("网页链接"); break;
    default:              typeStr = item.html.isEmpty() ? QStringLiteral("纯文本") : QStringLiteral("富文本"); break;
    }
    m_headerBadge->setText(typeStr);

    const QString dtStr = QDateTime::fromMSecsSinceEpoch(item.updatedAt).toString("yyyy-MM-dd HH:mm:ss");
    m_metaRight->setText(dtStr);

    if (!item.note.isEmpty()) {
        m_noteLabel->setText(QStringLiteral("备注：%1").arg(item.note));
        m_noteLabel->show();
    } else {
        m_noteLabel->hide();
    }

    const QStringList tags = item.tagList();
    if (!tags.isEmpty()) {
        QString html;
        for (const QString &t : tags) {
            const auto colors = tagColors(t, m_palette.dark);
            html += QString("<span style='background:%1;color:%2;padding:2px 6px;border-radius:4px;font-size:11px;'>#%3</span> ")
                .arg(colors.first.name(), colors.second.name(), t.toHtmlEscaped());
        }
        m_tagsLabel->setText(html);
        m_tagsLabel->show();
    } else {
        m_tagsLabel->hide();
    }

    m_colorBox->hide();
    m_imageLabel->hide();
    m_scrollArea->hide();

    QString footer;
    if (item.type == ClipType::Image) {
        QPixmap pm(m_db->imageFullPath(item.imagePath));
        if (!pm.isNull()) {
            m_imageLabel->setPixmap(pm.scaled(QSize(368, 280), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        } else {
            m_imageLabel->setText(QStringLiteral("(图片文件不存在)"));
        }
        m_imageLabel->show();
        footer = QStringLiteral("分辨率 %1 × %2  ·  大小 %3  ·  使用 %4 次")
            .arg(item.imageWidth).arg(item.imageHeight).arg(formatSize(item.byteSize)).arg(item.copyCount);
    } else if (item.type == ClipType::Color) {
        const QColor c(item.text.trimmed());
        const QString hex = item.text.trimmed().toUpper();
        const QString fg = (c.isValid() && c.lightness() > 145) ? "#111827" : "#FFFFFF";
        m_colorBox->setStyleSheet(QString(
            "background-color: %1; color: %2; border-radius: 9px; font-size: 16px; font-weight: 700;")
            .arg(c.isValid() ? c.name() : m_palette.accent.name(), fg));
        m_colorBox->setText(hex);
        m_colorBox->show();

        QString colorDetails = QString("HEX: %1").arg(hex);
        if (c.isValid()) {
            colorDetails += QString("\nRGB: rgb(%1, %2, %3)\nHSL: hsl(%4, %5%, %6%)")
                .arg(c.red()).arg(c.green()).arg(c.blue())
                .arg(qMax(0, c.hslHue()))
                .arg(qRound(c.hslSaturationF() * 100))
                .arg(qRound(c.lightnessF() * 100));
        }
        m_textLabel->setText(colorDetails);
        m_scrollArea->show();
        footer = QStringLiteral("颜色值  ·  使用 %1 次").arg(item.copyCount);
    } else if (item.type == ClipType::Files) {
        const QStringList paths = item.text.split('\n', QString::SkipEmptyParts);
        QStringList lines;
        for (int i = 0; i < paths.size() && i < 20; ++i) {
            const bool exists = QFileInfo::exists(paths.at(i));
            lines.append(QString("%1. %2%3")
                .arg(i + 1)
                .arg(paths.at(i))
                .arg(exists ? QString() : QStringLiteral(" [已移动/删除]")));
        }
        if (paths.size() > 20) {
            lines.append(QStringLiteral("... 其余 %1 个文件").arg(paths.size() - 20));
        }
        m_textLabel->setText(lines.join('\n'));
        m_scrollArea->show();
        footer = QStringLiteral("共 %1 个文件  ·  使用 %2 次").arg(paths.size()).arg(item.copyCount);
    } else {
        QString body = item.text;
        const int lineCount = body.count('\n') + 1;
        if (body.size() > 3500) {
            body = body.left(3500) + QStringLiteral("\n\n...（完整内容共 %1 字符，按 Ctrl+I 打开详情查看）").arg(item.text.size());
        }
        m_textLabel->setText(body);
        m_scrollArea->show();

        footer = QStringLiteral("%1 字符 · %2 行 · %3 · 使用 %4 次")
            .arg(item.text.size()).arg(lineCount).arg(formatSize(item.byteSize)).arg(item.copyCount);
        if (!item.html.isEmpty()) {
            footer += QStringLiteral(" · 含 HTML");
        }
    }

    if (!item.sourceApp.isEmpty()) {
        footer += QStringLiteral(" · 来源 %1").arg(item.sourceApp);
    }
    m_footerLabel->setText(footer);

    adjustSize();
    const QSize sz = sizeHint().boundedTo(QSize(400, 460));
    resize(sz);

    // Position next to anchor window (prefer left or right side where there is space)
    QScreen *screen = QGuiApplication::screenAt(anchorGlobalPos);
    if (!screen) screen = QGuiApplication::primaryScreen();
    if (screen) {
        const QRect avail = screen->availableGeometry();
        int x = anchorWindowRect.right() + 10;
        if (x + width() > avail.right() - 8) {
            x = anchorWindowRect.left() - width() - 10;
        }
        x = qBound(avail.left() + 8, x, qMax(avail.left() + 8, avail.right() - width() - 8));
        int y = anchorGlobalPos.y() - 40;
        y = qBound(avail.top() + 8, y, qMax(avail.top() + 8, avail.bottom() - height() - 8));
        move(x, y);
    }

    m_fadeAnim->stop();
    if (animated && !isVisible()) {
        setWindowOpacity(0.0);
        show();
        m_fadeAnim->setDuration(140);
        m_fadeAnim->setStartValue(0.0);
        m_fadeAnim->setEndValue(0.98);
        m_fadeAnim->start();
    } else {
        setWindowOpacity(0.98);
        show();
    }
}

void PreviewPopup::hidePreview()
{
    m_fadeAnim->stop();
    hide();
}

} // namespace qclip
