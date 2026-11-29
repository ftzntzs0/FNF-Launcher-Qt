#include "MainWindow.h"
#include "FlowLayout.h"
#include "ModCardWidget.h"

#include <QComboBox>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPalette>
#include <QProcess>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QStackedWidget>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <cerrno>
#include <filesystem>

namespace fs = std::filesystem;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("FNF V-Slice Mod Launcher"));
    setWindowIcon(QIcon(":/assets/app-icon.png"));
    resize(1100, 720);

    setupUi();
    loadSavedSettings();

    showMaximized();
}

MainWindow::~MainWindow()
{
    for (QProcess *proc : m_runningProcesses) {
        if (proc && proc->state() != QProcess::NotRunning) {
            proc->kill();
            proc->waitForFinished(3000);
        }
    }
}

void MainWindow::setupUi()
{
    auto *central = new QWidget(this);
    setCentralWidget(central);

    auto *mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // --- Left Sidebar (native QListWidget) ---
    m_sidebarList = new QListWidget(central);
    m_sidebarList->setFixedWidth(190);
    m_sidebarList->setIconSize(QSize(20, 20));
    m_sidebarList->setSpacing(2);
    m_sidebarList->setFrameShape(QFrame::StyledPanel);

    auto *homeNavItem = new QListWidgetItem(QIcon::fromTheme("go-home"), tr("Home"), m_sidebarList);
    homeNavItem->setSizeHint(QSize(0, 38));
    auto *settingsNavItem = new QListWidgetItem(QIcon::fromTheme("preferences-system"), tr("Settings"), m_sidebarList);
    settingsNavItem->setSizeHint(QSize(0, 38));

    m_sidebarList->setCurrentRow(0);
    connect(m_sidebarList, &QListWidget::currentRowChanged, this, &MainWindow::onNavigationChanged);

    mainLayout->addWidget(m_sidebarList);

    // --- Right Content Area (QStackedWidget) ---
    m_stackedWidget = new QStackedWidget(central);
    mainLayout->addWidget(m_stackedWidget, 1);

    auto makeTitleFont = [](const QWidget *w) {
        QFont f = w->font();
        f.setBold(true);
        f.setPointSize(f.pointSize() + 8);
        return f;
    };
    auto makeSectionFont = [](const QWidget *w) {
        QFont f = w->font();
        f.setBold(true);
        return f;
    };

    // === Page 0: Home ===
    auto *homePage = new QWidget(m_stackedWidget);
    auto *homeLayout = new QVBoxLayout(homePage);
    homeLayout->setContentsMargins(24, 20, 24, 20);
    homeLayout->setSpacing(12);

    auto *headerRow = new QHBoxLayout();
    auto *homeTitle = new QLabel(tr("My Installed Mods"), homePage);
    homeTitle->setFont(makeTitleFont(homeTitle));
    headerRow->addWidget(homeTitle);
    headerRow->addStretch();

    auto *openFolderBtn = new QPushButton(QIcon::fromTheme("folder-open"), tr("Open Mods Folder"), homePage);
    connect(openFolderBtn, &QPushButton::clicked, this, &MainWindow::onOpenModsFolderClicked);
    headerRow->addWidget(openFolderBtn);

    auto *refreshBtn = new QPushButton(QIcon::fromTheme("view-refresh"), tr("Refresh"), homePage);
    connect(refreshBtn, &QPushButton::clicked, this, &MainWindow::onRefreshClicked);
    headerRow->addWidget(refreshBtn);
    homeLayout->addLayout(headerRow);

    m_statusLabel = new QLabel(homePage);
    m_statusLabel->setForegroundRole(QPalette::PlaceholderText);
    homeLayout->addWidget(m_statusLabel);

    auto *controlsRow = new QHBoxLayout();
    controlsRow->setSpacing(12);

    m_sortComboBox = new QComboBox(homePage);
    m_sortComboBox->setFixedWidth(160);
    m_sortComboBox->addItem(tr("Last Played"), "LastPlayed");
    m_sortComboBox->addItem(tr("Name (A - Z)"), "AZ");
    m_sortComboBox->addItem(tr("Name (Z - A)"), "ZA");
    connect(m_sortComboBox, &QComboBox::currentIndexChanged, this, &MainWindow::onSortOrSearchChanged);
    controlsRow->addWidget(m_sortComboBox);

    m_searchBox = new QLineEdit(homePage);
    m_searchBox->setPlaceholderText(tr("Search mods..."));
    m_searchBox->setClearButtonEnabled(true);
    m_searchBox->setFixedWidth(260);
    connect(m_searchBox, &QLineEdit::textChanged, this, &MainWindow::onSortOrSearchChanged);
    controlsRow->addWidget(m_searchBox);
    controlsRow->addStretch();
    homeLayout->addLayout(controlsRow);

    auto *scrollArea = new QScrollArea(homePage);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);

    m_modsContainer = new QWidget(scrollArea);
    m_flowLayout = new FlowLayout(m_modsContainer, 4, 16, 16);
    m_modsContainer->setLayout(m_flowLayout);
    scrollArea->setWidget(m_modsContainer);

    homeLayout->addWidget(scrollArea, 1);
    m_stackedWidget->addWidget(homePage);

    // === Page 1: Settings ===
    auto *settingsPage = new QWidget(m_stackedWidget);
    auto *settingsLayout = new QVBoxLayout(settingsPage);
    settingsLayout->setContentsMargins(24, 20, 24, 20);
    settingsLayout->setSpacing(18);
    settingsLayout->setAlignment(Qt::AlignTop);

    auto *settingsTitle = new QLabel(tr("Launcher Settings"), settingsPage);
    settingsTitle->setFont(makeTitleFont(settingsTitle));
    settingsLayout->addWidget(settingsTitle);

    // Game Executable Path
    auto *exeSection = new QWidget(settingsPage);
    exeSection->setMaximumWidth(640);
    auto *exeLayout = new QVBoxLayout(exeSection);
    exeLayout->setContentsMargins(0, 0, 0, 0);
    exeLayout->setSpacing(6);

    auto *exeHeader = new QLabel(tr("Game Executable (FNF)"), exeSection);
    exeHeader->setFont(makeSectionFont(exeHeader));
    auto *exeHint = new QLabel(tr("Select the V-Slice game executable (e.g. Funkin on Linux, or FNF.exe via Wine/Proton)."), exeSection);
    exeHint->setForegroundRole(QPalette::PlaceholderText);
    exeHint->setWordWrap(true);

    auto *exeInputRow = new QHBoxLayout();
    exeInputRow->setSpacing(8);
    m_exePathEdit = new QLineEdit(exeSection);
    m_exePathEdit->setReadOnly(true);
    m_exePathEdit->setPlaceholderText(tr("Ex: /home/user/Games/FNF/Funkin"));
    auto *browseExeBtn = new QPushButton(QIcon::fromTheme("document-open"), tr("Browse..."), exeSection);
    connect(browseExeBtn, &QPushButton::clicked, this, &MainWindow::onSelectExeClicked);
    exeInputRow->addWidget(m_exePathEdit, 1);
    exeInputRow->addWidget(browseExeBtn);

    exeLayout->addWidget(exeHeader);
    exeLayout->addWidget(exeHint);
    exeLayout->addLayout(exeInputRow);
    settingsLayout->addWidget(exeSection);

    // Isolated Mods Folder Path
    auto *modsSection = new QWidget(settingsPage);
    modsSection->setMaximumWidth(640);
    auto *modsLayout = new QVBoxLayout(modsSection);
    modsLayout->setContentsMargins(0, 0, 0, 0);
    modsLayout->setSpacing(6);

    auto *modsHeader = new QLabel(tr("Isolated Mods Folder"), modsSection);
    modsHeader->setFont(makeSectionFont(modsHeader));
    auto *modsHint = new QLabel(tr("Select the folder where your mods are stored separately from the base game."), modsSection);
    modsHint->setForegroundRole(QPalette::PlaceholderText);
    modsHint->setWordWrap(true);

    auto *modsInputRow = new QHBoxLayout();
    modsInputRow->setSpacing(8);
    m_modsFolderEdit = new QLineEdit(modsSection);
    m_modsFolderEdit->setReadOnly(true);
    m_modsFolderEdit->setPlaceholderText(tr("Ex: /home/user/Games/FNF_Mods"));
    auto *browseModsBtn = new QPushButton(QIcon::fromTheme("folder-open"), tr("Browse Folder..."), modsSection);
    connect(browseModsBtn, &QPushButton::clicked, this, &MainWindow::onSelectModsFolderClicked);
    modsInputRow->addWidget(m_modsFolderEdit, 1);
    modsInputRow->addWidget(browseModsBtn);

    modsLayout->addWidget(modsHeader);
    modsLayout->addWidget(modsHint);
    modsLayout->addLayout(modsInputRow);
    settingsLayout->addWidget(modsSection);

    m_settingsStatusLabel = new QLabel(settingsPage);
    QFont statusFont = m_settingsStatusLabel->font();
    statusFont.setItalic(true);
    m_settingsStatusLabel->setFont(statusFont);
    settingsLayout->addWidget(m_settingsStatusLabel);
    settingsLayout->addStretch();

    m_stackedWidget->addWidget(settingsPage);
}

