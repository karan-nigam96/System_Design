#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio.hpp>
#include <iostream>
#include <vector>
#include <thread>
#include <mutex>

using tcp = boost::asio::ip::tcp;
namespace websocket = boost::beast::websocket;

std::vector<std::shared_ptr<websocket::stream<tcp::socket>>> clients;
std::mutex mtx;

void broadcast(const std::string& msg) {
    std::lock_guard<std::mutex> lock(mtx);
    for (auto& c : clients) {
        c->write(boost::asio::buffer(msg));
    }
}

void session(tcp::socket socket) {
    auto ws = std::make_shared<websocket::stream<tcp::socket>>(std::move(socket));
    ws->accept();

    {
        std::lock_guard<std::mutex> lock(mtx);
        clients.push_back(ws);
    }

    try {
        while (true) {
            boost::beast::flat_buffer buffer;
            ws->read(buffer);
            std::string msg = boost::beast::buffers_to_string(buffer.data());
            std::cout << "Received: " << msg << std::endl;
            broadcast(msg);
        }
    } catch (...) {
        std::lock_guard<std::mutex> lock(mtx);
        clients.erase(std::remove(clients.begin(), clients.end(), ws), clients.end());
    }
}

int main() {
    boost::asio::io_context ioc;
    tcp::acceptor acceptor(ioc, {tcp::v4(), 9002});

    std::cout << "WebSocket Chat Server running on ws://localhost:9002\n";

    while (true) {
        tcp::socket socket(ioc);
        acceptor.accept(socket);
        std::thread(session, std::move(socket)).detach();
    }
}
