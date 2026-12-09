#include "ui/clip_detail_dialog.h"
#include "core/clipboard_manager.h"
#include "core/database.h"

#include <QCheckBox>
#include <QColor>
#include <QDateTime>
#include <QDesktopServices>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QTabWidget>
#include <QUrl>
#include <QVBoxLayout>

namespace qclip {

ClipDetailDialog::ClipDetailDialog(const ClipItem &item,
                                   Database *db,
                                   ClipboardManager *clipboard,
                                   const ThemePalette &palette,
                                   QWidget *parent)
    : QDialog(parent)
    , m_item(item)
    , m_db(db)
    , m_clipboard(clipboard)
    , m_palette(palette)
{
    setWindowTitle(QStringLiteral("条目详情与编辑 - QClip"));
    resize(600, 560);
    setStyleSheet(buildDialogStyleSheet(palette));

    auto *mainLay = new QVBoxLayout(this);
    mainLay->setContentsMargins(16, 16, 16, 14);
    mainLay->setSpacing(12);

    // Top metadata card
    auto *metaCard = new QFrame(this);
    metaCard->setObjectName("cardFrame");
    auto *metaLay = new QVBoxLayout(metaCard);
    metaLay->setContentsMargins(12, 10, 12, 10);
    metaLay->setSpacing(6);

    auto *topRow = new QHBoxLayout();
    QString typeName;
    switch (m_item.type) {
    case ClipType::Image: typeName = QStringLiteral("图片"); break;
    case ClipType::Files: typeName = QStringLiteral("文件列表"); break;
    case ClipType::Color: typeName = QStringLiteral("颜色值"); break;
    case ClipType::Link:  typeName = QStringLiteral("网页链接"); break;
    default:              typeName = m_item.html.isEmpty() ? QStringLiteral("纯文本") : QStringLiteral("富文本 (含 HTML)"); break;
    }

    auto *typeTitle = new QLabel(QStringLiteral("类型：%1").arg(typeName), metaCard);
    typeTitle->setObjectName("sectionTitle");
    topRow->addWidget(typeTitle);
    topRow->addStretch();

    m_pinCheck = new QCheckBox(QStringLiteral("置顶"), metaCard);
    m_pinCheck->setChecked(m_item.pinned);
    topRow->addWidget(m_pinCheck);

    m_favCheck = new QCheckBox(QStringLiteral("收藏"), metaCard);
    m_favCheck->setChecked(m_item.favorite);
    topRow->addWidget(m_favCheck);
    metaLay->addLayout(topRow);

    const QString created = QDateTime::fromMSecsSinceEpoch(m_item.createdAt).toString("yyyy-MM-dd HH:mm:ss");
    const QString updated = QDateTime::fromMSecsSinceEpoch(m_item.updatedAt).toString("yyyy-MM-dd HH:mm:ss");
    QString statsLine = QStringLiteral("大小：%1  ·  使用次数：%2 次  ·  首次捕获：%3  ·  最近使用：%4")
        .arg(formatSize(m_item.byteSize))
        .arg(m_item.copyCount)
        .arg(created, updated);

    if (m_item.type == ClipType::Image) {
        statsLine = QStringLiteral("分辨率：%1 × %2  ·  ").arg(m_item.imageWidth).arg(m_item.imageHeight) + statsLine;
    } else if (m_item.type != ClipType::Files) {
        const int lines = m_item.text.count('\n') + 1;
        statsLine = QStringLiteral("字符数：%1  ·  行数：%2  ·  ").arg(m_item.text.size()).arg(lines) + statsLine;
    } else {
        const int files = m_item.text.split('\n', QString::SkipEmptyParts).size();
        statsLine = QStringLiteral("文件数：%1  ·  ").arg(files) + statsLine;
    }
    if (!m_item.sourceApp.isEmpty()) {
        statsLine += QStringLiteral("  ·  来源：%1").arg(m_item.sourceApp);
    }

    auto *statsLabel = new QLabel(statsLine, metaCard);
    statsLabel->setObjectName("mutedLabel");
    statsLabel->setWordWrap(true);
    metaLay->addWidget(statsLabel);
    mainLay->addWidget(metaCard);

    // Content section by type
    if (m_item.type == ClipType::Image) {
        auto *scroll = new QScrollArea(this);
        scroll->setWidgetResizable(true);
        auto *imgLabel = new QLabel(scroll);
        imgLabel->setAlignment(Qt::AlignCenter);
        QPixmap pm(m_db->imageFullPath(m_item.imagePath));
        if (!pm.isNull()) {
            imgLabel->setPixmap(pm.scaled(QSize(540, 260), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        } else {
            imgLabel->setText(QStringLiteral("无法加载原图：%1").arg(m_item.imagePath));
        }
        scroll->setWidget(imgLabel);
        mainLay->addWidget(scroll, 1);
    } else {
        if (m_item.type == ClipType::Color) {
            const QColor c(m_item.text.trimmed());
            auto *colorCard = new QFrame(this);
            auto *cLay = new QHBoxLayout(colorCard);
            cLay->setContentsMargins(0, 0, 0, 0);
            cLay->setSpacing(12);

            auto *swatch = new QLabel(colorCard);
            swatch->setFixedSize(64, 44);
            swatch->setStyleSheet(QString("background-color:%1;border-radius:8px;border:1px solid %2;")
                .arg(c.isValid() ? c.name() : palette.accent.name(), palette.windowBorder.name()));
            cLay->addWidget(swatch);

            QString info = QString("HEX: %1").arg(m_item.text.trimmed().toUpper());
            if (c.isValid()) {
                info += QString("    RGB(%1, %2, %3)    HSL(%4, %5%, %6%)")
                    .arg(c.red()).arg(c.green()).arg(c.blue())
                    .arg(qMax(0, c.hslHue()))
                    .arg(qRound(c.hslSaturationF() * 100))
                    .arg(qRound(c.lightnessF() * 100));
            }
            auto *cInfo = new QLabel(info, colorCard);
            cInfo->setTextInteractionFlags(Qt::TextSelectableByMouse);
            cLay->addWidget(cInfo, 1);
            mainLay->addWidget(colorCard);
        }

        if (!m_item.html.isEmpty()) {
            auto *tabs = new QTabWidget(this);
            m_textEditor = new QPlainTextEdit(tabs);
            m_textEditor->setPlainText(m_item.text);
            tabs->addTab(m_textEditor, QStringLiteral("纯文本（可编辑）"));

            auto *htmlViewer = new QPlainTextEdit(tabs);
            htmlViewer->setReadOnly(true);
            htmlViewer->setPlainText(m_item.html);
            tabs->addTab(htmlViewer, QStringLiteral("HTML 源码（只读）"));
            mainLay->addWidget(tabs, 1);
        } else {
            m_textEditor = new QPlainTextEdit(this);
            m_textEditor->setPlainText(m_item.text);
            if (m_item.type == ClipType::Files) {
                m_textEditor->setReadOnly(true);
            }
            mainLay->addWidget(m_textEditor, 1);
        }
    }

    // Note & Tags card (QcClip style)
    auto *orgCard = new QFrame(this);
    orgCard->setObjectName("cardFrame");
    auto *orgLay = new QVBoxLayout(orgCard);
    orgLay->setContentsMargins(12, 10, 12, 10);
    orgLay->setSpacing(8);

    auto *noteRow = new QHBoxLayout();
    auto *noteLbl = new QLabel(QStringLiteral("备注："), orgCard);
    noteLbl->setFixedWidth(48);
    m_noteEdit = new QLineEdit(m_item.note, orgCard);
    m_noteEdit->setPlaceholderText(QStringLiteral("添加备注（仅用于标识和搜索，不会加入复制正文）"));
    noteRow->addWidget(noteLbl);
    noteRow->addWidget(m_noteEdit, 1);
    orgLay->addLayout(noteRow);

    auto *tagRow = new QHBoxLayout();
    auto *tagLbl = new QLabel(QStringLiteral("标签："), orgCard);
    tagLbl->setFixedWidth(48);
    m_tagsEdit = new QLineEdit(m_item.tags, orgCard);
    m_tagsEdit->setPlaceholderText(QStringLiteral("多个标签用逗号分隔，例如：常用,代码,配置"));
    tagRow->addWidget(tagLbl);
    tagRow->addWidget(m_tagsEdit, 1);
    orgLay->addLayout(tagRow);

    // Quick existing tag chips
    const QStringList existingTags = m_db->allTags();
    if (!existingTags.isEmpty()) {
        auto *chipsRow = new QHBoxLayout();
        chipsRow->setSpacing(6);
        auto *quickLbl = new QLabel(QStringLiteral("快选："), orgCard);
        quickLbl->setObjectName("mutedLabel");
        chipsRow->addWidget(quickLbl);
        const int maxChips = qMin(existingTags.size(), 8);
        for (int i = 0; i < maxChips; ++i) {
            const QString tag = existingTags.at(i);
            const auto colors = tagColors(tag, palette.dark);
            auto *chip = new QPushButton("#" + tag, orgCard);
            chip->setStyleSheet(QString(
                "QPushButton { background:%1; color:%2; border:none; border-radius:9px; padding:2px 8px; font-size:11px; }"
                "QPushButton:hover { border: 1px solid %2; }")
                .arg(colors.first.name(), colors.second.name()));
            connect(chip, &QPushButton::clicked, this, [this, tag]() {
                QStringList cur = m_tagsEdit->text().split(',', QString::SkipEmptyParts);
                for (QString &s : cur) s = s.trimmed();
                if (!cur.contains(tag)) {
                    cur.append(tag);
                    m_tagsEdit->setText(cur.join(','));
                }
            });
            chipsRow->addWidget(chip);
        }
        chipsRow->addStretch();
        orgLay->addLayout(chipsRow);
    }

    mainLay->addWidget(orgCard);

    // Bottom action buttons
    auto *btnRow = new QHBoxLayout();
    btnRow->setSpacing(8);

    if (m_item.type == ClipType::Image) {
        auto *saveImgBtn = new QPushButton(QStringLiteral("另存为图片..."), this);
        connect(saveImgBtn, &QPushButton::clicked, this, &ClipDetailDialog::onSaveImageAs);
        btnRow->addWidget(saveImgBtn);
    } else if (m_item.type == ClipType::Link) {
        auto *openBtn = new QPushButton(QStringLiteral("打开链接"), this);
        connect(openBtn, &QPushButton::clicked, this, &ClipDetailDialog::onOpenUrl);
        btnRow->addWidget(openBtn);
    }

    auto *copyBtn = new QPushButton(QStringLiteral("复制到剪贴板"), this);
    connect(copyBtn, &QPushButton::clicked, this, [this]() { onCopy(false); });
    btnRow->addWidget(copyBtn);

    if (!m_item.html.isEmpty()) {
        auto *plainBtn = new QPushButton(QStringLiteral("纯文本复制"), this);
        connect(plainBtn, &QPushButton::clicked, this, [this]() { onCopy(true); });
        btnRow->addWidget(plainBtn);
    }

    btnRow->addStretch();

    auto *saveBtn = new QPushButton(QStringLiteral("保存修改"), this);
    saveBtn->setObjectName("primaryBtn");
    connect(saveBtn, &QPushButton::clicked, this, &ClipDetailDialog::onSave);
    btnRow->addWidget(saveBtn);

    auto *closeBtn = new QPushButton(QStringLiteral("关闭"), this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    btnRow->addWidget(closeBtn);

    mainLay->addLayout(btnRow);
}

QString ClipDetailDialog::formatSize(qint64 bytes)
{
    if (bytes < 1024) return QString("%1 B").arg(bytes);
    if (bytes < 1024 * 1024) return QString("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    return QString("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
}

void ClipDetailDialog::onSave()
{
    if (m_pinCheck->isChecked() != m_item.pinned) {
        m_db->togglePin(m_item.id);
        m_item.pinned = m_pinCheck->isChecked();
    }
    if (m_favCheck->isChecked() != m_item.favorite) {
        m_db->toggleFavorite(m_item.id);
        m_item.favorite = m_favCheck->isChecked();
    }

    m_db->updateClipMeta(m_item.id, m_noteEdit->text(), m_tagsEdit->text());

    if (m_textEditor && !m_textEditor->isReadOnly()) {
        const QString newText = m_textEditor->toPlainText();
        if (newText != m_item.text && !newText.trimmed().isEmpty()) {
            m_db->updateClipText(m_item.id, newText);
            m_item.text = newText;
        }
    }

    accept();
}

void ClipDetailDialog::onCopy(bool plainTextOnly)
{
    ClipItem copyItem = m_item;
    if (m_textEditor && !m_textEditor->isReadOnly()) {
        copyItem.text = m_textEditor->toPlainText();
    }
    m_clipboard->applyToClipboard(copyItem, plainTextOnly);
}

void ClipDetailDialog::onSaveImageAs()
{
    const QString srcPath = m_db->imageFullPath(m_item.imagePath);
    if (!QFileInfo::exists(srcPath)) {
        QMessageBox::warning(this, "QClip", QStringLiteral("原图文件已不存在。"));
        return;
    }
    const QString defaultName = QString("qclip_%1.png")
        .arg(QDateTime::fromMSecsSinceEpoch(m_item.createdAt).toString("yyyyMMdd_HHmmss"));
    const QString dst = QFileDialog::getSaveFileName(
        this, QStringLiteral("保存图片"), defaultName, QStringLiteral("PNG 图片 (*.png)"));
    if (dst.isEmpty()) return;

    QFile::remove(dst);
    if (!QFile::copy(srcPath, dst)) {
        QMessageBox::warning(this, "QClip", QStringLiteral("保存失败，请检查目标路径权限。"));
    }
}

void ClipDetailDialog::onOpenUrl()
{
    QDesktopServices::openUrl(QUrl(m_item.text.trimmed()));
}

} // namespace qclip
