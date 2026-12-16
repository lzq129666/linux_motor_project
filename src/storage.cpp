#include "storage.h"
#include "logger.h"
#include <iostream>

Storage::Storage():db_(nullptr){}
Storage::~Storage(){
    if(db_){
        sqlite3_close(db_);
    }
}

bool Storage::init(const std::string& db_path){
    std::lock_guard<std::mutex> lock(db_mtx_);//加锁
    int rc = sqlite3_open(db_path.c_str(), &db_);
    if(rc != SQLITE_OK){
        Logger::getInstance().log(LogLevel::ERROR, "Storage", "无法打开数据库");
        return false;
    }
    const char* sql = R"(CREATE TABLE IF NOT EXISTS motor_records (id INTEGER PRIMARY KEY AUTOINCREMENT,
            timestamp_ms INTEGER NOT NULL,
            target_rpm REAL NOT NULL,
            actual_rpm REAL NOT NULL,
            error REAL NOT NULL,
            output REAL NOT NULL,
            load_rpm REAL NOT NULL))";
    char* err_msg = nullptr;
    rc = sqlite3_exec(db_, sql, nullptr, nullptr, &err_msg);
    if(rc != SQLITE_OK){
        Logger::getInstance().log(LogLevel::ERROR, "Storage", "创建表格失败：" + std::string(err_msg));
        return false;
    }
    Logger::getInstance().log(LogLevel::INFO, "Storage", "数据库初始化成功");
    return true;
};

bool Storage::insertRecord(const MotorRecord& record){
    std::lock_guard<std::mutex> lock(db_mtx_);
    if(!db_) return false;
    const char* sql = R"(INSERT INTO motor_records (timestamp_ms, target_rpm, actual_rpm, 
    error, output, load_rpm) VALUES (?, ?, ?, ?, ?, ?))";
    sqlite3_stmt* stmt = nullptr;

    if(sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK){
        return false;
    }
    //绑定参数
    sqlite3_bind_int64(stmt, 1, record.timestamp_ms);
    sqlite3_bind_double(stmt, 2, record.target_rpm);
    sqlite3_bind_double(stmt, 3, record.actual_rpm);
    sqlite3_bind_double(stmt, 4, record.error);
    sqlite3_bind_double(stmt, 5, record.output);
    sqlite3_bind_double(stmt, 6, record.load_rpm);

    //执行
    bool success = (sqlite3_step(stmt) == SQLITE_DONE);
    sqlite3_finalize(stmt);
    return success;
}

std::vector<MotorRecord> Storage::queryLatest(int count){
    std::lock_guard<std::mutex> lock(db_mtx_);
    std::vector<MotorRecord> records;
    if(!db_) return records;
    //sql语句就是sqlite执行的命令
    const char* sql = "SELECT timestamp_ms, target_rpm, \
    actual_rpm, error, output, load_rpm FROM motor_records ORDER BY id DESC LIMIT ?;";
    sqlite3_stmt* stmt = nullptr;
    //失败就直接返回结束
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return records;
    }
    sqlite3_bind_int(stmt, 1, count);
    // 循环读取每一行,sqlite3_step(stmt)表示调用一次就往下走一行，SQLITE_ROW表示成功取到一行数据，可以读列了
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        MotorRecord rec;
        rec.timestamp_ms = sqlite3_column_int64(stmt, 0);
        rec.target_rpm = sqlite3_column_double(stmt, 1);
        rec.actual_rpm = sqlite3_column_double(stmt, 2);
        rec.error = sqlite3_column_double(stmt, 3);
        rec.output = sqlite3_column_double(stmt, 4);
        rec.load_rpm = sqlite3_column_double(stmt, 5);
        records.push_back(rec);
    }

    sqlite3_finalize(stmt);
    return records;
}