void MainWindow::onNavigationChanged(int pageIndex)
{
    m_stackedWidget->setCurrentIndex(pageIndex);
    if (pageIndex == 1) {
        m_settingsStatusLabel->clear();
    } else {
        loadMods();
    }
}

void MainWindow::loadSavedSettings()
{
    QSettings settings;
    const QString savedExe = settings.value("ExePath").toString();
    const QString savedMods = settings.value("ModsFolderPath").toString();

    m_exePathEdit->setText(savedExe);
    m_modsFolderEdit->setText(savedMods);

    if (!savedExe.isEmpty() && !savedMods.isEmpty()) {
        loadMods();
    } else {
        m_statusLabel->setText(tr("Please set paths in Settings."));
    }
}

void MainWindow::onSelectExeClicked()
{
    const QString startDir = QFileInfo(m_exePathEdit->text()).absolutePath();
    const QString file = QFileDialog::getOpenFileName(this, tr("Select FNF Game Executable"), startDir);
    if (!file.isEmpty()) {
        m_exePathEdit->setText(file);
        QSettings settings;
        settings.setValue("ExePath", file);
        m_settingsStatusLabel->setText(tr("Game path saved!"));
    }
}

void MainWindow::onSelectModsFolderClicked()
{
    const QString startDir = m_modsFolderEdit->text();
    const QString dir = QFileDialog::getExistingDirectory(this, tr("Select Isolated Mods Folder"), startDir);
    if (!dir.isEmpty()) {
        m_modsFolderEdit->setText(dir);
        QSettings settings;
        settings.setValue("ModsFolderPath", dir);
        m_settingsStatusLabel->setText(tr("Mods folder saved!"));
    }
}

