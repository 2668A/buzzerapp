#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <iostream>
#include <array>
#include <vector>
#include <asio.hpp>
#include <chrono>
#include <thread>
#include <string>
#include <QMetaObject>
#include <fstream>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QDir>
#include <QTextDocument>
#include <QTextBlock>
#include <QTextCursor>
#include <QMessageBox>

 
asio::io_context io;
asio::serial_port port(io);
std::ifstream file("questions.txt");

void sendcommand(asio::serial_port& port, char c){
    asio::write(port, asio::buffer(&c, 1));
}

void sendreset(){
    sendcommand(port,'r');
}

void sendrebound(){
    sendcommand(port,'b');
}

void sendenable(){
    sendcommand(port,'e');
}

void MainWindow::deletefromqueue(){
    bool ok = false;
    int n = ui->plainTextEdit_2->toPlainText().trimmed().toInt(&ok);

    QTextDocument *doc = ui->textBrowser_2->document();
    int totalRows = ui->textBrowser_2->toPlainText().isEmpty() ? 0 : doc->blockCount();

    if (!ok || n <= 0 || n > totalRows) {
        QMessageBox::warning(this, "Invalid Row",
                             QString("Please enter a valid row number between 1 and %1.").arg(totalRows));
        return;
    }

    QTextBlock block = doc->findBlockByNumber(n - 1);
    if (!block.isValid()) return;

    QTextCursor cursor(block);
    cursor.select(QTextCursor::BlockUnderCursor);
    cursor.removeSelectedText();

    if (n == 1 && !ui->textBrowser_2->toPlainText().isEmpty()) {
        QTextCursor startCursor(doc->firstBlock());
        if (doc->firstBlock().text().isEmpty()) {
            startCursor.deleteChar();
        }
    }
}

void MainWindow::queuequestion(const QString &filePath, int n){

    QFile file(filePath);

    QTextStream in(&file);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Error", "Could not open file: " + file.errorString());
        return;
    }
    int currentPair = 1;

    while (!in.atEnd()) {
        QString line1 = in.readLine();

        QString line2 = in.atEnd() ? "(No second line)" : in.readLine();

        if (currentPair == n) {

            int lineCount = ui->textBrowser->toPlainText().isEmpty() 
                    ? 0 
                    : ui->textBrowser->document()->blockCount();

            QString output = QString("Q: %2 || A: %3").arg(line1, line2);
        
            ui->textBrowser_2->append(output);      // Adds to existing text
            // ui->textBrowser->setPlainText(output); // Use this instead to replace existing text
            
            file.close();
            return;
        }

        currentPair++;
    }

    file.close();
}

void MainWindow::clearqueue(){
    ui->textBrowser_2->clear();
}

void MainWindow::addtoqueue(){
    QString questioninput = ui->plainTextEdit->toPlainText();
    int questionnumber = questioninput.toInt();
    queuequestion("questions.txt", questionnumber);
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , pollTimer(io)
{
    ui->setupUi(this);
    connect(ui->pushButton, &QPushButton::clicked, &sendreset);
    connect(ui->pushButton_2, &QPushButton::clicked, &sendenable);
    connect(ui->pushButton_3, &QPushButton::clicked, &sendrebound);
    connect(ui->pushButton_4, &QPushButton::clicked, this, &MainWindow::addtoqueue);
    connect(ui->pushButton_6, &QPushButton::clicked, this, &MainWindow::deletefromqueue);
    connect(ui->pushButton_7, &QPushButton::clicked, this, &MainWindow::clearqueue);
    
    loadSingleLine("questions.txt");

    workGuard = std::make_unique<
        asio::executor_work_guard<asio::io_context::executor_type>>(io.get_executor());

    if (port.is_open()) {
        pollPicoState();
    }

    ioThread = std::thread([]() {
        io.run();
    });
}

void MainWindow::pollPicoState()
{
    if (!port.is_open()) return;

    static const char queryCmd = 'd';
    asio::async_write(port, asio::buffer(&queryCmd, 1),
        [this](const asio::error_code& writeEc, std::size_t) {
            if (writeEc) return;

            asio::async_read_until(port, asio::dynamic_buffer(rxBuffer), '\n',
                [this](const asio::error_code& readEc, std::size_t bytesRead) {
                    if (readEc) return;

                    std::string line = rxBuffer.substr(0, bytesRead);
                    rxBuffer.erase(0, bytesRead);

                    while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) {
                        line.pop_back();
                    }

                    if (!line.empty()) {
                        char stateChar = line[0];

                        // Save the output to the thread-safe variable
                        currentState.store(stateChar);

                        // Update the QLabel safely on the main GUI thread
                        std::string statetext;
                        if(stateChar=='0'){
                            statetext="Disabled";
                        }
                        else if (stateChar=='1'){
                            statetext="Enabled";
                        }
                        else if (stateChar=='2'){
                            statetext="Player 1 Buzz";
                        }
                        else if (stateChar=='3'){
                            statetext="Player 2 Buzz";
                        }
                        QString stateText = QString::fromStdString(statetext);
                        QMetaObject::invokeMethod(this, [this, stateText]() {
                            ui->label_3->setText(stateText);
                        }, Qt::QueuedConnection);
                    }

                    pollTimer.expires_after(std::chrono::milliseconds(5));
                    pollTimer.async_wait([this](const asio::error_code& timerEc) {
                        if (!timerEc) {
                            pollPicoState();
                        }
                    });
                });
        });
}

void MainWindow::loadSingleLine(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Error", "Could not open file: " + file.errorString());
        return;
    }

    QTextStream in(&file);
    QString plainOutput;

    int linenumber=1;

    while (!in.atEnd()) {
        QString question = in.readLine().trimmed();
        if (question.isEmpty()) continue;

        QString answer = in.atEnd() ? "(No answer)" : in.readLine().trimmed();

        plainOutput += QString("%1.  Q: %2 || A: %3\n").arg(linenumber).arg(question, answer);

        linenumber++;
    }

    file.close();

    ui->textBrowser->setPlainText(plainOutput);
}

MainWindow::~MainWindow()
{
    workGuard.reset();
    pollTimer.cancel();

    if (port.is_open()) {
        asio::error_code ec;
        port.cancel(ec);
        port.close(ec);
    }
    io.stop();

    if (ioThread.joinable()) {
        ioThread.join();
    }

    delete ui;
}

