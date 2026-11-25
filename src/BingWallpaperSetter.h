#ifndef BINGWALLPAPERSETTER_H
#define BINGWALLPAPERSETTER_H

#include <QObject>
#include <QString>
#include <QDir>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

class BingWallpaperSetter : public QObject {
    Q_OBJECT

public:
    explicit BingWallpaperSetter(QObject *parent = nullptr);
    ~BingWallpaperSetter();

    void downloadAndSetWallpaper(int button);
    QString getCurrentWallpaperPath() const;
    QString getWallpaperDirectory() const;
    void setWallpaperDirectory(const QString &directory);
    bool isCustomDirectory() const;

    // 新增：市场（国家/地区）相关。切换市场时清空缓存并重置偏移。
    void setMarket(const QString &market);
    QString market() const;

signals:
    void downloadStarted();
    void downloadProgress(int percentage);
    void downloadFinished(bool success, const QString &message, int offset = 0);
    void wallpaperSet(const QString &path);

private slots:
    void onApiReplyFinished();
    void onImageDownloadFinished();
    void onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal);

private:
    void setupWallpaperDirectory();
    void cleanupOldWallpapers(int keepDays = 7);
    bool setWallpaperGnome(const QString &imagePath);
    bool setWallpaperKde(const QString &imagePath);
    bool setWallpaperUkui(const QString &imagePath);
    QString detectDesktopEnvironment();
    bool setWallpaper(const QString &imagePath);
    void loadSettings();
    void saveSettings();

    // 新增辅助：仅 zh-CN 走旧接口，其余走新接口
    bool useLegacyApi() const;
    // 统一的图片下载与设置入口
    void downloadImage(const QString &imageUrl, const QString &imageDate, const QString &imageTitle, const QString &imageCopyright);
    // 新接口：从已缓存列表按 offset 选图并下载
    void selectFromCache();
    // 版权文本清洗为合法文件名片段
    static QString sanitizeFileNamePart(const QString &text);
    // 给网络请求加浏览器头
    void applyBrowserHeaders(QNetworkRequest &request) const;

    QNetworkAccessManager *m_networkManager;
    QString m_wallpaperDir;
    QString m_defaultWallpaperDir;
    QString m_currentWallpaperPath;

    // 旧接口模板（zh-CN）：idx=%1（offset），mkt=%2
    QString m_bingApiUrl;
    // 新接口模板（海外）：一次返回多张，mkt=%1
    QString m_bingApiUrlIntl;

    QNetworkReply *m_currentReply;
    bool m_isCustomDirectory;
    short m_currentOffset;

    // 新增成员
    QString m_market;        // 当前市场码，如 zh-CN / pt-BR
    QJsonArray m_imageList;  // 新接口一次拉回的壁纸列表缓存
    QString m_marketCache;   // m_imageList 所属市场码
};

#endif // BINGWALLPAPERSETTER_H