void MainWindow::onOpenModsFolderClicked()
{
    const QString modsDirPath = m_modsFolderEdit->text().trimmed();
    if (modsDirPath.isEmpty() || !QDir(modsDirPath).exists()) {
        m_statusLabel->setText(tr("Mods folder not configured or invalid."));
        return;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(modsDirPath));
}

void MainWindow::onRefreshClicked()
{
    loadMods();
}

void MainWindow::onSortOrSearchChanged()
{
    applySortingAndFilter();
}

void MainWindow::loadMods()
{
    // Preserve running state across refresh if a mod is currently running
    QHash<QString, bool> runningState;
    for (const ModItem &m : m_allMods) {
        if (m.isRunning) {
            runningState.insert(m.folderName, true);
        }
    }

    m_allMods.clear();

    const QString modsDirPath = m_modsFolderEdit->text().trimmed();
    QDir modsDir(modsDirPath);
    if (modsDirPath.isEmpty() || !modsDir.exists()) {
        m_statusLabel->setText(tr("Mods folder not configured or invalid."));
        rebuildModCards({});
        return;
    }

    m_statusLabel->setText(tr("Searching for mods..."));

    QSettings settings;
    const QFileInfoList subdirs = modsDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);

    for (const QFileInfo &dirInfo : subdirs) {
        const QString dirPath = dirInfo.absoluteFilePath();
        const QString metaPath = dirPath + "/_polymod_meta.json";
        if (!QFile::exists(metaPath)) {
            continue;
        }

        QFile metaFile(metaPath);
        if (!metaFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
            continue;
        }

        const QJsonDocument doc = QJsonDocument::fromJson(metaFile.readAll());
        if (!doc.isObject()) {
            continue;
        }

        const QJsonObject obj = doc.object();
        ModItem item;
        item.folderPath = dirPath;
        item.folderName = dirInfo.fileName();
        item.title = obj.value("title").toString(tr("Untitled Mod"));
        item.description = obj.value("description").toString(tr("No description."));

        const QString iconFile = dirPath + "/_polymod_icon.png";
        item.iconPath = QFile::exists(iconFile) ? iconFile : QString(":/assets/no-preview.png");

        const qint64 lastPlayedMs = settings.value("LastPlayed_" + item.folderName, 0).toLongLong();
        item.lastPlayed = lastPlayedMs > 0 ? QDateTime::fromMSecsSinceEpoch(lastPlayedMs) : QDateTime();
        item.isRunning = runningState.value(item.folderName, false);
        item.isPlayable = !item.isRunning;

        m_allMods.append(item);
    }

    m_statusLabel->setText(tr("%1 mods ready to play.").arg(m_allMods.size()));
    applySortingAndFilter();
}

