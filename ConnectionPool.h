#pragma once
#include <queue>
#include <mutex>
#include <condition_variable>
#include "MysqlConn.h"
using namespace std;

class ConnectionPool
{
public:
    static ConnectionPool* getConnectPool();
    //  手动删除拷贝构造函数
    ConnectionPool(const ConnectionPool& obj) = delete;
    ConnectionPool& operator=(const ConnectionPool& obj) = delete;
    shared_ptr<MysqlConn> getConnection();
    ~ConnectionPool();
private:
    ConnectionPool();
    bool parseJsonFile();
    void produceConnection();
    void recycleConnection();
    void addConnection();
    //  连接数据库所需要的参数
    string m_ip;
    string m_usr;
    string m_passwd;
    string m_dbName;
    unsigned short m_port;
    int m_minSize;
    int m_maxSize;
    int m_timeout;
    int m_maxIdleTime;

    queue<MysqlConn*> m_connectionQ;

    mutex m_mutexQ;
    condition_variable m_cond;
};