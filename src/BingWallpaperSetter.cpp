#include "BingWallpaperSetter.h"
#include <QStandardPaths>
#include <QFile>
#include <QDateTime>
#include <QProcess>
#include <QDebug>
#include <QFileInfo>
#include <QSettings>
#include <QRegularExpression>

BingWallpaperSetter::BingWallpaperSetter(QObject *parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
    , m_apiUrl("https://www.bing.com/hp/api/model?mkt=%1")
    , m_currentReply(nullptr)
    , m_isCustomDirectory(false)
    , m_currentOffset(0)
    , m_market("zh-CN")
    , m_pastLimit(6)      // 默认：MediaContents 含当天 + 过去 6 天
    , m_futureLimit(-7)   // 默认：PreloadMediaContents 含未来 7 天
{
    loadSettings();
    setupWallpaperDirectory();
}

BingWallpaperSetter::~BingWallpaperSetter() {
    if (m_currentReply) {
        m_currentReply->abort();
    }
}

// ===================== 市场切换 =====================
void BingWallpaperSetter::setMarket(const QString &market) {
    if (market.isEmpty() || market == m_market) {
        return;
    }
    m_market = market;
    // 切换市场后，旧市场缓存与偏移全部作废
    m_mediaList   = QJsonArray();
    m_preloadList = QJsonArray();
    m_cacheMarket.clear();
    m_currentOffset = 0;
    qDebug() << "壁纸市场切换为:" << m_market;
}

QString BingWallpaperSetter::market() const {
    return m_market;
}

int BingWallpaperSetter::pastLimit() const {
    return m_pastLimit;
}

int BingWallpaperSetter::futureLimit() const {
    return m_futureLimit;
}

void BingWallpaperSetter::applyBrowserHeaders(QNetworkRequest &request) const {
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                      "(KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36");
    request.setRawHeader("Accept-Language", m_market.toUtf8() + ",q=0.9,en;q=0.8");
    request.setRawHeader("Referer", "https://www.bing.com/");
}

// ===================== 目录与设置 =====================
void BingWallpaperSetter::setupWallpaperDirectory() {
    QString picturesPath = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    m_defaultWallpaperDir = picturesPath + "/BingWallpapers";
    if (m_wallpaperDir.isEmpty()) {
        m_wallpaperDir = m_defaultWallpaperDir;
    }
    QDir dir;
    if (!dir.exists(m_wallpaperDir)) {
        dir.mkpath(m_wallpaperDir);
        qDebug() << "创建壁纸目录:" << m_wallpaperDir;
    }
}

void BingWallpaperSetter::loadSettings() {
    QSettings settings("BingWallpaper", "Settings");
    QString customDir = settings.value("wallpaperDirectory", "").toString();
    if (!customDir.isEmpty() && QDir(customDir).exists()) {
        m_wallpaperDir = customDir;
        m_isCustomDirectory = true;
        qDebug() << "加载自定义壁纸目录:" << m_wallpaperDir;
    }
    QString savedMarket = settings.value("market", "zh-CN").toString();
    if (!savedMarket.isEmpty()) {
        m_market = savedMarket;
    }
}

void BingWallpaperSetter::saveSettings() {
    QSettings settings("BingWallpaper", "Settings");
    if (m_isCustomDirectory) {
        settings.setValue("wallpaperDirectory", m_wallpaperDir);
    } else {
        settings.remove("wallpaperDirectory");
    }
    settings.setValue("market", m_market);
}

void BingWallpaperSetter::setWallpaperDirectory(const QString &directory) {
    if (directory.isEmpty() || !QDir(directory).exists()) {
        qDebug() << "无效的目录:" << directory;
        return;
    }
    m_wallpaperDir = directory;
    m_isCustomDirectory = (directory != m_defaultWallpaperDir);
    QDir dir;
    if (!dir.exists(m_wallpaperDir)) {
        dir.mkpath(m_wallpaperDir);
    }
    saveSettings();
    qDebug() << "壁纸目录已设置为:" << m_wallpaperDir;
}

