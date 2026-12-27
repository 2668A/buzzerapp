#pragma once
#include <QMainWindow>
#include <asio.hpp>
#include <atomic>
#include <chrono>
#include <memory>
#include <string>
#include <thread>


QT_BEGIN_NAMESPACE
namespace Ui {
    class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow{
    Q_OBJECT

    public:
        explicit MainWindow(QWidget *parent = nullptr);
        ~MainWindow();

        char getState() const { return currentState.load(); }

        void queuequestion(const QString &filePath, int n);

    private slots:
        void addtoqueue();
        void deletefromqueue();
        void clearqueue();

    private:
        void pollPicoState();

        Ui::MainWindow *ui;

        void loadSingleLine(const QString &filePath);
        
        std::string rxBuffer;
        asio::steady_timer pollTimer;
        std::atomic<char> currentState{'\0'};
        std::unique_ptr<asio::executor_work_guard<asio::io_context::executor_type>> workGuard;
        std::thread ioThread;
};
