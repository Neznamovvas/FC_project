#pragma once
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/asio.hpp>
#include <memory>
#include <string>
#include <functional>

namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;
using tcp = net::ip::tcp;


using HttpHandler = std::function<std::tuple<http::status, std::string, std::string>(
    http::verb, const std::string&, const std::string&)>;

class HttpServer {
public:
    HttpServer(net::io_context& ioc, tcp::endpoint endpoint, HttpHandler handler);

    void run();

private:
    void do_accept();
    void on_accept(beast::error_code ec, tcp::socket socket);

    net::io_context& ioc_;
    tcp::acceptor acceptor_;
    HttpHandler handler_;
};