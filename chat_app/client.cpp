#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio.hpp>
#include <iostream>
#include <thread>

using tcp = boost::asio::ip::tcp;
namespace websocket = boost::beast::websocket;

void receive(websocket::stream<tcp::socket>& ws) {
    try {
        while (true) {
            boost::beast::flat_buffer buffer;
            ws.read(buffer);
            std::cout << "\nMessage: "
                      << boost::beast::buffers_to_string(buffer.data())
                      << "\n> ";
        }
    } catch (...) {}
}

int main() {
    boost::asio::io_context ioc;
    tcp::resolver resolver(ioc);
    auto const results = resolver.resolve("127.0.0.1", "9002");

    websocket::stream<tcp::socket> ws(ioc);
    boost::asio::connect(ws.next_layer(), results.begin(), results.end());
    ws.handshake("localhost", "/");

    std::thread(receive, std::ref(ws)).detach();

    std::string msg;
    while (true) {
        std::cout << "> ";
        std::getline(std::cin, msg);
        ws.write(boost::asio::buffer(msg));
    }
}
