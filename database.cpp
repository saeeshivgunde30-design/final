#include "database.h"

#include <iostream>

Database::Database() : db(nullptr) {}

Database::~Database() {
    close();
}

bool Database::connect() {
    std::lock_guard<std::mutex> lock(dbMutex);

    if (sqlite3_open("lost_found.db", &db) != SQLITE_OK) {
        std::cerr << "Database connection failed.\n";
        return false;
    }

    std::cout << "Database connected.\n";
    return true;
}

bool Database::createTable() {
    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS items (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            item_type TEXT NOT NULL,
            item_name TEXT NOT NULL,
            category TEXT NOT NULL,
            description TEXT NOT NULL,
            item_date TEXT NOT NULL,
            item_time TEXT,
            location TEXT NOT NULL,
            contact TEXT NOT NULL,
            comments TEXT,
            image_path TEXT,
            status TEXT DEFAULT 'active'
        );
    )";

    std::lock_guard<std::mutex> lock(dbMutex);

    if (!db) return false;

    char* error = nullptr;

    if (sqlite3_exec(db, sql, nullptr, nullptr, &error) != SQLITE_OK) {
        std::cerr << "Table error: "
                  << (error ? error : "Unknown error") << '\n';
        sqlite3_free(error);
        return false;
    }

    std::cout << "Items table ready.\n";
    return true;
}

bool Database::addItem(const Item& item) {
    const char* sql = R"(
        INSERT INTO items (
            item_type, item_name, category, description,
            item_date, item_time, location, contact,
            comments, image_path
        )
        VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?);
    )";

    std::lock_guard<std::mutex> lock(dbMutex);

    if (!db) return false;

    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    const std::string values[] = {
        item.item_type,
        item.item_name,
        item.category,
        item.description,
        item.item_date,
        item.item_time,
        item.location,
        item.contact,
        item.comments,
        item.image_path
    };

    for (int i = 0; i < 10; ++i) {
        sqlite3_bind_text(
            stmt, i + 1, values[i].c_str(),
            -1, SQLITE_TRANSIENT
        );
    }

    bool success = sqlite3_step(stmt) == SQLITE_DONE;

    if (!success) {
        std::cerr << sqlite3_errmsg(db) << '\n';
    }

    sqlite3_finalize(stmt);
    return success;
}

std::vector<Item> Database::getItems(
    const std::string& type,
    const std::string& search
) {
    std::vector<Item> items;

    const char* sql = R"(
        SELECT id, item_type, item_name, category,
               description, item_date, item_time,
               location, contact, comments, image_path, status
        FROM items
        WHERE (? = 'all' OR item_type = ?)
        AND (
            item_name LIKE ?
            OR category LIKE ?
            OR description LIKE ?
            OR location LIKE ?
        )
        ORDER BY id DESC;
    )";

    std::lock_guard<std::mutex> lock(dbMutex);

    if (!db) return items;

    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return items;
    }

    std::string pattern = "%" + search + "%";

    sqlite3_bind_text(stmt, 1, type.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, type.c_str(), -1, SQLITE_TRANSIENT);

    for (int i = 3; i <= 6; ++i) {
        sqlite3_bind_text(
            stmt, i, pattern.c_str(), -1, SQLITE_TRANSIENT
        );
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        auto getText = [stmt](int column) {
            const unsigned char* value =
                sqlite3_column_text(stmt, column);

            return value
                ? reinterpret_cast<const char*>(value)
                : "";
        };

        Item item;

        item.id = sqlite3_column_int(stmt, 0);
        item.item_type = getText(1);
        item.item_name = getText(2);
        item.category = getText(3);
        item.description = getText(4);
        item.item_date = getText(5);
        item.item_time = getText(6);
        item.location = getText(7);
        item.contact = getText(8);
        item.comments = getText(9);
        item.image_path = getText(10);
        item.status = getText(11);

        items.push_back(item);
    }

    sqlite3_finalize(stmt);
    return items;
}

bool Database::getItem(int id, Item& item) {
    const char* sql = R"(
        SELECT id, item_type, item_name, category,
               description, item_date, item_time,
               location, contact, comments, image_path, status
        FROM items WHERE id = ?;
    )";

    std::lock_guard<std::mutex> lock(dbMutex);

    if (!db) return false;

    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_int(stmt, 1, id);

    bool found = false;

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        auto getText = [stmt](int column) {
            const unsigned char* value =
                sqlite3_column_text(stmt, column);

            return value
                ? reinterpret_cast<const char*>(value)
                : "";
        };

        item.id = sqlite3_column_int(stmt, 0);
        item.item_type = getText(1);
        item.item_name = getText(2);
        item.category = getText(3);
        item.description = getText(4);
        item.item_date = getText(5);
        item.item_time = getText(6);
        item.location = getText(7);
        item.contact = getText(8);
        item.comments = getText(9);
        item.image_path = getText(10);
        item.status = getText(11);

        found = true;
    }

    sqlite3_finalize(stmt);
    return found;
}

bool Database::updateItem(const Item& item) {
    const char* sql = R"(
        UPDATE items SET
            item_type = ?,
            item_name = ?,
            category = ?,
            description = ?,
            item_date = ?,
            item_time = ?,
            location = ?,
            contact = ?,
            comments = ?
        WHERE id = ?;
    )";

    std::lock_guard<std::mutex> lock(dbMutex);

    if (!db) return false;

    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    const std::string values[] = {
        item.item_type,
        item.item_name,
        item.category,
        item.description,
        item.item_date,
        item.item_time,
        item.location,
        item.contact,
        item.comments
    };

    for (int i = 0; i < 9; ++i) {
        sqlite3_bind_text(
            stmt, i + 1, values[i].c_str(),
            -1, SQLITE_TRANSIENT
        );
    }

    sqlite3_bind_int(stmt, 10, item.id);

    bool success =
        sqlite3_step(stmt) == SQLITE_DONE &&
        sqlite3_changes(db) > 0;

    sqlite3_finalize(stmt);
    return success;
}

bool Database::deleteItem(int id) {
    const char* sql = "DELETE FROM items WHERE id = ?;";

    std::lock_guard<std::mutex> lock(dbMutex);

    if (!db) return false;

    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_int(stmt, 1, id);

    bool success =
        sqlite3_step(stmt) == SQLITE_DONE &&
        sqlite3_changes(db) > 0;

    sqlite3_finalize(stmt);
    return success;
}

void Database::close() {
    std::lock_guard<std::mutex> lock(dbMutex);

    if (db) {
        sqlite3_close(db);
        db = nullptr;
    }
}