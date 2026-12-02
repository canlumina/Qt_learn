#include "udpdemo.h"
#include <QHBoxLayout>
#include <QHostAddress>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QUdpSocket>
#include <QVBoxLayout>

UdpDemo::UdpDemo(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("09 UDP：绑定两个本机端点，发送一条就是一个数据报；不保证交付与顺序。"), this));
    auto *row = new QHBoxLayout;
    auto *bind = new QPushButton(tr("绑定本机端点"), this);
    auto *send = new QPushButton(tr("发送数据报"), this);
    send->setEnabled(false);
    row->addWidget(bind);
    row->addWidget(send);
    layout->addLayout(row);
    message = new QLineEdit(tr("你好，UDP"), this);
    message->setMaxLength(1000);
    status = new QLabel(tr("尚未绑定。"), this);
    log = new QPlainTextEdit(this);
    log->setReadOnly(true);
    log->setMaximumBlockCount(300);
    layout->addWidget(message);
    layout->addWidget(status);
    layout->addWidget(log, 1);
    sender = new QUdpSocket(this);
    receiver = new QUdpSocket(this);
    connect(bind, &QPushButton::clicked, this, [this, send] {
        sender->close(); receiver->close();
        const bool ok = sender->bind(QHostAddress(QHostAddress::LocalHost), quint16(0))
            && receiver->bind(QHostAddress(QHostAddress::LocalHost), quint16(0));
        send->setEnabled(ok);
        if (!ok) { status->setText(tr("绑定失败：%1 / %2").arg(sender->errorString(), receiver->errorString())); sender->close(); receiver->close(); }
        else status->setText(tr("发送端 %1 → 接收端 %2").arg(sender->localPort()).arg(receiver->localPort()));
    });
    connect(send, &QPushButton::clicked, this, [this] {
        const QByteArray bytes = message->text().toUtf8();
        if (sender->writeDatagram(bytes, QHostAddress::LocalHost, receiver->localPort()) != bytes.size())
            status->setText(tr("发送失败：%1").arg(sender->errorString()));
    });
    connect(receiver, &QUdpSocket::readyRead, this, [this] { receive(receiver); });
}

void UdpDemo::receive(QUdpSocket *socket)
{
    while (socket->hasPendingDatagrams()) {
        QByteArray bytes;
        bytes.resize(int(qMin<qint64>(socket->pendingDatagramSize(), 4096)));
        QHostAddress address;
        quint16 port = 0;
        const qint64 read = socket->readDatagram(bytes.data(), bytes.size(), &address, &port);
        if (read < 0) { status->setText(socket->errorString()); return; }
        bytes.resize(int(read));
        log->appendPlainText(tr("来自 %1:%2，%3 字节：%4").arg(address.toString()).arg(port).arg(read).arg(QString::fromUtf8(bytes)));
    }
}
