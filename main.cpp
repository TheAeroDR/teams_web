#include <QApplication>
#include <QWebEngineView>
#include <QWebEngineProfile>
#include <QWebEnginePage>
#include <QWebEngineNotification>
#include <QDir>
#include <QFile>
#include <QIcon>
#include <QStandardPaths>
#include <QWebEngineDownloadRequest>
#include <QDebug>
#include <QFileInfo>
#include <QSystemTrayIcon>
#include <QWebChannel>
#include <QObject>
#include <QMenu>
#include <QCloseEvent>
#include <QDBusInterface>
#include <QDBusConnection>
#include <QDateTime>
#include <QVariantMap>
#include <QList>
#include <QDesktopServices>
#include <memory>

class MSTeamsPage : public QWebEnginePage {
    Q_OBJECT
    public:
        MSTeamsPage(QWebEngineProfile *profile, QObject *parent = nullptr)
            : QWebEnginePage(profile, parent) {
            connect(this, &QWebEnginePage::featurePermissionRequested,
                    this, &MSTeamsPage::handleFeaturePermissionRequested);
            connect(this, &QWebEnginePage::loadFinished,
                    this, &MSTeamsPage::onPageLoaded);
        }

    private Q_SLOTS:
        void onPageLoaded(bool ok) {
            if (!ok) return;
            // Inject JavaScript to intercept external links
            QString script = R"(
                document.addEventListener('click', function(e) {
                    let link = e.target.closest('a[href]');
                    if (link && link.href && link.href.match(/^https?:\/\//) && 
                        !link.href.includes('teams.microsoft.com') && 
                        !link.href.includes('teams-test.microsoft.com')) {
                        e.preventDefault();
                        e.stopPropagation();
                        document.location = 'teamsexternalurl:' + link.href;
                        return false;
                    }
                }, true);
            )";
            runJavaScript(script);
        }

        void handleFeaturePermissionRequested(
        const QUrl &securityOrigin,
        QWebEnginePage::Feature feature)
    {
        switch (feature) {
            case QWebEnginePage::Notifications:
            case QWebEnginePage::MediaAudioCapture:
            case QWebEnginePage::MediaVideoCapture:
            case QWebEnginePage::MediaAudioVideoCapture:
            case QWebEnginePage::DesktopVideoCapture:
            case QWebEnginePage::DesktopAudioVideoCapture:
                setFeaturePermission(securityOrigin, feature, PermissionGrantedByUser);
                break;
            default:
                setFeaturePermission(securityOrigin, feature, PermissionDeniedByUser);
        }
    }

protected:
    bool acceptNavigationRequest(const QUrl &url, NavigationType type, bool isMainFrame) override {
        // Handle custom scheme for external URLs
        if (url.scheme() == "teamsexternalurl") {
            QString externalUrl = url.toString().mid(17); // Remove "teamsexternalurl:" prefix
            QDesktopServices::openUrl(QUrl(externalUrl));
            return false;
        }
        return QWebEnginePage::acceptNavigationRequest(url, type, isMainFrame);
    }
};

class MSTeamsView : public QWebEngineView {
    Q_OBJECT
public:
    explicit MSTeamsView(QWidget* parent = nullptr) : QWebEngineView(parent) {}

protected:
    void closeEvent(QCloseEvent* event) override {
        this->hide();       // hide instead of quitting
        event->ignore();    // prevent app from exiting
    }
};

// Notification bridge for managing desktop notifications
class NotificationBridge : public QObject {
    Q_OBJECT
public:
    explicit NotificationBridge(QObject* parent = nullptr) 
        : QObject(parent), nextNotificationId(1) {}

    void handleNotification(QWebEngineNotification* notification) {
        if (!notification) return;

        QString title = notification->title();
        QString message = notification->message();
        uint currentId = nextNotificationId++;

        // Store in history
        NotificationRecord record;
        record.id = currentId;
        record.title = title;
        record.message = message;
        record.timestamp = QDateTime::currentDateTime();
        notificationHistory.append(record);

        // Show system tray notification
        if (trayIcon) {
            trayIcon->showMessage(title, message, QSystemTrayIcon::Information, 5000);
        }

        // Show D-Bus desktop notification (freedesktop.org standard)
        //showDesktopNotification(title, message, currentId);

        // Show web notification
        notification->show();
        
        // Clean up the notification object
        notification->deleteLater();
    }

    void setTrayIcon(QSystemTrayIcon* icon) {
        trayIcon = icon;
    }