bool BingWallpaperSetter::isCustomDirectory() const {
    return m_isCustomDirectory;
}

// ===================== 主流程 =====================
// 带符号的时间轴偏移：
//   offset == 0   当天（来自 MediaContents）
//   offset  > 0   向过去翻（来自 MediaContents，越大越早）
//   offset  < 0   向未来翻（来自 PreloadMediaContents，越小越晚，最多 -7）
// 界面按钮：上一张(按钮=-1) => 过去方向(offset+1)
//           下一张(按钮= 1) => 未来方向(offset-1)
void BingWallpaperSetter::downloadAndSetWallpaper(int button) {
    emit downloadStarted();
    qDebug() << "正在获取Bing壁纸信息... Market:" << m_market;

    if (button == -1) {
        m_currentOffset += 1;      // 上一张：更早
    } else if (button == 1) {
        m_currentOffset -= 1;      // 下一张：更晚（未来）
    } else {
        m_currentOffset = 0;       // 立即更新：回到当天
    }

    // 钳制：先按默认边界，缓存加载后会被真实边界覆盖
    if (m_currentOffset > m_pastLimit)   m_currentOffset = m_pastLimit;
    if (m_currentOffset < m_futureLimit) m_currentOffset = m_futureLimit;

    // 已缓存当前市场列表则本地直接切换，否则拉取一次统一接口
    if (m_cacheMarket == m_market && !m_mediaList.isEmpty()) {
        qDebug() << "使用已缓存的壁纸列表, offset:" << m_currentOffset;
        selectFromCache();
    } else {
        QNetworkRequest request;
        QString url = m_apiUrl.arg(m_market);
        qDebug() << "请求URL(统一接口):" << url;
        request.setUrl(QUrl(url));
        applyBrowserHeaders(request);
        m_currentReply = m_networkManager->get(request);
        connect(m_currentReply, &QNetworkReply::finished,
                this, &BingWallpaperSetter::onApiReplyFinished);
    }
}

// 当天日期字符串 yyyyMMdd
QString BingWallpaperSetter::todayString() {
    return QDate::currentDate().toString("yyyyMMdd");
}

// 在列表中按 Ssd 查找指定日期，返回下标；未找到返回 -1
int BingWallpaperSetter::indexOfDate(const QJsonArray &list, const QString &ssd) {
    for (int i = 0; i < list.size(); ++i) {
        if (list[i].toObject()["Ssd"].toString() == ssd) {
            return i;
        }
    }
    return -1;
}

// 由列表条目构造 4K(UHD) 下载直链
QString BingWallpaperSetter::buildUhdUrl(const QJsonObject &entry) {
    // 首选：Name + Market + Hash 拼出确定的 UHD 直链（实测可下载 3840x2160）
    QString name   = entry["Name"].toString();
    QString market = entry["Market"].toString();
    QString hash   = entry["Hash"].toString();
    if (!name.isEmpty() && !market.isEmpty() && !hash.isEmpty()) {
        return QString("https://www.bing.com/th?id=OHR.%1_%2%3_UHD.jpg")
                   .arg(name).arg(market).arg(hash);
    }
    // 兜底：用 Image.Wallpaper（相对路径）或 Image.Url，把分辨率替换为 UHD
    QJsonObject img = entry["ImageContent"].toObject()["Image"].toObject();
    QString wp = img["Wallpaper"].toString();
    if (wp.startsWith("/")) {
        wp = "https://www.bing.com" + wp;
    }
    if (wp.isEmpty()) {
        wp = img["Url"].toString();
    }
    wp.replace(QRegularExpression("\\d+x\\d+(\\.\\w+)?"), "UHD.jpg");
    return wp;
}

