#include "MainWindow.h"

#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFrame>
#include <QMessageBox>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QUrl>
#include <QSettings>
#include <QPixmap>
#include <QDialog>
#include <QScrollArea>
#include <QFileDialog>
#include <QFileInfo>
#include <QPainter>
#include <QPainterPath>
#include <QStyle>
#include <QDebug>
#include <QStandardPaths>

// 以下为重构后需要完整类型的类（h 里只做了前置声明）
#include <QTimer>
#include <QMenu>
#include <QAction>
#include <QPushButton>
#include <QCheckBox>
#include <QSpinBox>
#include <QComboBox>
#include <QProgressBar>
#include <QSystemTrayIcon>

// ======================================================================
//  全局样式表（内联，零配置）
// ======================================================================
static const char *kAppStyle = R"QSS(
/* ===== 全局 ===== */
QWidget {
    color: #1F2328;
    font-size: 13px;
}

QMainWindow,
QWidget#contentWidget {
    background: #F5F6F8;
}

QLabel { background: transparent; }

/* ===== 头部渐变卡片 ===== */
QFrame#header {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                                stop:0    #0078D4,
                                stop:0.55 #1E90FF,
                                stop:1    #00B4FF);
    border-radius: 14px;
    border: none;
}
QLabel#headerTitle {
    color: #FFFFFF;
    font-size: 18px;
    font-weight: 600;
    background: transparent;
}
QLabel#headerSubtitle {
    color: rgba(255,255,255,0.85);
    font-size: 12px;
    background: transparent;
}

/* ===== 通用卡片 ===== */
QFrame[card="true"] {
    background: #FFFFFF;
    border: 1px solid #EAECEF;
    border-radius: 12px;
}

/* ===== 文字角色 ===== */
QLabel[muted="true"] {
    color: #6B7280;
    font-size: 12px;
}
QLabel[h2="true"] {
    color: #111827;
    font-size: 13px;
    font-weight: 600;
}
QLabel[state="success"] { color: #10B981; font-weight: 600; }
QLabel[state="error"]   { color: #EF4444; font-weight: 600; }

/* 目录标签 */
QLabel#dirLabel {
    color: #4B5563;
    font-size: 12px;
    padding: 8px 10px;
    background: #F5F7FA;
    border-radius: 6px;
}
QLabel#dirLabel[custom="true"] {
    color: #0078D4;
    background: #E8F1FB;
}

