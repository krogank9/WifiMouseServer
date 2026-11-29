#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "encryptutils.h"
#include <QTimer>
#include <QPainter>
#include <QtNetwork/QNetworkInterface>
#include <QSettings>
#include <QCryptographicHash>
#include <QMessageBox>
#include <QCloseEvent>
#include <QSignalBlocker>
#include "fakeinput.h"
#include "autostart.h"

MainWindow::MainWindow(bool startMinimized, QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow),
    programIcon(new QIcon(":/images/icon64.png"))
{
    ui->setupUi(this);

    setPasswordDialog = new SetPasswordDialog(this);
    helpIpDialog = new HelpIpDialog(this);

    loadSettings();

    this->setWindowIcon(*programIcon);
    this->setFixedSize(this->geometry().width(),this->geometry().height());

    this->setWindowFlags(Qt::Dialog);
    this->setWindowFlag(Qt::WindowContextHelpButtonHint, false);

    rotatingSquare = new RotatingSquare(0, 0, 0, this->width()/7, 35, 35, 35);
    loadSvgs();
    startSvgAnimation();

    updateServerIp();

    createActions();
    createTrayIcon();

    // Without a system tray there'd be no way to get the window back
    if(!QSystemTrayIcon::isSystemTrayAvailable()
    || (!startMinimized && !ui->startMinimizedCheck->isChecked()))
        this->show();
}

MainWindow::~MainWindow()
{
    delete rotatingSquare;
    delete ui;
    delete programIcon;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    saveSettings();
    QMainWindow::closeEvent(event);
}

void MainWindow::loadSettings()
{
    // Stored per-user under organization "WifiMouse", application "WifiMouseServer"
    QSettings settings("WifiMouse", "WifiMouseServer");
    // Older versions passed "WifiMouse" as a file/registry path, which isn't
    // writable on Windows (settings were never saved). Read it as a fallback.
    QSettings oldSettings("WifiMouse", QSettings::NativeFormat);
    serverPassword = settings.value("pass", oldSettings.value("pass","")).toByteArray();
    if(serverPassword.length() != 16)
        serverPassword = EncryptUtils::makeHash16("");
    ui->startMinimizedCheck->setChecked(
        settings.value("startMinimized", oldSettings.value("startMinimized", false)).toBool() );
}

void MainWindow::saveSettings()
{
    QSettings settings("WifiMouse", "WifiMouseServer");
    settings.setValue("pass", serverPassword);
    settings.setValue("startMinimized", ui->startMinimizedCheck->isChecked());
}

QByteArray MainWindow::getPassword()
{
    return serverPassword;
}

void MainWindow::setPassword(QString newPassword)
{
    // Store password as 16 length hash ready to be used as AES key
    serverPassword = EncryptUtils::makeHash16(newPassword.toUtf8());
    saveSettings();
}

void MainWindow::setClientIp(QString ip)
{
    clientIpAction->setText(ip);

    if(ip == "Not connected" && statusWidget->getRenderer() == connectedSvg)
        statusWidget->setRenderer(listening1Svg);
    else if(ip != "Not connected")
        statusWidget->setRenderer(connectedSvg);
}

void MainWindow::updateServerIp()
{
    // The server listens on every address; show the one a phone is most
    // likely to reach (real network adapter before docker/VM/VPN ones).
    QStringList addresses = HelpIpDialog::localIpv4Addresses();
    if(!addresses.isEmpty())
        ui->serverIpLabel->setText("Server IP: "+addresses.first());
}

void MainWindow::paintEvent(QPaintEvent *event)
{
    QPainter p(this);
    p.translate(rotatingSquare->x, rotatingSquare->y);
    p.rotate(rotatingSquare->rotation);
    logoSvg->render(&p, QRectF(rotatingSquare->size/-2,rotatingSquare->size/-2,rotatingSquare->size,rotatingSquare->size));
}

void MainWindow::loadSvgs()
{
    listening1Svg = new QSvgRenderer(this); listening1Svg->load((QString)":/images/listening1.svg");
    listening2Svg = new QSvgRenderer(this); listening2Svg->load((QString)":/images/listening2.svg");
    listening3Svg = new QSvgRenderer(this); listening3Svg->load((QString)":/images/listening3.svg");
    logoSvg = new QSvgRenderer(this); logoSvg->load((QString)":/images/logo.svg");
    connectedSvg = new QSvgRenderer(this); connectedSvg->load((QString)":/images/connected.svg");
    statusWidget = new FixedSvgWidget(this);
    statusWidget->setRenderer(listening3Svg);

    statusWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    ui->statusLayout->addWidget(statusWidget);
}

