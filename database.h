#ifndef DATABASE_H
#define DATABASE_H

#include <sqlite3.h>
#include <string>
#include <vector>
#include <mutex>

struct Item {
    int id = 0;
    std::string item_type;
    std::string item_name;
    std::string category;
    std::string description;
    std::string item_date;
    std::string item_time;
    std::string location;
    std::string contact;
    std::string comments;
    std::string image_path;
    std::string status;
};

class Database {
private:
    sqlite3* db;
    std::mutex dbMutex;

public:
    Database();
    ~Database();

    bool connect();
    bool createTable();

    bool addItem(const Item& item);
    std::vector<Item> getItems(
        const std::string& type = "all",
        const std::string& search = ""
    );

    bool getItem(int id, Item& item);
    bool updateItem(const Item& item);
    bool deleteItem(int id);

    void close();
};

#endif