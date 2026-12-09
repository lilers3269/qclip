#pragma once

#include "core/clip_item.h"
#include "ui/theme.h"

#include <QDialog>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;

namespace qclip {

class ClipboardManager;
class Database;

class ClipDetailDialog : public QDialog {
    Q_OBJECT
public:
    ClipDetailDialog(const ClipItem &item,
                     Database *db,
                     ClipboardManager *clipboard,
                     const ThemePalette &palette,
                     QWidget *parent = nullptr);

private slots:
    void onSave();
    void onCopy(bool plainTextOnly);
    void onSaveImageAs();
    void onOpenUrl();

private:
    static QString formatSize(qint64 bytes);

    ClipItem m_item;
    Database *m_db;
    ClipboardManager *m_clipboard;
    ThemePalette m_palette;

    QPlainTextEdit *m_textEditor = nullptr;
    QLineEdit *m_noteEdit = nullptr;
    QLineEdit *m_tagsEdit = nullptr;
    QCheckBox *m_pinCheck = nullptr;
    QCheckBox *m_favCheck = nullptr;
};

} // namespace qclip
