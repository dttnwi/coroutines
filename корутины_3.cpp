#include <boost/asio.hpp>
#include <iostream>
#include <random>

using namespace std;
using namespace boost::asio;

class BankAccount
{
    int64_t balance;
    strand<io_context::executor_type> st;

public:
    BankAccount(io_context& io)
        : balance(0), st(make_strand(io))
    {
    }

    awaitable<void> async_deposit(int64_t a)
    {
        co_await post(st, use_awaitable);
        balance += a;
    }

    awaitable<void> async_withdraw(int64_t a)
    {
        co_await post(st, use_awaitable);

        if (balance < a)
            throw invalid_argument("Insufficient funds");

        balance -= a;
    }

    awaitable<int64_t> async_get_balance()
    {
        co_await post(st, use_awaitable);
        co_return balance;
    }
};

awaitable<void> client(BankAccount& acc)
{
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dist(1, 100);

    for (int i = 0; i < 10; i++)
        co_await acc.async_deposit(dist(gen));

    for (int i = 0; i < 10; i++)
    {
        try
        {
            co_await acc.async_withdraw(dist(gen));
        }
        catch (...)
        {
        }
    }
}

int main()
{
    io_context io;

    BankAccount acc(io);

    int n = 100;
    atomic<int> done = 0;

    for (int i = 0; i < n; i++)
    {
        co_spawn(io, [&]() -> awaitable<void>
            {
                co_await client(acc);
                done++;
            }, detached);
    }

    thread t1([&]() { io.run(); });
    thread t2([&]() { io.run(); });
    thread t3([&]() { io.run(); });
    thread t4([&]() { io.run(); });

    while (done < n)
        this_thread::yield();

    io.stop();

    t1.join();
    t2.join();
    t3.join();
    t4.join();
}