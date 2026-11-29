#pragma once

#include "ModItem.h"
#include <QHash>
#include <QList>
#include <QMainWindow>

class QComboBox;
class QLineEdit;
class QLabel;
class QListWidget;
class QProcess;
class QPushButton;
class QStackedWidget;
class FlowLayout;
class ModCardWidget;

/**
 * @brief Main launcher window with Home (mod grid) and Settings pages.
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onNavigationChanged(int pageIndex);
    void onSelectExeClicked();
    void onSelectModsFolderClicked();
    void onOpenModsFolderClicked();
    void onRefreshClicked();
    void onSortOrSearchChanged();
    void onLaunchModRequested(const QString &folderName);

private:
    void setupUi();
    void loadSavedSettings();
    void loadMods();
    void applySortingAndFilter();
    void rebuildModCards(const QList<ModItem *> &displayedMods);

    bool moveDirectory(const QString &sourcePath, const QString &destPath, QString &errorMsg);
    void restoreModFolder(const QString &folderName, const QString &originalPath, const QString &targetPath);

    // Navigation & Pages
    QStackedWidget *m_stackedWidget = nullptr;
    QListWidget *m_sidebarList = nullptr;

    // Home Page widgets
    QLabel *m_statusLabel = nullptr;
    QComboBox *m_sortComboBox = nullptr;
    QLineEdit *m_searchBox = nullptr;
    QWidget *m_modsContainer = nullptr;
    FlowLayout *m_flowLayout = nullptr;

    // Settings Page widgets
    QLineEdit *m_exePathEdit = nullptr;
    QLineEdit *m_modsFolderEdit = nullptr;
    QLabel *m_settingsStatusLabel = nullptr;

    // State
    QList<ModItem> m_allMods;
    QHash<QString, ModCardWidget *> m_cardWidgets;
    QHash<QString, QProcess *> m_runningProcesses;
};