void MainWindow::updateListeningAnimation()
{
    if(this->isVisible() == false)
        return;

    if(statusWidget->getRenderer() == listening1Svg)
        statusWidget->setRenderer(listening2Svg);
    else if(statusWidget->getRenderer() == listening2Svg)
        statusWidget->setRenderer(listening3Svg);
    else if(statusWidget->getRenderer() == listening3Svg)
        statusWidget->setRenderer(listening1Svg);

    statusWidget->repaint();

    updateServerIp();
}

void MainWindow::updateLogoAnimation()
{
    if(this->isVisible() == false)
        return;

    rotatingSquare->update(this->width(), this->height());
    this->repaint();
}

void MainWindow::startSvgAnimation()
{
    QTimer *listeningTimer = new QTimer(this);
    connect(listeningTimer, SIGNAL(timeout()), this, SLOT(updateListeningAnimation()));
    listeningTimer->start(1500);

    QTimer *logoTimer = new QTimer(this);
    connect(logoTimer, SIGNAL(timeout()), this, SLOT(updateLogoAnimation()));
    logoTimer->start(15);
}

void MainWindow::clickMaximized()
{
    this->show();
    this->raise();
}

void MainWindow::clickMinimized()
{
    this->hide();
}

void MainWindow::clickQuit()
{
    this->close();
}

void MainWindow::clickSetPassword()
{
    if(!setPasswordDialog->isVisible())
        setPasswordDialog->show();
}

void MainWindow::clickIpHelper()
{
    helpIpDialog->show();
}

void MainWindow::createActions()
{
    quitAction = new QAction(tr("Quit"),this);
    connect(quitAction, SIGNAL(triggered()), this, SLOT(clickQuit()));
    connect(ui->minimizeButton, SIGNAL(released()), this, SLOT(clickMinimized()));

    maximizeAction = new QAction(tr("Maximize"),this);
    connect(maximizeAction, SIGNAL(triggered()), this, SLOT(clickMaximized()));

    passwordAction = new QAction(tr("Set password"),this);
    connect(passwordAction, SIGNAL(triggered()), this, SLOT(clickSetPassword()));
    connect(ui->passwordButton, SIGNAL(released()), this, SLOT(clickSetPassword()));

    connect(ui->startMinimizedCheck, SIGNAL(released()), this, SLOT(saveSettings()));

    // The startup entry itself is the setting, so it's read back rather than saved
    ui->runAtStartupCheck->setChecked(AutoStart::isEnabled());
    // toggled (not clicked) so keyboard and accessibility tools work too
    connect(ui->runAtStartupCheck, &QCheckBox::toggled, this, [this](bool checked) {
        if(!AutoStart::setEnabled(checked)) {
            {
                QSignalBlocker blocker(ui->runAtStartupCheck);
                ui->runAtStartupCheck->setChecked(AutoStart::isEnabled());
            }
            QMessageBox::warning(this, "WifiMouseServer", "Couldn't change the run at startup setting.");
        }
    });

    connect(ui->helpButton, SIGNAL(released()), this, SLOT(clickIpHelper()));

    clientTitleAction = new QAction("Client IP", this);
    clientTitleAction->setEnabled(false);
    clientIpAction = new QAction("Not connected", this);
}

void MainWindow::trayIconActivated(QSystemTrayIcon::ActivationReason reason)
{
#ifndef Q_OS_MAC // on mac a click already opens the tray menu
    if(reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick)
        clickMaximized();
#else
    Q_UNUSED(reason);
#endif
}

void MainWindow::createTrayIcon()
{
    trayIcon = new QSystemTrayIcon(this);
    trayIcon->setIcon(*programIcon);
    trayIcon->show();

    trayIconMenu = new QMenu(this);
    trayIconMenu->addAction(clientTitleAction);
    trayIconMenu->addAction(clientIpAction);
    trayIconMenu->addSeparator();
    trayIconMenu->addAction(passwordAction);
    trayIconMenu->addAction(maximizeAction);
    trayIconMenu->addAction(quitAction);
    trayIcon->setContextMenu(trayIconMenu);

    connect(trayIcon, &QSystemTrayIcon::activated, this, &MainWindow::trayIconActivated);
}
