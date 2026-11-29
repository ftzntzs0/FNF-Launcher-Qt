#pragma once

#include <QDateTime>
#include <QString>

/**
 * @brief Represents a single FNF V-Slice mod discovered in the isolated mods folder.
 */
struct ModItem {
    QString folderPath;
    QString folderName;
    QString title;
    QString description;
    QString iconPath;
    QDateTime lastPlayed;
    bool isPlayable = true;
    bool isRunning = false;
};
