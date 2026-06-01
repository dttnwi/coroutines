#include <boost/asio.hpp>
#include <iostream>

using namespace std;
using namespace boost::asio;
using ip::tcp;

awaitable<void> echo_session(tcp::socket sock)
{
    char data[1024];

    try
    {
        for (;;)
        {
            auto [ec, n] =
                co_await sock.async_read_some(
                    buffer(data),
                    as_tuple(use_awaitable));

            if (ec == asio::error::eof)
                break;

            if (ec)
                throw system_error(ec);

            co_await async_write(
                sock,
                buffer(data, n),
                use_awaitable);
        }
    }
    catch (...)
    {
        cout << "session closed" << endl;
    }
}

awaitable<void> server(tcp::acceptor acceptor)
{
    for (;;)
    {
        tcp::socket sock = co_await acceptor.async_accept(use_awaitable);

        co_spawn(
            acceptor.get_executor(),
            echo_session(std::move(sock)),
            detached);
    }
}

int main()
{
    io_context io;

    tcp::endpoint ep(tcp::v4(), 5555);
    tcp::acceptor acc(io, ep);

    co_spawn(io, server(std::move(acc)), detached);

    io.run();
}