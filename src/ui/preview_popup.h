#pragma once

#include "core/clip_item.h"
#include "ui/theme.h"

#include <QWidget>

class QLabel;
class QPropertyAnimation;
class QScrollArea;
class QVBoxLayout;

namespace qclip {

class Database;

class PreviewPopup : public QWidget {
    Q_OBJECT
public:
    explicit PreviewPopup(Database *db, QWidget *parent = nullptr);

    void setPalette(const ThemePalette &palette);
    void showForItem(const ClipItem &item, const QRect &anchorWindowRect, const QPoint &anchorGlobalPos, bool animated);
    void hidePreview();

private:
    static QString formatSize(qint64 bytes);

    Database *m_db;
    ThemePalette m_palette;
    QWidget *m_root = nullptr;
    QLabel *m_headerBadge = nullptr;
    QLabel *m_metaRight = nullptr;
    QLabel *m_noteLabel = nullptr;
    QLabel *m_tagsLabel = nullptr;
    QLabel *m_imageLabel = nullptr;
    QLabel *m_colorBox = nullptr;
    QLabel *m_textLabel = nullptr;
    QScrollArea *m_scrollArea = nullptr;
    QLabel *m_footerLabel = nullptr;
    QPropertyAnimation *m_fadeAnim = nullptr;
};

} // namespace qclip