void MainWindow::applySortingAndFilter()
{
    const QString search = m_searchBox->text().trimmed().toLower();
    const QString sortType = m_sortComboBox->currentData().toString();

    QList<ModItem *> filtered;
    for (ModItem &mod : m_allMods) {
        if (search.isEmpty() ||
            mod.title.toLower().contains(search) ||
            mod.description.toLower().contains(search)) {
            filtered.append(&mod);
        }
    }

    std::sort(filtered.begin(), filtered.end(), [&sortType](const ModItem *a, const ModItem *b) {
        if (sortType == "AZ") {
            return a->title.compare(b->title, Qt::CaseInsensitive) < 0;
        }
        if (sortType == "ZA") {
            return a->title.compare(b->title, Qt::CaseInsensitive) > 0;
        }
        // Default: LastPlayed (descending)
        return a->lastPlayed > b->lastPlayed;
    });

    rebuildModCards(filtered);
}

void MainWindow::rebuildModCards(const QList<ModItem *> &displayedMods)
{
    m_cardWidgets.clear();
    while (QLayoutItem *item = m_flowLayout->takeAt(0)) {
        if (QWidget *w = item->widget()) {
            w->hide();
            w->setParent(nullptr);
            w->deleteLater();
        }
        delete item;
    }

    for (ModItem *mod : displayedMods) {
        auto *card = new ModCardWidget(*mod, m_modsContainer);
        connect(card, &ModCardWidget::launchRequested,
                this, &MainWindow::onLaunchModRequested,
                Qt::QueuedConnection);
        m_flowLayout->addWidget(card);
        m_cardWidgets.insert(mod->folderName, card);
    }
}