    void setMainWindow(QWebEngineView* window) {
        mainWindow = window;
    }

private:
    struct NotificationRecord {
        uint id;
        QString title;
        QString message;
        QDateTime timestamp;
    };

    void showDesktopNotification(const QString& title, const QString& message, uint id) {
        QDBusInterface notificationInterface(
            "org.freedesktop.Notifications",
            "/org/freedesktop/Notifications",
            "org.freedesktop.Notifications",
            QDBusConnection::sessionBus()
        );

        if (!notificationInterface.isValid()) {
            qWarning() << "D-Bus notification service not available";
            return;
        }

        // Prepare notification arguments
        QVariantList args;
        args << "MSTeams";                  // app_name
        args << id;                          // replaces_id
        args << "MSTeams";                  // app_icon
        args << title;                       // summary
        args << message;                     // body
        args << QStringList();               // actions
        
        QVariantMap hints;
        hints["urgency"] = QVariant(uint(1)); // medium urgency
        args << hints;
        args << 5000;                        // timeout in ms

        QDBusMessage reply = notificationInterface.callWithArgumentList(
            QDBus::NoBlock, "Notify", args
        );

        if (reply.type() == QDBusMessage::ErrorMessage) {
            qWarning() << "Failed to send D-Bus notification:" << reply.errorMessage();
        }
    }

    QSystemTrayIcon* trayIcon = nullptr;
    QWebEngineView* mainWindow = nullptr;
    QList<NotificationRecord> notificationHistory;
    uint nextNotificationId;
};

int main(int argc, char *argv[])
{
    qputenv("QTWEBENGINE_CHROMIUM_FLAGS", 
        "--force-dark-mode "
        "--enable-features=WebRtcHideLocalIpsWithMdns "
        "--enable-usermedia-screen-capturing"
    );

    QApplication app(argc, argv);

    // App icon (haha linux says no)
    QIcon icon(":/Teams.png");
    QIcon bwicon(":/Teams.png");
    app.setWindowIcon(icon);

    // Persistent profile
    QString dataPath = "/msteams-profile";

    QWebEngineProfile *profile = new QWebEngineProfile(dataPath, &app);
    profile->setPersistentCookiesPolicy( QWebEngineProfile::AllowPersistentCookies);
    profile->setHttpUserAgent("Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36");
    
    // Handle downloads
    QString downloadPath = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    profile->setDownloadPath(downloadPath);

    QObject::connect(profile, &QWebEngineProfile::downloadRequested, [profile](QWebEngineDownloadRequest* request){
        QString downloadDir = profile->downloadPath();
        QString fileName = request->suggestedFileName();
        QString filePath = QDir(downloadDir).filePath(fileName);
        
        int counter = 1;
        QFileInfo fi(fileName);
        while (QFile::exists(filePath)) {
            filePath = QDir(downloadDir).filePath(
                fi.completeBaseName() + "_" + QString::number(counter++) + "." + fi.suffix()
            );
        }


        request->setDownloadFileName(filePath);
        request->accept();
    });

    // Main window
    MSTeamsView view;
    MSTeamsPage* page = new MSTeamsPage(profile, &view);
    view.setPage(page);
    view.setUrl(QUrl("https://teams.microsoft.com/"));
    view.setWindowIcon(icon);
    view.resize(1100, 800);
    view.show();

    // System tray
    QSystemTrayIcon* tray = new QSystemTrayIcon(bwicon, &app);
    tray->show();
    QMenu* menu = new QMenu();
    menu->QObject::setParent(tray);
    menu->addAction("Open", [&view](){ view.show(); view.raise(); view.activateWindow(); });
    menu->addAction("Quit", &app, &QApplication::quit);
    tray->setContextMenu(menu);

    QObject::connect(tray, &QSystemTrayIcon::activated, [&view](QSystemTrayIcon::ActivationReason reason){
        if (reason == QSystemTrayIcon::DoubleClick) {
            view.show();
            view.raise();
            view.activateWindow();
        }
    });

    // Notification bridge - handles system tray and D-Bus desktop notifications
    NotificationBridge* notificationBridge = new NotificationBridge(&app);
    notificationBridge->setTrayIcon(tray);
    notificationBridge->setMainWindow(&view);

    profile->setNotificationPresenter([notificationBridge](std::unique_ptr<QWebEngineNotification> notification) {
        notificationBridge->handleNotification(notification.release());
    });

    return app.exec();
}

#include "main.moc"
