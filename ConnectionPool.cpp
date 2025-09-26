#include "ConnectionPool.h"
#include <json/json.h>
#include <fstream>
#include <thread>
using namespace Json;

ConnectionPool::ConnectionPool()
{
    // 加载配置文件
    if(!parseJsonFile()){
        return ;
    }
    for (int i = 0; i < m_minSize; i++){
        addConnection();
    }
    // 常驻池中，负责线程的创建与销毁
    thread producer(&ConnectionPool::produceConnection, this);
    thread recycler(&ConnectionPool::recycleConnection, this);
    producer.detach();
    recycler.detach();
}

ConnectionPool::~ConnectionPool()
{
    while (!m_connectionQ.empty())
    {
        MysqlConn* p = m_connectionQ.front();
        m_connectionQ.pop();
        delete p;
    }
}

ConnectionPool* ConnectionPool::getConnectPool(){
    static ConnectionPool pool;
    return &pool;
}

bool ConnectionPool::parseJsonFile()
{
    //ifstream ifs("/Users/sa/Documents/dbproj/dbconf.json");
    // ./是指启动文件所在目录，也即当前目录，也就是build，所以要用../
    ifstream ifs("../dbconf.json");
    if (!ifs.is_open()) {
        cerr << "❌ 错误：无法打开 dbconf.json 文件！请检查文件是否存在。" << endl;
        return false;
    }
    //  json提供的读工具
    Reader rd;
    //  数据存放地点
    Value root;
    rd.parse(ifs, root);
    if (root.isObject())
    {
        m_ip = root["ip"].asString();
        m_port = root["port"].asInt();
        m_usr = root["userName"].asString();
        m_passwd = root["passWord"].asString();
        m_dbName = root["dbName"].asString();
        m_minSize = root["minSize"].asInt();
        m_maxSize = root["maxSize"].asInt();
        m_maxIdleTime = root["maxIdleTime"].asInt();
        m_timeout = root["timeout"].asInt();
        return true;
    }
    return false;
}

void ConnectionPool::addConnection()
{
    MysqlConn* conn = new MysqlConn;
    conn->connect(m_usr, m_passwd, m_dbName, m_ip, m_port);
    conn->refreshAliveTime();
    m_connectionQ.push(conn);
}

void ConnectionPool::produceConnection()
{
    while (true)
    {
        // 在作用域{}加锁解锁，所以只在循环体内加锁解锁
        unique_lock<mutex> locker(m_mutexQ);
        while (m_connectionQ.size() >= m_minSize)
        {
            // 先释放锁->阻塞->获得锁，这是由m_cond提供的功能
            m_cond.wait(locker);
        }
        addConnection();
        // 唤醒所有消费者，如果生产者进程有多个，则也会唤醒其他生产者，但是此程序只有一个
        m_cond.notify_all();

    }
}

/* 
    这里可以优化一下：由于队列删除元素是从队头删除，如果队中间出现了超时的连接是无法出队的
    因此可以换个数据结构如链表
*/
void ConnectionPool::recycleConnection()
{
    while (true)
    {
        this_thread::sleep_for(chrono::seconds(1));
        unique_lock<mutex> locker(m_mutexQ);
        while (m_connectionQ.size() > m_minSize)
        {
            MysqlConn* conn = m_connectionQ.front();
            if (conn->getAliveTime() >= m_maxIdleTime)
            {
                m_connectionQ.pop();
                delete conn;
            }
            else
            {
                break;
            }
        }
    }
}

shared_ptr<MysqlConn> ConnectionPool::getConnection()
{
    unique_lock<mutex> locker(m_mutexQ);
    // 如果队列一直为空则一直等待
    while (m_connectionQ.empty())
    {
        if (cv_status::timeout == m_cond.wait_for(locker, chrono::milliseconds(m_timeout)))
        {
            if (m_connectionQ.empty())
            {
                continue;
            }
        }
    }
    // 用shared_ptr的删除器来自动实现连接的回收（当没有指针指向这个连接时），不需要手动调用回收函数
    shared_ptr<MysqlConn> connptr(m_connectionQ.front(), [this](MysqlConn* conn){
        // 构造和析构时自动加锁解锁
        lock_guard<mutex> locker(m_mutexQ);
        conn->refreshAliveTime();
        m_connectionQ.push(conn);
    });
    m_connectionQ.pop();
    // 唤醒生产者和消费者线程，但生产者会判断队列是否为空，为空的时候阻塞
    m_cond.notify_all();

    return connptr;
}