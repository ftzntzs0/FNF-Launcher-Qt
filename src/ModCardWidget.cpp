#include "ModCardWidget.h"

#include <QFont>
#include <QFontMetrics>
#include <QIcon>
#include <QLabel>
#include <QPalette>
#include <QPixmap>
#include <QPushButton>
#include <QTextLayout>
#include <QVBoxLayout>

namespace {
QString elideMultilineText(const QString &text, const QFont &font, int maxWidth, int maxLines)
{
    if (text.isEmpty() || maxWidth <= 0 || maxLines <= 0) {
        return text;
    }

    QString normalized = text;
    normalized.replace('\n', ' ');

    QTextLayout layout(normalized, font);
    layout.beginLayout();

    QStringList lines;
    for (int i = 0; i < maxLines; ++i) {
        QTextLine line = layout.createLine();
        if (!line.isValid()) {
            break;
        }
        line.setLineWidth(maxWidth);

        if (i == maxLines - 1) {
            const QString remaining = normalized.mid(line.textStart());
            const QFontMetrics fm(font);
            lines.append(fm.elidedText(remaining, Qt::ElideRight, maxWidth));
        } else {
            lines.append(normalized.mid(line.textStart(), line.textLength()).trimmed());
        }
    }
    layout.endLayout();

    return lines.join('\n');
}
} // namespace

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

    constexpr int textWidth = 252; // 278 - 2*12 margins - 2px safety

    m_titleLabel = new QLabel(bodyWidget);
    QFont titleFont = m_titleLabel->font();
    titleFont.setBold(true);
    titleFont.setPointSize(titleFont.pointSize() + 2);
    m_titleLabel->setFont(titleFont);
    m_titleLabel->setText(elideMultilineText(mod.title, titleFont, textWidth, 2));
    m_titleLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_titleLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    m_titleLabel->setToolTip(mod.title);
    bodyLayout->addWidget(m_titleLabel);

    m_descLabel = new QLabel(bodyWidget);
    m_descLabel->setForegroundRole(QPalette::PlaceholderText);
    m_descLabel->setText(elideMultilineText(mod.description, m_descLabel->font(), textWidth, 2));
    m_descLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_descLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
    m_descLabel->setMinimumHeight(0);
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