// 从已缓存列表按 offset 选图：按目标日期的 Ssd 匹配
void BingWallpaperSetter::selectFromCache() {
    if (m_mediaList.isEmpty()) {
        emit downloadFinished(false, "壁纸列表为空", m_currentOffset);
        return;
    }

    // 目标日期 = 当天 + offset（offset 为负即未来，为正即过去）
    QDate target = QDate::currentDate().addDays(-m_currentOffset);  // +offset=过去(更早), -offset=未来(更晚)
    QString ssd  = target.toString("yyyyMMdd");

    const QJsonArray *list = nullptr;
    int idx = -1;
    if (m_currentOffset >= 0) {
        // 当天及以前：MediaContents
        list = &m_mediaList;
        idx  = indexOfDate(m_mediaList, ssd);
        if (idx < 0) {
            idx = m_currentOffset;                 // 兜底：按下标
            if (idx >= m_mediaList.size()) idx = m_mediaList.size() - 1;
        }
    } else {
        // 未来：PreloadMediaContents
        list = &m_preloadList;
        idx  = indexOfDate(m_preloadList, ssd);
        if (idx < 0) {
            // 未来列表可能未按同一基准排序，退化为按下标（-offset 距今天数）
            int daysAhead = -m_currentOffset;      // 1..7
            int guess = m_preloadList.size() - daysAhead; // 假定按日期降序：最远在前
            if (guess < 0) guess = 0;
            if (guess >= m_preloadList.size()) guess = m_preloadList.size() - 1;
            idx = guess;
        }
    }

    if (!list || idx < 0 || idx >= list->size()) {
        emit downloadFinished(false, "未找到对应日期的壁纸", m_currentOffset);
        return;
    }

    QJsonObject entry = (*list)[idx].toObject();
    QJsonObject ic    = entry["ImageContent"].toObject();

    QString imageUrl = buildUhdUrl(entry);
    QString imageDate = entry["Ssd"].toString();
    QString imageHeadline = ic["Headline"].toString();   // Headline
    QString imageTitle    = ic["Title"].toString();      // Title
    QString imageCopyright = ic["Copyright"].toString();

    if (imageUrl.isEmpty()) {
        emit downloadFinished(false, "缓存项缺少下载地址", m_currentOffset);
        return;
    }

    qDebug() << "命中日期:" << imageDate << "Headline:" << imageHeadline << "Title:" << imageTitle;
    // 文件名用 Headline（更适合做文件名），版权单独清洗
    downloadImage(imageUrl, imageDate, imageHeadline, imageTitle);
    Q_UNUSED(imageTitle);
}

QString BingWallpaperSetter::sanitizeFileNamePart(const QString &text) {
    QStringList cr = text.split('(');
    QString imageCopyright = cr[0].replace(QChar(0xFF0C), '_').remove(' ');
    return imageCopyright;
}

// ===================== API 响应 =====================
void BingWallpaperSetter::onApiReplyFinished() {
    if (!m_currentReply) return;

    if (m_currentReply->error() != QNetworkReply::NoError) {
        QString errorMsg = "API请求失败: " + m_currentReply->errorString();
        qDebug() << errorMsg;
        emit downloadFinished(false, errorMsg, m_currentOffset);
        m_currentReply->deleteLater();
        m_currentReply = nullptr;
        return;
    }

    QByteArray data = m_currentReply->readAll();
    m_currentReply->deleteLater();
    m_currentReply = nullptr;

    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) {
        emit downloadFinished(false, "解析API响应失败", m_currentOffset);
        return;
    }

    QJsonObject obj = doc.object();
    QJsonArray media   = obj["MediaContents"].toArray();
    QJsonArray preload = obj["PreloadMediaContents"].toArray();

    if (media.isEmpty()) {
        emit downloadFinished(false, "未找到壁纸信息(MediaContents为空)", m_currentOffset);
        return;
    }

    // 缓存两个列表并记录所属市场
    m_mediaList   = media;
    m_preloadList = preload;
    m_cacheMarket = m_market;

    // 用真实数据刷新可翻范围
    m_pastLimit   = m_mediaList.size() - 1;   // index0=当天，其余为过去
    m_futureLimit = -qMax(1, m_preloadList.size()); // 未来天数
    // 刷新后再次钳制当前 offset
    if (m_currentOffset > m_pastLimit)   m_currentOffset = m_pastLimit;
    if (m_currentOffset < m_futureLimit) m_currentOffset = m_futureLimit;

    qDebug() << "已缓存统一接口壁纸: 当天及以前" << m_mediaList.size()
             << "张, 未来" << m_preloadList.size() << "张";

    selectFromCache();
}

