#include "mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    initUI();

    m_tcpServer = new QTcpServer(this);
    m_tcpSocket = nullptr;
    m_file = new QFile(this);
    m_isReceiving = false;
    m_bytesReceived = 0;
    m_bytesWritten = 0;

    initServer();

    connect(m_tcpServer, &QTcpServer::newConnection, this, &MainWindow::onNewConnection);
    connect(btnSelectFile, &QPushButton::clicked, this, &MainWindow::on_btnSelectFile_clicked);
    connect(btnSendFile, &QPushButton::clicked, this, &MainWindow::on_btnSendFile_clicked);
}

MainWindow::~MainWindow()
{
    if (m_tcpServer->isListening()) m_tcpServer->close();
    if (m_tcpSocket && m_tcpSocket->state() == QTcpSocket::ConnectedState) {
        m_tcpSocket->disconnectFromHost();
        m_tcpSocket->close();
    }
}

void MainWindow::initUI()
{
    this->setWindowTitle("跨平台文件传输工具 v1.0");
    this->setMinimumSize(500, 400);
    this->setStyleSheet("QMainWindow { background-color: #f0f0f0; }"
                        "QPushButton { height: 30px; font-size: 14px; }"
                        "QLineEdit { height: 30px; font-size: 14px; padding: 0 8px; }"
                        "QTextEdit { font-size: 13px; line-height: 1.5; }"
                        "QLabel { font-size: 14px; color: #333; }");

    QWidget *centralWidget = new QWidget(this);
    this->setCentralWidget(centralWidget);

    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setSpacing(12);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    // IP输入行
    QHBoxLayout *ipLayout = new QHBoxLayout();
    QLabel *lblIP = new QLabel("对方IP地址：", this);
    txtIP = new QLineEdit(this);
    txtIP->setPlaceholderText("例如：192.168.1.100");
    ipLayout->addWidget(lblIP);
    ipLayout->addWidget(txtIP);
    mainLayout->addLayout(ipLayout);

    // 按钮行
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnSelectFile = new QPushButton("选择文件", this);
    btnSendFile = new QPushButton("发送文件", this);
    btnSendFile->setEnabled(false);
    btnLayout->addWidget(btnSelectFile);
    btnLayout->addWidget(btnSendFile);
    mainLayout->addLayout(btnLayout);

    // 日志
    QLabel *lblLog = new QLabel("传输日志：", this);
    txtLog = new QTextEdit(this);
    txtLog->setReadOnly(true);
    mainLayout->addWidget(lblLog);
    mainLayout->addWidget(txtLog);

    // 状态
    lblStatus = new QLabel("状态：等待客户端连接", this);
    lblStatus->setStyleSheet("color: #0066cc; font-weight: bold;");
    mainLayout->addWidget(lblStatus);
}

void MainWindow::initServer()
{
    if (!m_tcpServer->listen(QHostAddress::Any, 8888)) {
        showLog("服务器启动失败：" + m_tcpServer->errorString());
        QMessageBox::critical(this, "错误", "服务器启动失败：" + m_tcpServer->errorString());
    } else {
        showLog("服务器已启动，监听端口 8888");
        lblStatus->setText("状态：等待客户端连接");
    }
}

void MainWindow::showLog(const QString &msg)
{
    txtLog->append(QString("[%1] %2")
                       .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"))
                       .arg(msg));
}

void MainWindow::on_btnSelectFile_clicked()
{
    m_fileName = QFileDialog::getOpenFileName(this, "选择要发送的文件", QDir::homePath());
    if (m_fileName.isEmpty()) return;

    QFileInfo info(m_fileName);
    showLog(QString("已选择文件：%1 (大小：%2 KB)")
                .arg(info.fileName())
                .arg(info.size() / 1024));
    btnSendFile->setEnabled(true);
}

void MainWindow::on_btnSendFile_clicked()
{
    QString ip = txtIP->text().trimmed();
    if (ip.isEmpty()) {
        QMessageBox::warning(this, "警告", "请输入对方IP地址");
        return;
    }

    if (m_tcpSocket && m_tcpSocket->state() == QTcpSocket::ConnectedState) {
        m_tcpSocket->disconnectFromHost();
        m_tcpSocket->close();
    }

    m_tcpSocket = new QTcpSocket(this);
    connect(m_tcpSocket, &QTcpSocket::connected, this, &MainWindow::onConnected);
    connect(m_tcpSocket, &QTcpSocket::disconnected, this, &MainWindow::onDisconnected);
    connect(m_tcpSocket, &QTcpSocket::readyRead, this, &MainWindow::onReadyRead);
    connect(m_tcpSocket, &QTcpSocket::bytesWritten, this, &MainWindow::onBytesWritten);

    showLog("正在连接到 " + ip + ":8888...");
    m_tcpSocket->connectToHost(QHostAddress(ip), 8888);
}

