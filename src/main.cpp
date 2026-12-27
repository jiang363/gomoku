#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QVBoxLayout>

#include "mainwindow.h"
#include "protocol.h"

// 启动前的模式选择对话框：选择“服务器（黑棋）”或“客户端（白棋）”，
// 以及落子超时秒数（便于演示/测试超时功能）。
static int showStartupDialog(Protocol::Role& role, QString& host, quint16& port,
                             int& moveTimeoutSec) {
    QDialog dlg;
    dlg.setWindowTitle(QStringLiteral("联机对弈五子棋 - 启动设置"));

    auto* layout = new QVBoxLayout(&dlg);
    auto* title = new QLabel(QStringLiteral("<b>请选择运行模式</b>"), &dlg);
    layout->addWidget(title);

    auto* form = new QFormLayout();
    auto* roleBox = new QComboBox(&dlg);
    roleBox->addItem(QStringLiteral("服务器（执黑棋，等待对方连接）"), int(Protocol::Role::Server));
    roleBox->addItem(QStringLiteral("客户端（执白棋，连接服务器）"), int(Protocol::Role::Client));
    form->addRow(QStringLiteral("模式："), roleBox);

    auto* hostEdit = new QLineEdit(QStringLiteral("127.0.0.1"), &dlg);
    form->addRow(QStringLiteral("服务器IP："), hostEdit);

    auto* portSpin = new QSpinBox(&dlg);
    portSpin->setRange(1, 65535);
    portSpin->setValue(8888);
    form->addRow(QStringLiteral("端口："), portSpin);

    auto* timeoutSpin = new QSpinBox(&dlg);
    timeoutSpin->setRange(10, 600);
    timeoutSpin->setValue(30);
    timeoutSpin->setSuffix(QStringLiteral(" 秒"));
    form->addRow(QStringLiteral("落子超时："), timeoutSpin);
    layout->addLayout(form);

    auto* hint = new QLabel(QStringLiteral("提示：本机测试时，可开两个程序实例，\n一个选服务器、另一个选客户端并连 127.0.0.1。"),
                            &dlg);
    hint->setStyleSheet(QStringLiteral("color: gray;"));
    layout->addWidget(hint);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    layout->addWidget(buttons);

    QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    // 切换角色时，客户端才需要填 IP（服务器端 IP 无意义，置灰提示即可）
    auto syncHost = [&]() {
        bool isClient = roleBox->currentData().toInt() == int(Protocol::Role::Client);
        hostEdit->setEnabled(isClient);
    };
    QObject::connect(roleBox, &QComboBox::currentIndexChanged, &dlg, syncHost);
    syncHost();

    if (dlg.exec() != QDialog::Accepted) {
        return 0;
    }

    role = Protocol::Role(roleBox->currentData().toInt());
    host = hostEdit->text().trimmed().isEmpty() ? QStringLiteral("127.0.0.1")
                                                : hostEdit->text().trimmed();
    port = quint16(portSpin->value());
    moveTimeoutSec = timeoutSpin->value();
    return 1;
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("联机对弈五子棋"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/app_icon.png")));

    Protocol::Role role = Protocol::Role::Server;
    QString host = QStringLiteral("127.0.0.1");
    quint16 port = 8888;
    int moveTimeoutSec = 180;

    if (!showStartupDialog(role, host, port, moveTimeoutSec)) {
        return 0; // 用户取消
    }

    MainWindow w(role, host, port, moveTimeoutSec);
    w.show();
    return app.exec();
}