// ===================== 统一图片下载入口 =====================
void BingWallpaperSetter::downloadImage(const QString &imageUrl, const QString &imageDate,
                                        const QString &imageTitle, const QString &imageCopyright) {
    QString safeCopyright = sanitizeFileNamePart(imageCopyright);
    if (safeCopyright.isEmpty()) {
        safeCopyright = QString::number(QDateTime::currentMSecsSinceEpoch());
    }
    // 文件名带市场，避免不同国家同名互相覆盖
    QString filename = QString("bing_wallpaper_%1_%2_%3_%4.jpg")
                           .arg(m_market).arg(imageDate).arg(imageTitle).arg(safeCopyright);
    m_currentWallpaperPath = m_wallpaperDir + "/" + filename;

    if (QFile::exists(m_currentWallpaperPath)) {
        qDebug() << "该壁纸已存在:" << m_currentWallpaperPath;
        if (setWallpaper(m_currentWallpaperPath)) {
            emit wallpaperSet(m_currentWallpaperPath);
            emit downloadFinished(true, "壁纸已设置（使用缓存）", m_currentOffset);
        } else {
            emit downloadFinished(false, "设置壁纸失败", m_currentOffset);
        }
        return;
    }

    qDebug() << "正在下载壁纸:" << imageUrl;
    QNetworkRequest request;
    request.setUrl(QUrl(imageUrl));
    applyBrowserHeaders(request);
    m_currentReply = m_networkManager->get(request);
    connect(m_currentReply, &QNetworkReply::finished,
            this, &BingWallpaperSetter::onImageDownloadFinished);
    connect(m_currentReply, &QNetworkReply::downloadProgress,
            this, &BingWallpaperSetter::onDownloadProgress);
}

void BingWallpaperSetter::onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal) {
    if (bytesTotal > 0) {
        int percentage = (bytesReceived * 100) / bytesTotal;
        emit downloadProgress(percentage);
    }
}

void BingWallpaperSetter::onImageDownloadFinished() {
    if (!m_currentReply) return;

    if (m_currentReply->error() != QNetworkReply::NoError) {
        QString errorMsg = "壁纸下载失败: " + m_currentReply->errorString();
        qDebug() << errorMsg;
        emit downloadFinished(false, errorMsg, m_currentOffset);
        m_currentReply->deleteLater();
        m_currentReply = nullptr;
        return;
    }

    QByteArray imageData = m_currentReply->readAll();
    m_currentReply->deleteLater();
    m_currentReply = nullptr;

    qDebug() << "壁纸将保存到:" << m_currentWallpaperPath;
    QFile file(m_currentWallpaperPath);
    if (!file.open(QIODevice::WriteOnly)) {
        emit downloadFinished(false, "保存壁纸失败", m_currentOffset);
        return;
    }
    file.write(imageData);
    file.close();
    qDebug() << "壁纸已保存到:" << m_currentWallpaperPath;

    if (setWallpaper(m_currentWallpaperPath)) {
        emit wallpaperSet(m_currentWallpaperPath);
        emit downloadFinished(true, "壁纸下载并设置成功！", m_currentOffset);
    } else {
        emit downloadFinished(false, "壁纸下载成功但设置失败", m_currentOffset);
    }
}

// ===================== 其余部分保持原样 =====================
void BingWallpaperSetter::cleanupOldWallpapers(int keepDays) {
    QDir dir(m_wallpaperDir);
    QStringList filters;
    filters << "bing_wallpaper_*.jpg";
    QFileInfoList fileList = dir.entryInfoList(filters, QDir::Files, QDir::Name);
    if (fileList.size() > keepDays) {
        for (int i = 0; i < fileList.size() - keepDays; ++i) {
            QFile::remove(fileList[i].absoluteFilePath());
            qDebug() << "已删除旧壁纸:" << fileList[i].fileName();
        }
    }
}

