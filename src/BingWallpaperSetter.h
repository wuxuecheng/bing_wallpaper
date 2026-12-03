#ifndef BINGWALLPAPERSETTER_H
#define BINGWALLPAPERSETTER_H

#include <QObject>
#include <QString>
#include <QDir>
#include <QDate>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

class BingWallpaperSetter : public QObject
{
    Q_OBJECT
public:
    explicit BingWallpaperSetter(QObject *parent = nullptr);
    ~BingWallpaperSetter();

    void downloadAndSetWallpaper(int button);
    QString getCurrentWallpaperPath() const;
    QString getWallpaperDirectory() const;
    void setWallpaperDirectory(const QString &directory);
    bool isCustomDirectory() const;

    // 市场（国家/地区）相关。切换市场时清空缓存并重置偏移。
    void setMarket(const QString &market);
    QString market() const;

    // 供界面在 offset 越界时禁用"上一张/下一张"按钮。
    //   pastLimit()   可向后翻的最大偏移（正数，代表过去天数，如 +6）
    //   futureLimit() 可向前翻的最小偏移（负数，代表未来天数，如 -7）
    int pastLimit() const;
    int futureLimit() const;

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

    // 统一的图片下载与设置入口
    void downloadImage(const QString &imageUrl, const QString &imageDate,
                       const QString &imageTitle, const QString &imageCopyright);
    // 从已缓存的列表按当前 offset 选图（按 Ssd 日期匹配）并下载
    void selectFromCache();
    // 由列表条目构造 4K(UHD) 下载直链
    static QString buildUhdUrl(const QJsonObject &entry);
    // 当天日期字符串 yyyyMMdd
    static QString todayString();
    // 在列表中按 Ssd 查找指定日期，返回 -1 表示未找到
    static int indexOfDate(const QJsonArray &list, const QString &ssd);
    // 版权文本清洗为合法文件名片段
    static QString sanitizeFileNamePart(const QString &text);
    // 给网络请求加浏览器头
    void applyBrowserHeaders(QNetworkRequest &request) const;

    QNetworkAccessManager *m_networkManager;
    QString m_wallpaperDir;
    QString m_defaultWallpaperDir;
    QString m_currentWallpaperPath;

    // 统一接口：https://www.bing.com/hp/api/model?mkt=%1
    QString m_apiUrl;
    QNetworkReply *m_currentReply;
    bool m_isCustomDirectory;
    short m_currentOffset;

    // 新增成员
    QString m_market;        // 当前市场码，如 zh-CN / pt-BR
    QJsonArray m_mediaList;  // 当天及以前（MediaContents），index0=当天
    QJsonArray m_preloadList;// 未来 7 天（PreloadMediaContents）
    QString m_cacheMarket;   // 两个列表所属市场码
    int m_pastLimit;         // 向后翻最大偏移（正数）
    int m_futureLimit;       // 向前翻最小偏移（负数）
};

#endif // BINGWALLPAPERSETTER_H
