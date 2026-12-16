#pragma once
#include <string>
#include <vector>
#include <sqlite3.h>
#include <mutex>

//定义一个结构体，代表数据库里的一行记录
struct MotorRecord{
    long long timestamp_ms;
    double target_rpm;
    double actual_rpm;
    double error;
    double output;
    double load_rpm;
};

class Storage{
    public:
    Storage();
    ~Storage();
    bool init(const std::string& db_path);//初始化一个数据表
    bool insertRecord(const MotorRecord& record);//插入一条记录
    std::vector<MotorRecord> queryLatest(int count);//查找最近的n条记录

    private:
    sqlite3* db_;
    std::mutex db_mtx_;
};