void MainWindow::onLaunchModRequested(const QString &folderName)
{
    // If already running, stop the process cleanly
    if (m_runningProcesses.contains(folderName)) {
        QProcess *proc = m_runningProcesses.value(folderName);
        if (proc && proc->state() != QProcess::NotRunning) {
            m_statusLabel->setText(tr("Stopping %1...").arg(folderName));
            proc->terminate();
            if (!proc->waitForFinished(3000)) {
                proc->kill();
            }
        }
        return;
    }

    ModItem *targetMod = nullptr;
    for (ModItem &m : m_allMods) {
        if (m.folderName == folderName) {
            targetMod = &m;
            break;
        }
    }
    if (!targetMod) {
        return;
    }

    const QString gameExePath = m_exePathEdit->text().trimmed();
    QFileInfo exeInfo(gameExePath);
    if (gameExePath.isEmpty() || !exeInfo.exists() || !exeInfo.isFile()) {
        m_statusLabel->setText(tr("Error: Configure a valid game executable in Settings."));
        return;
    }

    const QString gameDir = exeInfo.absolutePath();
    const QString gameModsDir = gameDir + "/mods";
    const QString targetModPath = gameModsDir + "/" + targetMod->folderName;
    const QString originalModPath = targetMod->folderPath;

    // Update LastPlayed & re-sort
    targetMod->lastPlayed = QDateTime::currentDateTime();
    QSettings settings;
    settings.setValue("LastPlayed_" + targetMod->folderName, targetMod->lastPlayed.toMSecsSinceEpoch());
    applySortingAndFilter();

    QDir().mkpath(gameModsDir);
    if (QFileInfo::exists(targetModPath)) {
        m_statusLabel->setText(tr("Error: Mod '%1' already exists in the game's mods folder.").arg(targetMod->folderName));
        return;
    }

    m_statusLabel->setText(tr("Moving and starting %1...").arg(targetMod->title));
    QString moveError;
    if (!moveDirectory(originalModPath, targetModPath, moveError)) {
        m_statusLabel->setText(tr("File error moving mod: %1").arg(moveError));
        return;
    }

    targetMod->isRunning = true;
    targetMod->isPlayable = false;
    if (ModCardWidget *card = m_cardWidgets.value(folderName)) {
        card->updateState(true, false);
    }

    auto *process = new QProcess(this);
    process->setWorkingDirectory(gameDir);
    m_runningProcesses.insert(folderName, process);

    const QString modTitle = targetMod->title;

    connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this, folderName, originalModPath, targetModPath, modTitle, process](int, QProcess::ExitStatus) {
        if (!m_runningProcesses.contains(folderName)) {
            return;
        }
        m_runningProcesses.remove(folderName);
        process->deleteLater();
        m_statusLabel->setText(tr("Game closed. Restoring %1...").arg(modTitle));

        QTimer::singleShot(500, this, [this, folderName, originalModPath, targetModPath]() {
            restoreModFolder(folderName, originalModPath, targetModPath);
        });
    });

    connect(process, &QProcess::errorOccurred,
            this, [this, folderName, originalModPath, targetModPath, process](QProcess::ProcessError) {
        if (process->state() == QProcess::NotRunning && m_runningProcesses.contains(folderName)) {
            m_runningProcesses.remove(folderName);
            m_statusLabel->setText(tr("Failed to start game: %1").arg(process->errorString()));
            process->deleteLater();
            restoreModFolder(folderName, originalModPath, targetModPath);
        }
    });

    process->start(gameExePath, {});
    m_statusLabel->setText(tr("Playing %1...").arg(modTitle));
}

void MainWindow::restoreModFolder(const QString &folderName, const QString &originalPath, const QString &targetPath)
{
    QString title = folderName;
    for (ModItem &m : m_allMods) {
        if (m.folderName == folderName) {
            m.isRunning = false;
            m.isPlayable = true;
            title = m.title;
            break;
        }
    }

    if (QFileInfo::exists(targetPath)) {
        QString errorMsg;
        if (moveDirectory(targetPath, originalPath, errorMsg)) {
            m_statusLabel->setText(tr("%1 closed and restored successfully.").arg(title));
        } else {
            m_statusLabel->setText(tr("WARNING: Could not move %1 back automatically: %2").arg(title, errorMsg));
        }
    }

    if (ModCardWidget *card = m_cardWidgets.value(folderName)) {
        card->updateState(false, true);
    }
}

bool MainWindow::moveDirectory(const QString &sourcePath, const QString &destPath, QString &errorMsg)
{
    std::error_code ec;
    const fs::path src = sourcePath.toStdString();
    const fs::path dst = destPath.toStdString();

    fs::rename(src, dst, ec);
    if (!ec) {
        return true;
    }

    // Cross-device link (EXDEV) happens on Linux when ModsFolder and GameFolder are on different partitions.
    if (ec.value() == EXDEV) {
        ec.clear();
        fs::copy(src, dst, fs::copy_options::recursive, ec);
        if (ec) {
            errorMsg = QString::fromStdString(ec.message());
            return false;
        }
        fs::remove_all(src, ec);
        if (ec) {
            errorMsg = QString::fromStdString(ec.message());
            return false;
        }
        return true;
    }

    errorMsg = QString::fromStdString(ec.message());
    return false;
}