/* ===== 按钮 ===== */
QPushButton {
    background: #FFFFFF;
    border: 1px solid #D5D9DF;
    border-radius: 8px;
    padding: 8px 14px;
    color: #1F2328;
    min-height: 22px;
}
QPushButton:hover    { background: #F5F7FA; border-color: #B8BFC8; }
QPushButton:pressed  { background: #E8EBEF; }
QPushButton:disabled { color: #A0A7B1; background: #F7F8FA; border-color: #E5E7EB; }

QPushButton[primary="true"] {
    background: #0078D4;
    border: 1px solid #0078D4;
    color: #FFFFFF;
    font-weight: 600;
}
QPushButton[primary="true"]:hover   { background: #106EBE; border-color: #106EBE; }
QPushButton[primary="true"]:pressed { background: #005A9E; border-color: #005A9E; }
QPushButton[primary="true"]:disabled {
    background: #9CC6EB;
    border-color: #9CC6EB;
    color: #F1F7FD;
}

/* ===== 下拉框 ===== */
QComboBox {
    background: #FFFFFF;
    border: 1px solid #D5D9DF;
    border-radius: 8px;
    padding: 5px 10px;
    min-width: 90px;
    min-height: 22px;
}
QComboBox:hover { border-color: #0078D4; }
QComboBox:focus { border-color: #0078D4; }
QComboBox QAbstractItemView {
    background: #FFFFFF;
    border: 1px solid #E5E7EB;
    border-radius: 8px;
    padding: 4px;
    outline: none;
    selection-background-color: #E8F1FB;
    selection-color: #0078D4;
}

/* ===== 数字框 ===== */
QSpinBox {
    background: #FFFFFF;
    border: 1px solid #D5D9DF;
    border-radius: 8px;
    padding: 5px 8px;
    min-width: 70px;
    min-height: 22px;
}
QSpinBox:hover { border-color: #0078D4; }

/* ===== 进度条 ===== */
QProgressBar {
    background: #E5E7EB;
    border: none;
    border-radius: 3px;
    text-align: center;
}
QProgressBar::chunk {
    background: #0078D4;
    border-radius: 3px;
}

/* ===== 滚动条 ===== */
QScrollArea { background: transparent; border: none; }
QScrollBar:vertical {
    background: transparent;
    width: 8px;
    margin: 0;
}
QScrollBar::handle:vertical {
    background: #C7CCD3;
    border-radius: 4px;
    min-height: 30px;
}
QScrollBar::handle:vertical:hover { background: #A0A7B1; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: none; }

QScrollBar:horizontal { background: transparent; height: 8px; }
QScrollBar::handle:horizontal {
    background: #C7CCD3;
    border-radius: 4px;
    min-width: 30px;
}
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: none; }

/* ===== 菜单 ===== */
QMenu {
    background: #FFFFFF;
    border: 1px solid #E5E7EB;
    border-radius: 8px;
    padding: 6px;
}
QMenu::item {
    padding: 8px 24px 8px 16px;
    border-radius: 6px;
}
QMenu::item:selected {
    background: #E8F1FB;
    color: #0078D4;
}
QMenu::separator {
    height: 1px;
    background: #EEF0F2;
    margin: 4px 6px;
}

/* ===== 对话框 ===== */
QMessageBox, QDialog { background: #F5F6F8; }
QMessageBox QLabel   { color: #1F2328; }
)QSS";

// ======================================================================
//  PreviewLabel - 圆角预览控件
// ======================================================================
PreviewLabel::PreviewLabel(QWidget *parent) : QLabel(parent) {
    setAlignment(Qt::AlignCenter);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumHeight(260);
}

void PreviewLabel::setImage(const QPixmap &pixmap) {
    m_pixmap = pixmap;
    update();
}

void PreviewLabel::clearImage() {
    m_pixmap = QPixmap();
    update();
}

void PreviewLabel::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);

    const qreal radius = 12.0;
    QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    QPainterPath clip;
    clip.addRoundedRect(r, radius, radius);

    if (!m_pixmap.isNull()) {
        p.save();
        p.setClipPath(clip);
        QSize sz = size();
        QPixmap scaled = m_pixmap.scaled(sz,
                                         Qt::KeepAspectRatioByExpanding,
                                         Qt::SmoothTransformation);
        int x = (sz.width()  - scaled.width())  / 2;
        int y = (sz.height() - scaled.height()) / 2;
        p.drawPixmap(x, y, scaled);
        p.restore();
    } else {
        p.fillPath(clip, QColor("#F1F3F5"));
        p.setPen(QColor("#9CA3AF"));
        QFont f = font();
        f.setPointSize(11);
        p.setFont(f);
        p.drawText(rect(), Qt::AlignCenter,
                   QString::fromUtf8("🌄  暂无壁纸\n\n点击「立即更新」获取今日 Bing 精选"));
    }

    p.setPen(QPen(QColor("#E5E7EB"), 1));
    p.drawPath(clip);
}

// ======================================================================
//  MainWindow
// ======================================================================
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_wallpaperSetter(new BingWallpaperSetter(this))
    , m_trayIcon(new QSystemTrayIcon(this))
    , m_autoUpdateTimer(new QTimer(this))
    , m_isAutoUpdateEnabled(false)
    , m_updateIntervalHours(24)
{
    // 应用全局样式
    qApp->setStyleSheet(QString::fromUtf8(kAppStyle));

    setupUI();
    setupSystemTray();
    loadSettings();

    connect(m_wallpaperSetter, &BingWallpaperSetter::downloadStarted,
            this, &MainWindow::onDownloadStarted);
    connect(m_wallpaperSetter, &BingWallpaperSetter::downloadProgress,
            this, &MainWindow::onDownloadProgress);
    connect(m_wallpaperSetter, &BingWallpaperSetter::downloadFinished,
            this, &MainWindow::onDownloadFinished);
    connect(m_wallpaperSetter, &BingWallpaperSetter::wallpaperSet,
            this, &MainWindow::onWallpaperSet);

    connect(m_autoUpdateTimer, &QTimer::timeout, this, &MainWindow::updateWallpaper);

    QTimer::singleShot(1000, this, &MainWindow::updateWallpaper);
    QTimer::singleShot(500,  this, &MainWindow::updateWallpaperPreview);
}

MainWindow::~MainWindow() {
    saveSettings();
}

QFrame *MainWindow::createCard(QWidget *parent) {
    QFrame *f = new QFrame(parent);
    f->setProperty("card", true);
    f->setFrameShape(QFrame::NoFrame);
    return f;
}

// ===================== 头部 =====================
QWidget *MainWindow::buildHeader() {
    QFrame *header = new QFrame(this);
    header->setObjectName("header");
    header->setFixedHeight(84);

    QHBoxLayout *layout = new QHBoxLayout(header);
    layout->setContentsMargins(20, 16, 20, 16);
    layout->setSpacing(14);

    QLabel *iconLabel = new QLabel(header);
    QPixmap px = createBingIcon(true).pixmap(42, 42);
    iconLabel->setPixmap(px);
    iconLabel->setFixedSize(42, 42);
    iconLabel->setStyleSheet("background: transparent;");
    layout->addWidget(iconLabel);

    QVBoxLayout *titleLayout = new QVBoxLayout();
    titleLayout->setSpacing(2);
    QLabel *title = new QLabel(QString::fromUtf8("Bing 壁纸"), header);
    title->setObjectName("headerTitle");
    QLabel *subtitle = new QLabel(QString::fromUtf8("每日精选 · 一键换新"), header);
    subtitle->setObjectName("headerSubtitle");
    titleLayout->addWidget(title);
    titleLayout->addWidget(subtitle);
    layout->addLayout(titleLayout);
    layout->addStretch();

    return header;
}

// ===================== 预览卡片 =====================
QWidget *MainWindow::buildPreviewCard() {
    QFrame *card = createCard(this);
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 14, 14, 12);
    layout->setSpacing(10);

    m_wallpaperPreviewLabel = new PreviewLabel(card);
    m_wallpaperPreviewLabel->setMinimumHeight(280);
    layout->addWidget(m_wallpaperPreviewLabel, 1);

    // 当前壁纸路径
    m_currentWallpaperLabel = new QLabel(QString::fromUtf8("当前壁纸: 未设置"), card);
    m_currentWallpaperLabel->setProperty("muted", true);
    m_currentWallpaperLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_currentWallpaperLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    layout->addWidget(m_currentWallpaperLabel);

    // 状态行
    QHBoxLayout *statusRow = new QHBoxLayout();
    statusRow->setSpacing(10);

    m_statusLabel = new QLabel(QString::fromUtf8("准备就绪"), card);
    m_statusLabel->setProperty("muted", true);
    statusRow->addWidget(m_statusLabel, 1);

    m_progressBar = new QProgressBar(card);
    m_progressBar->setFixedHeight(6);
    m_progressBar->setFixedWidth(120);
    m_progressBar->setTextVisible(false);
    m_progressBar->setRange(0, 100);
    m_progressBar->setVisible(false);
    statusRow->addWidget(m_progressBar, 0, Qt::AlignVCenter);

    layout->addLayout(statusRow);
    return card;
}

// ===================== 主操作按钮 =====================
QWidget *MainWindow::buildActionRow() {
    QWidget *wrap = new QWidget(this);
    QHBoxLayout *layout = new QHBoxLayout(wrap);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(10);

    m_prevButton   = new QPushButton(wrap);
    m_updateButton = new QPushButton(wrap);
    m_nextButton   = new QPushButton(wrap);

    m_prevButton->setIcon(style()->standardIcon(QStyle::SP_ArrowLeft));
    m_prevButton->setText(QString::fromUtf8("上一张"));

    m_updateButton->setIcon(style()->standardIcon(QStyle::SP_BrowserReload));
    m_updateButton->setText(QString::fromUtf8("立即更新壁纸"));
    m_updateButton->setProperty("primary", true);

    m_nextButton->setIcon(style()->standardIcon(QStyle::SP_ArrowRight));
    m_nextButton->setText(QString::fromUtf8("下一张"));

    for (auto b : {m_prevButton, m_updateButton, m_nextButton}) {
        b->setIconSize(QSize(16, 16));
        b->setMinimumHeight(42);
        b->setCursor(Qt::PointingHandCursor);
    }

    connect(m_prevButton,   &QPushButton::clicked, this, &MainWindow::onPrevWallpaper);
    connect(m_updateButton, &QPushButton::clicked, this, &MainWindow::updateWallpaper);
    connect(m_nextButton,   &QPushButton::clicked, this, &MainWindow::onNextWallpaper);

    layout->addWidget(m_prevButton, 1);
    layout->addWidget(m_updateButton, 2);
    layout->addWidget(m_nextButton, 1);
    return wrap;
}

// ===================== 设置卡片 =====================
QWidget *MainWindow::buildSettingsCard() {
    QFrame *card = createCard(this);
    QHBoxLayout *layout = new QHBoxLayout(card);
    layout->setContentsMargins(16, 12, 16, 12);
    layout->setSpacing(12);

    QLabel *marketLbl = new QLabel(QString::fromUtf8("壁纸来源"), card);
    marketLbl->setProperty("muted", true);
    layout->addWidget(marketLbl);

    m_marketComboBox = new QComboBox(card);

    struct MarketItem { const char* name; const char* code; };
    static const MarketItem kMarkets[] = {
        {"中国", "zh-CN"}, {"美国", "en-US"}, {"日本", "ja-JP"},
        {"英国", "en-GB"}, {"法国", "fr-FR"}, {"德国", "de-DE"},
        {"西班牙", "es-ES"}, {"墨西哥", "es-MX"}, {"巴西", "pt-BR"},
        {"葡萄牙", "pt-PT"}, {"意大利", "it-IT"}, {"俄罗斯", "ru-RU"},
        {"韩国", "ko-KR"}, {"澳大利亚", "en-AU"}, {"加拿大", "en-CA"},
        {"印度", "en-IN"}, {"香港", "zh-HK"}, {"台湾", "zh-TW"},
    };
    int defaultIdx = 0;
    for (int i = 0; i < int(sizeof(kMarkets) / sizeof(MarketItem)); ++i) {
        m_marketComboBox->addItem(QString::fromUtf8(kMarkets[i].name),
                                  QString(kMarkets[i].code));
        if (QString(kMarkets[i].code) == m_wallpaperSetter->market()) {
            defaultIdx = i;
        }
    }
    m_marketComboBox->setCurrentIndex(defaultIdx);
    layout->addWidget(m_marketComboBox);

    layout->addSpacing(16);

    m_autoUpdateCheckBox = new QCheckBox(QString::fromUtf8("自动更新"), card);
    layout->addWidget(m_autoUpdateCheckBox);

    QLabel *intervalLbl = new QLabel(QString::fromUtf8("间隔"), card);
    intervalLbl->setProperty("muted", true);
    layout->addWidget(intervalLbl);

    m_updateIntervalSpinBox = new QSpinBox(card);
    m_updateIntervalSpinBox->setRange(1, 24);
    m_updateIntervalSpinBox->setSuffix(QString::fromUtf8(" 小时"));
    m_updateIntervalSpinBox->setValue(24);
    layout->addWidget(m_updateIntervalSpinBox);

    layout->addStretch();

    connect(m_autoUpdateCheckBox, &QCheckBox::toggled,
            this, &MainWindow::toggleAutoUpdate);
    connect(m_marketComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onMarketChanged);
    connect(m_updateIntervalSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, [this](int value) {
                m_updateIntervalHours = value;
                if (m_isAutoUpdateEnabled) {
                    m_autoUpdateTimer->start(m_updateIntervalHours * 3600000);
                }
                saveSettings();
            });

    return card;
}

// ===================== 存储路径卡片 =====================
QWidget *MainWindow::buildStorageCard() {
    QFrame *card = createCard(this);
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(16, 14, 16, 14);
    layout->setSpacing(10);

    QLabel *title = new QLabel(QString::fromUtf8("壁纸存储路径"), card);
    title->setProperty("h2", true);
    layout->addWidget(title);

    m_directoryLabel = new QLabel(card);
    m_directoryLabel->setObjectName("dirLabel");
    m_directoryLabel->setWordWrap(true);
    m_directoryLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(m_directoryLabel);

    QHBoxLayout *btnRow = new QHBoxLayout();
    btnRow->setSpacing(8);

    m_changeDirectoryButton = new QPushButton(QString::fromUtf8("更改路径"), card);
    m_resetDirectoryButton  = new QPushButton(QString::fromUtf8("恢复默认"), card);
    m_openFolderButton = new QPushButton(card);
m_openFolderButton->setIcon(style()->standardIcon(QStyle::SP_DirOpenIcon));
m_openFolderButton->setText(QString::fromUtf8("打开壁纸文件夹"));
m_openFolderButton->setIconSize(QSize(16, 16));
m_openFolderButton->setCursor(Qt::PointingHandCursor);

    connect(m_changeDirectoryButton, &QPushButton::clicked, this, &MainWindow::changeWallpaperDirectory);
    connect(m_resetDirectoryButton,  &QPushButton::clicked, this, &MainWindow::resetWallpaperDirectory);
    connect(m_openFolderButton,      &QPushButton::clicked, this, &MainWindow::openWallpaperFolder);

    btnRow->addWidget(m_changeDirectoryButton);
    btnRow->addWidget(m_resetDirectoryButton);
    btnRow->addStretch();
    btnRow->addWidget(m_openFolderButton);
    layout->addLayout(btnRow);

    return card;
}

// ===================== 整体布局 =====================
void MainWindow::setupUI() {
    setWindowTitle(QString::fromUtf8("Bing 壁纸"));
    setMinimumSize(560, 720);
    resize(640, 780);
    setWindowIcon(createBingIcon(false));

    QWidget *central = new QWidget(this);
    central->setObjectName("centralWidget");
    QVBoxLayout *centralLayout = new QVBoxLayout(central);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);

    QScrollArea *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    QWidget *content = new QWidget(scroll);
    content->setObjectName("contentWidget");
    QVBoxLayout *mainLayout = new QVBoxLayout(content);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(14);

    mainLayout->addWidget(buildHeader());
    mainLayout->addWidget(buildPreviewCard(), 1);
    mainLayout->addWidget(buildActionRow());
    mainLayout->addWidget(buildSettingsCard());
    mainLayout->addWidget(buildStorageCard());

    QLabel *aboutLabel = new QLabel(QString::fromUtf8("Bing 每日壁纸  ·  v2.1"), content);
    aboutLabel->setProperty("muted", true);
    aboutLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(aboutLabel);
    mainLayout->addStretch();

    scroll->setWidget(content);
    centralLayout->addWidget(scroll);
    setCentralWidget(central);

    updateDirectoryLabel();
}

// ===================== 托盘 =====================
void MainWindow::setupSystemTray() {
    m_trayIcon->setIcon(createBingIcon(true));
    m_trayIcon->setToolTip(QString::fromUtf8("Bing 壁纸"));

    m_trayMenu = new QMenu(this);

    QAction *showAction = new QAction(QString::fromUtf8("显示主窗口"), this);
    connect(showAction, &QAction::triggered, this, &QMainWindow::showNormal);
    m_trayMenu->addAction(showAction);

    m_trayMenu->addSeparator();

    QAction *prevAction = new QAction(QString::fromUtf8("◀  上一张"), this);
    connect(prevAction, &QAction::triggered, this, &MainWindow::onPrevWallpaper);
    m_trayMenu->addAction(prevAction);

    QAction *updateAction = new QAction(QString::fromUtf8("⟳  立即更新壁纸"), this);
    connect(updateAction, &QAction::triggered, this, &MainWindow::updateWallpaper);
    m_trayMenu->addAction(updateAction);

    QAction *nextAction = new QAction(QString::fromUtf8("下一张  ▶"), this);
    connect(nextAction, &QAction::triggered, this, &MainWindow::onNextWallpaper);
    m_trayMenu->addAction(nextAction);

    m_trayMenu->addSeparator();

    QAction *viewAction = new QAction(QString::fromUtf8("查看当前壁纸"), this);
    connect(viewAction, &QAction::triggered, this, &MainWindow::viewCurrentWallpaper);
    m_trayMenu->addAction(viewAction);

    QAction *folderAction = new QAction(QString::fromUtf8("打开壁纸文件夹"), this);
    connect(folderAction, &QAction::triggered, this, &MainWindow::openWallpaperFolder);
    m_trayMenu->addAction(folderAction);

    m_trayMenu->addSeparator();

    QAction *quitAction = new QAction(QString::fromUtf8("退出"), this);
    connect(quitAction, &QAction::triggered, qApp, &QApplication::quit);
    m_trayMenu->addAction(quitAction);

    m_trayIcon->setContextMenu(m_trayMenu);
    connect(m_trayIcon, &QSystemTrayIcon::activated,
            this, &MainWindow::trayIconActivated);
    m_trayIcon->show();
}

// ===================== 设置 =====================
void MainWindow::loadSettings() {
    QSettings settings("BingWallpaper", "Settings");
    m_isAutoUpdateEnabled = settings.value("autoUpdate", false).toBool();
    m_updateIntervalHours = settings.value("updateInterval", 24).toInt();

    m_autoUpdateCheckBox->blockSignals(true);
    m_autoUpdateCheckBox->setChecked(m_isAutoUpdateEnabled);
    m_autoUpdateCheckBox->blockSignals(false);

    m_updateIntervalSpinBox->blockSignals(true);
    m_updateIntervalSpinBox->setValue(m_updateIntervalHours);
    m_updateIntervalSpinBox->blockSignals(false);

    if (m_isAutoUpdateEnabled) {
        m_autoUpdateTimer->start(m_updateIntervalHours * 3600000);
    }
}

void MainWindow::saveSettings() {
    QSettings settings("BingWallpaper", "Settings");
    settings.setValue("autoUpdate", m_isAutoUpdateEnabled);
    settings.setValue("updateInterval", m_updateIntervalHours);
    settings.setValue("market", m_marketComboBox->currentData().toString());
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (m_trayIcon->isVisible()) {
        hide();
        event->ignore();
    }
}

// ===================== 槽 =====================
void MainWindow::updateWallpaper() {
    m_updateButton->setEnabled(false);
    m_wallpaperSetter->downloadAndSetWallpaper(0);
}

void MainWindow::onPrevWallpaper() {
    m_prevButton->setEnabled(false);
    m_wallpaperSetter->downloadAndSetWallpaper(-1);
}

void MainWindow::onNextWallpaper() {
    m_nextButton->setEnabled(false);
    m_wallpaperSetter->downloadAndSetWallpaper(1);
}

void MainWindow::viewCurrentWallpaper() {
    QString wallpaperPath = m_wallpaperSetter->getCurrentWallpaperPath();
    if (wallpaperPath.isEmpty() || !QFile::exists(wallpaperPath)) {
        QMessageBox::information(this, QString::fromUtf8("提示"),
                                 QString::fromUtf8("当前没有壁纸，请先更新壁纸"));
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle(QString::fromUtf8("当前壁纸预览"));
    dialog.resize(920, 640);
    QVBoxLayout *layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(10);

    PreviewLabel *img = new PreviewLabel(&dialog);
    QPixmap pixmap(wallpaperPath);
    if (!pixmap.isNull()) {
        img->setImage(pixmap);
    }
    layout->addWidget(img, 1);

    QLabel *pathLabel = new QLabel(QString::fromUtf8("路径: ") + wallpaperPath, &dialog);
    pathLabel->setProperty("muted", true);
    pathLabel->setWordWrap(true);
    pathLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(pathLabel);

    dialog.exec();
}

void MainWindow::openWallpaperFolder() {
    QString folderPath = m_wallpaperSetter->getWallpaperDirectory();
    QDesktopServices::openUrl(QUrl::fromLocalFile(folderPath));
}

void MainWindow::changeWallpaperDirectory() {
    QString currentDir = m_wallpaperSetter->getWallpaperDirectory();
    QString newDir = QFileDialog::getExistingDirectory(
        this, QString::fromUtf8("选择壁纸存储路径"), currentDir,
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);

    if (!newDir.isEmpty() && newDir != currentDir) {
        m_wallpaperSetter->setWallpaperDirectory(newDir);
        updateDirectoryLabel();
        showStatusMessage(QString::fromUtf8("壁纸存储路径已更改为: ") + newDir, 5000);
        QMessageBox::information(
            this, QString::fromUtf8("路径已更改"),
            QString::fromUtf8("新的壁纸将保存到:\n%1\n\n旧壁纸仍保留在原位置。").arg(newDir));
    }
}

void MainWindow::resetWallpaperDirectory() {
    auto reply = QMessageBox::question(
        this, QString::fromUtf8("恢复默认路径"),
        QString::fromUtf8("确定要恢复为默认壁纸存储路径吗？\n\n默认路径: ~/Pictures/BingWallpapers"),
        QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
        QString picturesPath = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
        QString defaultDir = picturesPath + "/BingWallpapers";
        m_wallpaperSetter->setWallpaperDirectory(defaultDir);
        updateDirectoryLabel();
        showStatusMessage(QString::fromUtf8("已恢复为默认壁纸存储路径"), 3000);
    }
}

void MainWindow::updateDirectoryLabel() {
    QString dir = m_wallpaperSetter->getWallpaperDirectory();
    bool custom = m_wallpaperSetter->isCustomDirectory();

    QString text = QString::fromUtf8("当前路径: ") + dir + (custom ? QString::fromUtf8("  (自定义)")
                                                                    : QString::fromUtf8("  (默认)"));
    m_directoryLabel->setText(text);
    m_directoryLabel->setProperty("custom", custom);
    m_directoryLabel->style()->unpolish(m_directoryLabel);
    m_directoryLabel->style()->polish(m_directoryLabel);
}

void MainWindow::updateWallpaperPreview() {
    QString wallpaperPath = m_wallpaperSetter->getCurrentWallpaperPath();
    if (wallpaperPath.isEmpty() || !QFile::exists(wallpaperPath)) {
        m_wallpaperPreviewLabel->clearImage();
        return;
    }
    QPixmap pixmap(wallpaperPath);
    if (!pixmap.isNull()) {
        m_wallpaperPreviewLabel->setImage(pixmap);
    } else {
        m_wallpaperPreviewLabel->clearImage();
    }
}

void MainWindow::onMarketChanged(int index) {
    Q_UNUSED(index);
    QString code = m_marketComboBox->currentData().toString();
    m_wallpaperSetter->setMarket(code);

    QSettings settings("BingWallpaper", "Settings");
    settings.setValue("market", code);

    updateWallpaper();
}

void MainWindow::toggleAutoUpdate(bool enabled) {
    m_isAutoUpdateEnabled = enabled;
    if (enabled) {
        m_autoUpdateTimer->start(m_updateIntervalHours * 3600000);
        showStatusMessage(QString::fromUtf8("自动更新已启用，间隔: ")
                          + QString::number(m_updateIntervalHours)
                          + QString::fromUtf8(" 小时"));
    } else {
        m_autoUpdateTimer->stop();
        showStatusMessage(QString::fromUtf8("自动更新已禁用"));
    }
    saveSettings();
}

void MainWindow::onDownloadStarted() {
    m_statusLabel->setText(QString::fromUtf8("正在下载壁纸..."));
    m_statusLabel->setProperty("state", "normal");
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);
    m_progressBar->setValue(0);
    m_progressBar->setVisible(true);
}

void MainWindow::onDownloadProgress(int percentage) {
    m_progressBar->setValue(percentage);
}

void MainWindow::onDownloadFinished(bool success, const QString &message, int offset) {
    m_updateButton->setEnabled(true);
    m_prevButton->setEnabled(true);
    m_nextButton->setEnabled(true);

    // 时间轴改为带符号偏移：0=当天，负=未来(下一张方向)，正=过去(上一张方向)。
    // 边界由 setter 给出，越界才禁用对应按钮，当天两侧都可翻。
    m_nextButton->setEnabled(offset > m_wallpaperSetter->futureLimit()); // 到未来尽头才禁用
    m_prevButton->setEnabled(offset < m_wallpaperSetter->pastLimit());   // 到过去尽头才禁用

    m_progressBar->setVisible(false);

    if (success) {
        m_statusLabel->setText(QString::fromUtf8("✓  ") + message);
        m_statusLabel->setProperty("state", "success");
    } else {
        m_statusLabel->setText(QString::fromUtf8("✗  ") + message);
        m_statusLabel->setProperty("state", "error");
        m_trayIcon->showMessage(QString::fromUtf8("错误"), message,
                                QSystemTrayIcon::Critical, 5000);
    }
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);

    QTimer::singleShot(5000, this, [this]() {
        m_statusLabel->setProperty("state", "normal");
        m_statusLabel->style()->unpolish(m_statusLabel);
        m_statusLabel->style()->polish(m_statusLabel);
    });
}

void MainWindow::onWallpaperSet(const QString &path) {
    QFileInfo fi(path);
    m_currentWallpaperLabel->setText(QString::fromUtf8("当前壁纸: ") + fi.fileName());
    m_currentWallpaperLabel->setToolTip(path);
    updateWallpaperPreview();
}

void MainWindow::trayIconActivated(QSystemTrayIcon::ActivationReason reason) {
    if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
        if (isVisible()) {
            hide();
        } else {
            showNormal();
            activateWindow();
        }
    }
}

void MainWindow::showStatusMessage(const QString &message, int timeout) {
    m_statusLabel->setText(message);
    m_statusLabel->setProperty("state", "normal");
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);

    QTimer::singleShot(timeout, this, [this]() {
        m_statusLabel->setText(QString::fromUtf8("准备就绪"));
        m_statusLabel->setProperty("state", "normal");
        m_statusLabel->style()->unpolish(m_statusLabel);
        m_statusLabel->style()->polish(m_statusLabel);
    });
}

// ===================== Bing 图标（保留原实现） =====================
QIcon MainWindow::createBingIcon(bool forTray) {
    if (!forTray) {
        QIcon icon("/usr/share/pixmaps/bing-wallpaper-setter.png");
        if (!icon.isNull()) return icon;
    }

    QPixmap pixmap(64, 64);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);

    QColor iconColor(255, 255, 255);
    painter.setBrush(iconColor);
    painter.setPen(Qt::NoPen);

    painter.translate(8, 8);
    painter.scale(2.0, 2.0);

    QPainterPath path;
    path.moveTo(4.842, 0.005);
    path.cubicTo(5.046, -0.042, 5.263, 0.005, 5.446, 0.147);
    path.lineTo(8.066, 1.960);
    path.cubicTo(8.435, 2.216, 8.558, 2.312, 8.703, 2.456);
    path.cubicTo(9.174, 2.926, 9.455, 3.546, 9.500, 4.221);
    path.lineTo(9.508, 5.068);
    path.lineTo(9.511, 6.509);
    path.lineTo(9.515, 19.511);
    path.lineTo(9.659, 19.417);
    path.lineTo(16.674, 15.064);
    path.lineTo(16.689, 15.067);
    path.lineTo(16.718, 15.077);
    path.cubicTo(16.320, 14.907, 15.825, 14.738, 15.063, 14.511);
    path.lineTo(14.579, 14.365);
    path.cubicTo(13.995, 14.185, 13.869, 14.127, 13.658, 13.985);
    path.cubicTo(13.525, 13.894, 13.405, 13.784, 13.288, 13.673);
    path.cubicTo(13.108, 13.488, 12.953, 13.272, 12.878, 13.081);
    path.lineTo(11.320, 9.063);
    path.cubicTo(11.154, 8.619, 11.154, 8.573, 11.164, 8.433);
    path.cubicTo(11.192, 8.153, 11.373, 7.918, 11.640, 7.805);
    path.cubicTo(11.754, 7.756, 11.883, 7.729, 11.970, 7.795);
    path.lineTo(12.094, 7.805);
    path.lineTo(12.146, 7.826);
    path.cubicTo(12.206, 7.852, 12.306, 7.901, 12.459, 7.980);
    path.lineTo(16.089, 9.888);
    path.cubicTo(17.452, 10.634, 18.574, 11.804, 19.381, 13.419);
    path.cubicTo(19.575, 14.409, 19.540, 15.456, 19.279, 16.431);
    path.cubicTo(19.063, 17.236, 18.640, 18.125, 18.225, 18.644);
    path.lineTo(18.145, 18.743);
    path.lineTo(18.098, 18.793);
    path.cubicTo(18.088, 18.803, 18.085, 18.803, 18.088, 18.795);
    path.lineTo(18.131, 18.721);
    path.lineTo(18.059, 18.835);
    path.cubicTo(18.048, 18.866, 17.826, 19.115, 17.679, 19.260);
    path.lineTo(17.509, 19.421);
    path.cubicTo(17.289, 19.623, 17.078, 19.781, 16.677, 20.041);
    path.lineTo(13.544, 23.0);
    path.cubicTo(12.603, 23.600, 11.684, 23.912, 10.631, 23.992);
    path.cubicTo(10.401, 24.010, 9.777, 24.000, 9.557, 23.975);
    path.cubicTo(9.035, 23.919, 8.534, 23.780, 7.899, 23.563);
    path.cubicTo(6.045, 22.825, 4.676, 21.275, 4.194, 19.368);
    path.cubicTo(4.126, 19.110, 4.083, 18.914, 4.073, 18.798);
    path.lineTo(4.027, 18.473);
    path.cubicTo(4.020, 18.395, 4.016, 18.327, 4.013, 18.305);
    path.lineTo(4.007, 18.276);
    path.lineTo(4.0, 11.617);
    path.lineTo(4.010, 0.866);
    path.cubicTo(4.011, 0.805, 4.014, 0.770, 4.017, 0.755);
    path.cubicTo(4.062, 0.464, 4.264, 0.218, 4.535, 0.116);
    path.cubicTo(4.647, 0.071, 4.751, 0.039, 4.842, 0.005);
    path.closeSubpath();

    painter.drawPath(path);
    return QIcon(pixmap);
}