QString BingWallpaperSetter::detectDesktopEnvironment() {
    QString desktop = qEnvironmentVariable("XDG_CURRENT_DESKTOP").toLower();
    if (desktop.contains("gnome") || desktop.contains("ubuntu")) {
        return "gnome";
    } else if (desktop.contains("kde") || desktop.contains("plasma")) {
        return "kde";
    } else if (desktop.contains("ukui")) {
        return "ukui";
    }
    return "unknown";
}

bool BingWallpaperSetter::setWallpaperGnome(const QString &imagePath) {
    QString fileUri = "file://" + imagePath;
    QProcess process;
    process.start("gsettings", QStringList() << "set" << "org.gnome.desktop.background"
                  << "picture-uri" << fileUri);
    if (!process.waitForFinished(3000) || process.exitCode() != 0) {
        qDebug() << "设置picture-uri失败";
        return false;
    }
    process.start("gsettings", QStringList() << "set" << "org.gnome.desktop.background"
                  << "picture-uri-dark" << fileUri);
    if (!process.waitForFinished(3000) || process.exitCode() != 0) {
        qDebug() << "设置picture-uri-dark失败";
    }
    process.start("gsettings", QStringList() << "set" << "org.gnome.desktop.background"
                  << "picture-options" << "zoom");
    if (!process.waitForFinished(3000) || process.exitCode() != 0) {
        qDebug() << "设置picture-options失败";
    }
    qDebug() << "GNOME壁纸设置成功";
    return true;
}

bool BingWallpaperSetter::setWallpaperUkui(const QString &imagePath) {
    QProcess process;
    process.start("gsettings", QStringList() << "set" << "org.mate.background"
                  << "picture-filename" << imagePath);
    if (!process.waitForFinished(-1) || process.exitCode() != 0) {
        qDebug() << "设置picture-filename失败";
        return false;
    }
    process.start("gsettings", QStringList() << "set" << "org.mate.background"
                  << "picture-options" << "zoom");
    if (!process.waitForFinished(-1) || process.exitCode() != 0) {
        qDebug() << "设置picture-options失败";
    }
    qDebug() << "UKUI壁纸设置成功";
    return true;
}

bool BingWallpaperSetter::setWallpaperKde(const QString &imagePath) {
    QString script = QString(R"(var allDesktops = desktops();
for (i=0; i<allDesktops.length; i++) {
    d = allDesktops[i];
    d.wallpaperPlugin = "org.kde.image";
    d.currentConfigGroup = Array("Wallpaper", "org.kde.image", "General");
    d.writeConfig("Image", "file://%1");
})").arg(imagePath);
    QProcess process;
    process.start("qdbus", QStringList() << "org.kde.plasmashell" << "/PlasmaShell"
                  << "org.kde.PlasmaShell.evaluateScript" << script);
    if (!process.waitForFinished(5000) || process.exitCode() != 0) {
        qDebug() << "设置KDE壁纸失败";
        return false;
    }
    qDebug() << "KDE壁纸设置成功";
    return true;
}

bool BingWallpaperSetter::setWallpaper(const QString &imagePath) {
    if (!QFile::exists(imagePath)) {
        qDebug() << "壁纸文件不存在:" << imagePath;
        return false;
    }
    QString desktop = detectDesktopEnvironment();
    qDebug() << "检测到桌面环境:" << desktop;
    if (desktop == "gnome") {
        return setWallpaperGnome(imagePath);
    } else if (desktop == "kde") {
        return setWallpaperKde(imagePath);
    } else if (desktop == "ukui") {
        return setWallpaperUkui(imagePath);
    } else {
        qDebug() << "未知桌面环境，尝试使用GNOME方法...";
        return setWallpaperGnome(imagePath);
    }
}

QString BingWallpaperSetter::getCurrentWallpaperPath() const {
    return m_currentWallpaperPath;
}

QString BingWallpaperSetter::getWallpaperDirectory() const {
    return m_wallpaperDir;
}