void MainWindow::onConnected()
{
    showLog("连接成功");
    lblStatus->setText("状态：已连接到接收端");

    m_file->setFileName(m_fileName);
    if (!m_file->open(QIODevice::ReadOnly)) {
        showLog("文件打开失败：" + m_file->errorString());
        QMessageBox::critical(this, "错误", "文件打开失败：" + m_file->errorString());
        m_tcpSocket->disconnectFromHost();
        return;
    }

    m_fileSize = m_file->size();
    m_bytesWritten = 0;
    showLog("开始发送文件...");

    QByteArray fileHead;
    QDataStream out(&fileHead, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_6_11);

    QFileInfo info(m_fileName);
    QByteArray fileNameBa = info.fileName().toUtf8();
    out << (quint16)fileNameBa.size();
    out << fileNameBa;
    out << (quint64)m_fileSize;

    m_tcpSocket->write(fileHead);
}

void MainWindow::onDisconnected()
{
    showLog("连接已断开");
    lblStatus->setText("状态：等待客户端连接");
    btnSendFile->setEnabled(false);

    if (m_file->isOpen()) m_file->close();
    m_isReceiving = false;
    m_bytesReceived = 0;
    m_bytesWritten = 0;
    m_fileName.clear();
}

void MainWindow::onReadyRead()
{
    if (!m_tcpSocket) return;

    if (!m_isReceiving) {
        if (m_tcpSocket->bytesAvailable() < (qint64)sizeof(quint16)) return;
        quint16 fileNameLen;
        QDataStream in(m_tcpSocket);
        in.setVersion(QDataStream::Qt_6_11);
        in >> fileNameLen;

        if (m_tcpSocket->bytesAvailable() < (qint64)fileNameLen) return;
        QByteArray fileNameBa;
        in >> fileNameBa;
        QString fileName = QString::fromUtf8(fileNameBa);

        if (m_tcpSocket->bytesAvailable() < (qint64)sizeof(quint64)) return;
        quint64 fileSize;
        in >> fileSize;

        m_fileName = QDir::currentPath() + "/" + fileName;
        m_file->setFileName(m_fileName);
        if (!m_file->open(QIODevice::WriteOnly)) {
            showLog("文件创建失败：" + m_file->errorString());
            QMessageBox::critical(this, "错误", "文件创建失败：" + m_file->errorString());
            m_tcpSocket->disconnectFromHost();
            return;
        }

        m_fileSize = fileSize;
        m_bytesReceived = 0;
        m_isReceiving = true;
        showLog(QString("开始接收文件：%1 (大小：%2 KB)")
                    .arg(fileName)
                    .arg(fileSize / 1024));
    }

    QByteArray data = m_tcpSocket->readAll();
    m_bytesReceived += data.size();
    m_file->write(data);

    int progress = (m_bytesReceived * 100) / m_fileSize;
    showLog("接收进度：" + QString::number(progress) + "%");

    if (m_bytesReceived == m_fileSize) {
        m_file->close();
        showLog("文件接收完成，保存到：" + m_fileName);
        QMessageBox::information(this, "成功", "文件接收完成！");
        m_isReceiving = false;
    }
}

void MainWindow::onBytesWritten(qint64 bytes)
{
    m_bytesWritten += bytes;

    if (m_bytesWritten < m_fileSize) {
        QByteArray data = m_file->read(64 * 1024);
        m_tcpSocket->write(data);
    } else {
        m_file->close();
        showLog("文件发送完成");
        QMessageBox::information(this, "成功", "文件发送完成！");
        m_tcpSocket->disconnectFromHost();
    }

    int progress = (m_bytesWritten * 100) / m_fileSize;
    showLog("发送进度：" + QString::number(progress) + "%");
}

void MainWindow::onNewConnection()
{
    if (m_tcpSocket && m_tcpSocket->state() == QTcpSocket::ConnectedState) {
        QTcpSocket *newSocket = m_tcpServer->nextPendingConnection();
        newSocket->disconnectFromHost();
        newSocket->close();
        showLog("拒绝新连接：已有客户端连接");
        return;
    }

    m_tcpSocket = m_tcpServer->nextPendingConnection();
    showLog("新客户端连接：" + m_tcpSocket->peerAddress().toString());
    lblStatus->setText("状态：已连接到发送端");

    connect(m_tcpSocket, &QTcpSocket::disconnected, this, &MainWindow::onDisconnected);
    connect(m_tcpSocket, &QTcpSocket::readyRead, this, &MainWindow::onReadyRead);
}