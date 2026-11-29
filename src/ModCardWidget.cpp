#include "ModCardWidget.h"

#include <QFont>
#include <QIcon>
#include <QLabel>
#include <QPalette>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>

ModCardWidget::ModCardWidget(const ModItem &mod, QWidget *parent)
    : QFrame(parent), m_folderName(mod.folderName)
{
    setObjectName("ModCard");
    setFrameShape(QFrame::StyledPanel);
    setFrameShadow(QFrame::Raised);
    setAutoFillBackground(true);
    setBackgroundRole(QPalette::Base);
    setFixedSize(280, 360);

    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(1, 1, 1, 1);
    rootLayout->setSpacing(0);

    // Top cover image
    m_imageLabel = new QLabel(this);
    m_imageLabel->setFixedSize(278, 210);
    m_imageLabel->setAlignment(Qt::AlignCenter);

    QPixmap pixmap(mod.iconPath);
    if (pixmap.isNull()) {
        pixmap.load(":/assets/no-preview.png");
    }
    if (!pixmap.isNull()) {
        QPixmap scaled = pixmap.scaled(m_imageLabel->size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
        int x = std::max(0, (scaled.width() - m_imageLabel->width()) / 2);
        int y = std::max(0, (scaled.height() - m_imageLabel->height()) / 2);
        m_imageLabel->setPixmap(scaled.copy(x, y, m_imageLabel->width(), m_imageLabel->height()));
    }
    rootLayout->addWidget(m_imageLabel);

    // Middle text area
    auto *bodyWidget = new QWidget(this);
    auto *bodyLayout = new QVBoxLayout(bodyWidget);
    bodyLayout->setContentsMargins(12, 10, 12, 12);
    bodyLayout->setSpacing(6);

    m_titleLabel = new QLabel(mod.title, bodyWidget);
    QFont titleFont = m_titleLabel->font();
    titleFont.setBold(true);
    titleFont.setPointSize(titleFont.pointSize() + 2);
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setWordWrap(true);
    m_titleLabel->setToolTip(mod.title);
    m_titleLabel->setMaximumHeight(42);
    bodyLayout->addWidget(m_titleLabel);

    m_descLabel = new QLabel(mod.description, bodyWidget);
    m_descLabel->setForegroundRole(QPalette::PlaceholderText);
    m_descLabel->setWordWrap(true);
    m_descLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_descLabel->setToolTip(mod.description);
    bodyLayout->addWidget(m_descLabel, 1);

    m_playButton = new QPushButton(bodyWidget);
    m_playButton->setMinimumHeight(32);
    bodyLayout->addWidget(m_playButton);

    rootLayout->addWidget(bodyWidget, 1);

    updateState(mod.isRunning, mod.isPlayable);

    connect(m_playButton, &QPushButton::clicked, this, [this]() {
        emit launchRequested(m_folderName);
    });
}

void ModCardWidget::updateState(bool isRunning, bool isPlayable)
{
    if (isRunning) {
        m_playButton->setIcon(QIcon::fromTheme("media-playback-stop"));
        m_playButton->setText(tr("Stop Mod (Running)"));
        m_playButton->setEnabled(true);
    } else {
        m_playButton->setIcon(QIcon::fromTheme("media-playback-start"));
        m_playButton->setText(tr("Play Mod"));
        m_playButton->setEnabled(isPlayable);
    }
}
