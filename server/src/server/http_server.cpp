#include "../include/server/http_server.h"
#include <boost/beast/version.hpp>
#include <iostream>

namespace {

class Session : public std::enable_shared_from_this<Session> {
public:
    Session(tcp::socket socket, HttpHandler handler)
        : socket_(std::move(socket)), handler_(std::move(handler)) {}

    void run() { do_read(); }

private:
    void do_read() {
        auto self = shared_from_this();
        http::async_read(socket_, buffer_, request_,
            [self](beast::error_code ec, std::size_t) {
                if (ec) return;
                self->handle_request();
            });
    }

    void handle_request() {
        auto self = shared_from_this();
        auto [status, ctype, body] = handler_(
            request_.method(), std::string(request_.target()), request_.body());

        auto res = std::make_shared<http::response<http::string_body>>(
            status, request_.version());
        res->set(http::field::server, BOOST_BEAST_VERSION_STRING);
        res->set(http::field::content_type, ctype);
        res->keep_alive(request_.keep_alive());
        res->body() = body;
        res->prepare_payload();

        http::async_write(socket_, *res,
            [self, res](beast::error_code ec, std::size_t) {
                if (ec) return;
                if (self->request_.keep_alive()) {
                    self->request_ = {};
                    self->do_read();
                } else {
                    self->socket_.shutdown(tcp::socket::shutdown_send, ec);
                }
            });
    }

    tcp::socket socket_;
    beast::flat_buffer buffer_;
    http::request<http::string_body> request_;
    HttpHandler handler_;
};

} 

HttpServer::HttpServer(net::io_context& ioc, tcp::endpoint endpoint, HttpHandler handler)
    : ioc_(ioc), acceptor_(ioc), handler_(std::move(handler)) {
    beast::error_code ec;
    acceptor_.open(endpoint.protocol(), ec);
    acceptor_.set_option(net::socket_base::reuse_address(true), ec);
    acceptor_.bind(endpoint, ec);
    acceptor_.listen(net::socket_base::max_listen_connections, ec);
}

void HttpServer::run() { do_accept(); }

void HttpServer::do_accept() {
    acceptor_.async_accept(
        [this](beast::error_code ec, tcp::socket socket) {
            if (!ec) on_accept(ec, std::move(socket));
            do_accept();
        });
}

void HttpServer::on_accept(beast::error_code, tcp::socket socket) {
    std::make_shared<Session>(std::move(socket), handler_)->run();
}