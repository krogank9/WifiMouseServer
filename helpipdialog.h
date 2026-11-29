#ifndef HELPIPDIALOG_H
#define HELPIPDIALOG_H

#include <QDialog>
#include <QStringList>

namespace Ui {
class HelpIpDialog;
}

class HelpIpDialog : public QDialog
{
    Q_OBJECT

public:
    explicit HelpIpDialog(QWidget *parent = 0);
    ~HelpIpDialog();

    void closeEvent(QCloseEvent *event);
    void show();

    // IPv4 addresses a phone could connect to, most likely one first.
    static QStringList localIpv4Addresses();

private:
    Ui::HelpIpDialog *ui;

private Q_SLOTS:
    void accept();
};

#endif // HELPIPDIALOG_H
