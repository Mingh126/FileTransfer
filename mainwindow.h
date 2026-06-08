#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTcpServer>
#include <QTcpSocket>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QDataStream>
#include <QDateTime>
#include <QDir>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_btnSelectFile_clicked();
    void on_btnSendFile_clicked();
    void onNewConnection();
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onBytesWritten(qint64 bytes);

private:
    // UI控件
    QLineEdit *txtIP;
    QPushButton *btnSelectFile;
    QPushButton *btnSendFile;
    QTextEdit *txtLog;
    QLabel *lblStatus;

    // 网络和文件
    QTcpServer *m_tcpServer;
    QTcpSocket *m_tcpSocket;
    QFile *m_file;
    QString m_fileName;
    qint64 m_fileSize;
    qint64 m_bytesReceived;
    qint64 m_bytesWritten;
    bool m_isReceiving;

    void initUI();
    void initServer();
    void showLog(const QString &msg);
};

#endif // MAINWINDOW_H