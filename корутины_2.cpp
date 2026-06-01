#include <boost/asio.hpp>
#include <iostream>
#include <string>
#include <variant>

using namespace std;
using namespace boost::asio;
using ip::tcp;

awaitable<string> read_from(tcp::socket& sock, string name)
{
    char data[256];

    auto [ec, n] =
        co_await sock.async_read_some(buffer(data), as_tuple(use_awaitable));

    if (ec)
        co_return "";

    co_return name + ": " + string(data, n);
}

awaitable<void> multiplexer(tcp::socket sock1, tcp::socket sock2)
{
    for (;;)
    {
        auto res = co_await(
            read_from(sock1, "sock1") ||
            read_from(sock2, "sock2"));

        visit([](auto& v)
            {
                cout << v << endl;
            }, res);
    }
}

int main()
{
    io_context io;
    io.run();
}