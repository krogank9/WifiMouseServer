#include "helpipdialog.h"
#include "ui_helpipdialog.h"
#include <QCloseEvent>
#include <QHostAddress>
#include <QNetworkInterface>
#include <QUdpSocket>

HelpIpDialog::HelpIpDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::HelpIpDialog)
{
    ui->setupUi(this);
    this->setWindowFlags(Qt::Dialog | Qt::WindowTitleHint);
}

HelpIpDialog::~HelpIpDialog()
{
    delete ui;
}

void HelpIpDialog::accept()
{
    this->hide();
}

void HelpIpDialog::closeEvent(QCloseEvent *event)
{
    event->ignore();
    this->hide();
}

// Adapters created by docker, virtual machines, VPNs etc. are listed after
// real network adapters, since the phone can't reach the PC through them.
static bool isVirtualInterface(const QNetworkInterface &iface)
{
    static const char *virtualNames[] = {
        "docker", "veth", "br-", "virbr", "vmnet", "vbox", "virtualbox",
        "vmware", "vethernet", "hyper-v", "wsl", "tun", "tap", "zt", "tailscale"
    };
    QString name = (iface.name() + " " + iface.humanReadableName()).toLower();
    for(const char *virtualName : virtualNames)
        if(name.contains(virtualName))
            return true;
    return false;
}

QStringList HelpIpDialog::localIpv4Addresses()
{
    QStringList real, other;
    foreach (const QNetworkInterface &iface, QNetworkInterface::allInterfaces()) {
        QNetworkInterface::InterfaceFlags flags = iface.flags();
        if(!(flags & QNetworkInterface::IsUp) || !(flags & QNetworkInterface::IsRunning)
           || (flags & QNetworkInterface::IsLoopBack))
            continue;
        foreach (const QNetworkAddressEntry &entry, iface.addressEntries()) {
            QHostAddress address = entry.ip();
            if(address.protocol() != QAbstractSocket::IPv4Protocol || address.isLoopback())
                continue;
            // 169.254.x.x: adapter is up but never got an address
            bool linkLocal = address.isInSubnet(QHostAddress("169.254.0.0"), 16);
            if(isVirtualInterface(iface) || linkLocal)
                other.append(address.toString());
            else
                real.append(address.toString());
        }
    }

    // With several real adapters, put the one the OS routes normal outbound
    // traffic through first. "Connecting" a UDP socket sends no packets, it
    // only makes the OS pick a local address. (idea from AngleNaris' fork)
    QUdpSocket routeProbe;
    routeProbe.connectToHost(QHostAddress("8.8.8.8"), 53);
    if(routeProbe.waitForConnected(250)) {
        QString routed = routeProbe.localAddress().toString();
        if(real.removeAll(routed) > 0)
            real.prepend(routed);
    }

    return real + other;
}

void HelpIpDialog::show()
{
    QDialog::show();
    QString ips = "All iPv4 addresses:<br/><b>";
    foreach (const QString &address, localIpv4Addresses())
        ips += address + "<br/>";
    ips += "</b>";
    ui->help_ip_label->setText(ips);
    this->setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
    this->adjustSize();
    this->setFixedSize(this->geometry().width(),this->geometry().height());
}
