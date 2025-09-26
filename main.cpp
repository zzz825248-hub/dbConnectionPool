#include <iostream>
#include <memory>
#include <random>
#include <thread>
#include "MysqlConn.h"
#include "ConnectionPool.h"
using namespace std;

void op1(int begin, int end)
{
    // 创建随机数生成器（只初始化一次，放在循环外）
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dis(1, 275);  // 定义范围 [1, 275]
    for (int i = begin; i < end; i++)
    {
        MysqlConn conn;
        bool is = conn.connect("root", "Qwerty123^", "Chinook", "172.16.250.131", 3306);
        char sql[1024] = { 0 };
        // 生成 1~275 之间的随机 ArtistId
        int randomArtistId = dis(gen);
        snprintf(sql, sizeof(sql), "INSERT INTO Album (AlbumId, Title, ArtistId) VALUES (%d, 'test%d', %d)", i + 1000, i + 1000, randomArtistId);
        conn.update(sql);
    }
}

void op2(ConnectionPool* pool, int begin, int end)
{
    // 创建随机数生成器（只初始化一次，放在循环外）
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dis(1, 275);  // 定义范围 [1, 275]
    for (int i = begin; i < end; i++)
    {
        shared_ptr<MysqlConn> conn = pool->getConnection();
        char sql[1024] = { 0 };
        // 生成 1~275 之间的随机 ArtistId
        int randomArtistId = dis(gen);
        snprintf(sql, sizeof(sql), "INSERT INTO Album (AlbumId, Title, ArtistId) VALUES (%d, 'test%d', %d)", i + 2000, i + 2000, randomArtistId);
        //sprintf(sql, "insert into Album values(%d, 'test', %d)", i+2000, i+2000);
        conn->update(sql);
    }
}

// 单线程
void test1()
{
#if 0
    steady_clock::time_point begin = steady_clock::now();
    op1(0, 500);
    steady_clock::time_point end = steady_clock::now();
    auto length = end - begin;
    cout << "单线程用时：" << length.count() / 1000000 << "毫秒" << endl;
#else
    ConnectionPool* pool = ConnectionPool::getConnectPool();
    steady_clock::time_point begin = steady_clock::now();
    op2(pool, 0, 500);
    steady_clock::time_point end = steady_clock::now();
    auto length = end - begin;
    cout << "单线程用时：" << length.count() / 1000000 << "毫秒" << endl;
#endif
}

void test2()
{
#if 0
    // 非连接池，多线程，用时：1104毫秒
    // 预热，后续连接可以复用tcp三次握手
    MysqlConn conn;
    conn.connect("root", "Qwerty123^", "Chinook", "172.16.250.131", 3306);
    steady_clock::time_point begin = steady_clock::now();
    // 实际上这几个数据范围不一样，mysql允许多条不同的记录同时插入，不会引起冲突
    thread t1(op1, 0, 1000);
    thread t2(op1, 1000, 2000);
    thread t3(op1, 2000, 3000);
    thread t4(op1, 3000, 4000);
    thread t5(op1, 4000, 5000);
    t1.join();
    t2.join();
    t3.join();
    t4.join();
    t5.join();
    steady_clock::time_point end = steady_clock::now();
    auto length = end - begin;
    cout << "非连接池，多线程，用时："
        << length.count() / 1000000
        << "毫秒" << endl;

#else
    // 连接池，多线程，用时：550毫秒
    ConnectionPool* pool = ConnectionPool::getConnectPool();
    steady_clock::time_point begin = steady_clock::now();
    thread t1(op2, pool, 5000, 6000);
    thread t2(op2, pool, 1000, 2000);
    thread t3(op2, pool, 2000, 3000);
    thread t4(op2, pool, 3000, 4000);
    thread t5(op2, pool, 4000, 5000);
    t1.join();
    t2.join();
    t3.join();
    t4.join();
    t5.join();
    steady_clock::time_point end = steady_clock::now();
    auto length = end - begin;
    cout << "连接池，多线程，用时："
        << length.count() / 1000000
        << "毫秒" << endl;
#endif


}

int query()
{
    MysqlConn conn;
    conn.connect("root", "Qwerty123^", "Chinook", "172.16.250.131", 3306);
    string sql = "select count(*) from Album where AlbumId >= 1000;";
    bool flag = conn.query(sql);

    while (conn.next())
    {
        std::cout << conn.value(0) << ", "
                << conn.value(1) 
                << ", "
                << conn.value(2)
                << std::endl;
    }
    return 10;
}

int main()
{
    test2();
    query();
    return 0;
}