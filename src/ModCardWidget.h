#pragma once

#include "ModItem.h"
#include <QFrame>

class QLabel;
class QPushButton;

/**
 * @brief Visual card widget representing a single mod in the Home grid.
 */
class ModCardWidget : public QFrame {
    Q_OBJECT

public:
    explicit ModCardWidget(const ModItem &mod, QWidget *parent = nullptr);

    QString folderName() const { return m_folderName; }
    void updateState(bool isRunning, bool isPlayable);

signals:
    void launchRequested(const QString &folderName);

private:
    QString m_folderName;
    QLabel *m_imageLabel = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_descLabel = nullptr;
    QPushButton *m_playButton = nullptr;
};
