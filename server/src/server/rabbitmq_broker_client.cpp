#include "server/rabbitmq_broker_client.h"

#include <rabbitmq-c/amqp.h>
#include <rabbitmq-c/tcp_socket.h>
#include <rabbitmq-c/framing.h>

#include <stdexcept>
#include <cstring>
#include <vector>

struct RabbitMqBrokerClient::Impl {
    amqp_connection_state_t conn = nullptr;
    amqp_socket_t* socket = nullptr;
    amqp_channel_t channel = 1;

    ~Impl() {
        if (conn) {
            amqp_channel_close(conn, channel, AMQP_REPLY_SUCCESS);
            amqp_connection_close(conn, AMQP_REPLY_SUCCESS);
            amqp_destroy_connection(conn);
        }
    }
};

namespace {

void die_on_amqp_error(amqp_rpc_reply_t r, const char* context) {
    if (r.reply_type == AMQP_RESPONSE_NORMAL) return;
    std::string msg = context;
    if (r.reply_type == AMQP_RESPONSE_LIBRARY_EXCEPTION)
        msg += ": " + std::string(amqp_error_string2(r.library_error));
    else if (r.reply_type == AMQP_RESPONSE_SERVER_EXCEPTION)
        msg += ": server exception";
    throw std::runtime_error(msg);
}

} // namespace

RabbitMqBrokerClient::RabbitMqBrokerClient(const std::string& host,
                                           int port,
                                           const std::string& user,
                                           const std::string& password,
                                           const std::string& vhost)
    : impl_(new Impl()) {
    impl_->conn = amqp_new_connection();
    if (!impl_->conn)
        throw std::runtime_error("rabbitmq: cannot create connection");

    impl_->socket = amqp_tcp_socket_new(impl_->conn);
    if (!impl_->socket)
        throw std::runtime_error("rabbitmq: cannot create socket");

    int status = amqp_socket_open(impl_->socket, host.c_str(), port);
    if (status != AMQP_STATUS_OK)
        throw std::runtime_error("rabbitmq: cannot open socket");

    amqp_rpc_reply_t login = amqp_login(impl_->conn, vhost.c_str(),
                                        0, 131072, 0,
                                        AMQP_SASL_METHOD_PLAIN,
                                        user.c_str(), password.c_str());
    die_on_amqp_error(login, "rabbitmq: login failed");

    amqp_channel_open(impl_->conn, impl_->channel);
    die_on_amqp_error(amqp_get_rpc_reply(impl_->conn),
                      "rabbitmq: channel open failed");
}

RabbitMqBrokerClient::~RabbitMqBrokerClient() { delete impl_; }

bool RabbitMqBrokerClient::publish(const std::string& topic,
                                   const std::string& message) {
    std::lock_guard<std::mutex> lock(mtx_);

    // durable=1 — очередь переживает рестарт брокера.
    amqp_queue_declare(impl_->conn, impl_->channel,
                       amqp_cstring_bytes(topic.c_str()),
                       0, 1, 0, 0, amqp_empty_table);
    die_on_amqp_error(amqp_get_rpc_reply(impl_->conn),
                      "rabbitmq: queue declare failed");

    amqp_basic_properties_t props;
    memset(&props, 0, sizeof(props));
    props._flags = AMQP_BASIC_CONTENT_TYPE_FLAG | AMQP_BASIC_DELIVERY_MODE_FLAG;
    props.content_type = amqp_cstring_bytes("application/octet-stream");
    props.delivery_mode = 2; // persistent

    int rc = amqp_basic_publish(impl_->conn, impl_->channel,
                                amqp_cstring_bytes(""),
                                amqp_cstring_bytes(topic.c_str()),
                                0, 0, &props,
                                amqp_cstring_bytes(message.c_str()));
    return rc == AMQP_STATUS_OK;
}

std::vector<std::string> RabbitMqBrokerClient::consume_all(const std::string& topic) {
    std::lock_guard<std::mutex> lock(mtx_);
    std::vector<std::string> result;

    amqp_queue_declare(impl_->conn, impl_->channel,
                       amqp_cstring_bytes(topic.c_str()),
                       0, 1, 0, 0, amqp_empty_table);
    die_on_amqp_error(amqp_get_rpc_reply(impl_->conn),
                      "rabbitmq: queue declare failed");

    while (true) {
        amqp_rpc_reply_t r = amqp_basic_get(
            impl_->conn, impl_->channel,
            amqp_cstring_bytes(topic.c_str()),
            1 /* no_ack = true: сообщение удаляется сразу */);

        if (r.reply_type != AMQP_RESPONSE_NORMAL) break;
        if (r.reply.id == AMQP_BASIC_GET_EMPTY_METHOD) break;
        if (r.reply.id != AMQP_BASIC_GET_OK_METHOD) break;

        amqp_frame_t frame;
        if (amqp_simple_wait_frame(impl_->conn, &frame) != AMQP_STATUS_OK) break;
        if (frame.frame_type != AMQP_FRAME_HEADER) break;

        size_t body_size = frame.payload.properties.body_size;
        amqp_bytes_t body = amqp_bytes_malloc(body_size);
        if (!body.bytes && body_size > 0) break;

        size_t received = 0;
        bool ok = true;
        while (received < body_size) {
            amqp_frame_t f2;
            if (amqp_simple_wait_frame(impl_->conn, &f2) != AMQP_STATUS_OK) {
                ok = false;
                break;
            }
            if (f2.frame_type != AMQP_FRAME_BODY) {
                ok = false;
                break;
            }
            size_t chunk = f2.payload.body_fragment.len;
            if (received + chunk > body_size) chunk = body_size - received;
            memcpy((char*)body.bytes + received, f2.payload.body_fragment.bytes, chunk);
            received += chunk;
        }

        if (ok && received == body_size) {
            result.emplace_back(body_size ? (const char*)body.bytes : "", received);
        }
        amqp_bytes_free(body);
        amqp_maybe_release_buffers(impl_->conn);
    }

    return result;
}