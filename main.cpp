#include "mainwindow.h"
#include <QApplication>
#include <QMessageBox>
#include "ui_mainwindow.h"
#include <iostream>
#include <array>
#include <vector>
#include <asio.hpp>
#include <chrono>
#include <thread>

extern asio::serial_port port;

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    port.open("\\\\.\\COM13");

    port.set_option(asio::serial_port_base::baud_rate(115200));
    port.set_option(asio::serial_port_base::character_size(8));
    port.set_option(asio::serial_port_base::parity(asio::serial_port_base::parity::none));
    port.set_option(asio::serial_port_base::stop_bits(asio::serial_port_base::stop_bits::one));
    port.set_option(asio::serial_port_base::flow_control(asio::serial_port_base::flow_control::none));

    MainWindow w;
    w.show();

    return a.exec();
}
