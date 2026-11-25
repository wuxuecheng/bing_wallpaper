#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QPixmap>
#include <QSystemTrayIcon> 
#include "BingWallpaperSetter.h"

class QSystemTrayIcon;
class QMenu;
class QTimer;
class QPushButton;
class QCheckBox;
class QSpinBox;
class QComboBox;
class QProgressBar;
class QFrame;

// 支持圆角裁切、等比铺满和空态提示的预览控件
class PreviewLabel : public QLabel {
    Q_OBJECT
public:
    explicit PreviewLabel(QWidget *parent = nullptr);
    void setImage(const QPixmap &pixmap);
    void clearImage();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QPixmap m_pixmap;
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onPrevWallpaper();
    void onNextWallpaper();
    void updateWallpaper();
    void viewCurrentWallpaper();
    void openWallpaperFolder();
    void changeWallpaperDirectory();
    void resetWallpaperDirectory();
    void toggleAutoUpdate(bool enabled);
    void onMarketChanged(int index);
    void onDownloadStarted();
    void onDownloadProgress(int percentage);
    void onDownloadFinished(bool success, const QString &message, int offset);
    void onWallpaperSet(const QString &path);
    void trayIconActivated(QSystemTrayIcon::ActivationReason reason);

private:
    QWidget *buildHeader();
    QWidget *buildPreviewCard();
    QWidget *buildActionRow();
    QWidget *buildSettingsCard();
    QWidget *buildStorageCard();
    QFrame  *createCard(QWidget *parent = nullptr);

    void setupUI();
    void setupSystemTray();
    void loadSettings();
    void saveSettings();
    void showStatusMessage(const QString &message, int timeout = 3000);
    void updateDirectoryLabel();
    void updateWallpaperPreview();
    QIcon createBingIcon(bool forTray = false);

    BingWallpaperSetter *m_wallpaperSetter;
    QSystemTrayIcon *m_trayIcon;
    QMenu *m_trayMenu;
    QTimer *m_autoUpdateTimer;

    // UI 组件
    QLabel *m_statusLabel;
    QLabel *m_currentWallpaperLabel;
    PreviewLabel *m_wallpaperPreviewLabel;
    QLabel *m_directoryLabel;

    QPushButton *m_prevButton;
    QPushButton *m_nextButton;
    QPushButton *m_updateButton;
    QPushButton *m_openFolderButton;
    QPushButton *m_changeDirectoryButton;
    QPushButton *m_resetDirectoryButton;

    QComboBox *m_marketComboBox;
    QCheckBox *m_autoUpdateCheckBox;
    QSpinBox  *m_updateIntervalSpinBox;
    QProgressBar *m_progressBar;

    bool m_isAutoUpdateEnabled;
    int  m_updateIntervalHours;
};

#endif // MAINWINDOW_H
