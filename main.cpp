#include "mainwindow.h"
#include "networkthread.h"
#include "runguard.h"
#include <QApplication>
#include <QDebug>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    RunGuard guard("WifiMouseServer");
    if( !guard.tryToRun() ) {
        QMessageBox error;
        error.setText("Another instance of WifiMouseServer is already running.");
        error.exec();
        return 0;
    }

    // "WifiMouseServer --start-minimized" starts in the tray, ex. for autostart
    MainWindow w(a.arguments().contains("--start-minimized"));
    NetworkThread networkThread;
    networkThread.mainWindow = &w;

    networkThread.start();
    int result = a.exec();

    networkThread.requestInterruption();
    networkThread.exit();
    networkThread.wait(2000);

    return result;
}
