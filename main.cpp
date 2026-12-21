#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <fstream>
#include <random>
#include <algorithm>

#include "httplib.h"
#include "json.hpp"
#include "database.h"

using json = nlohmann::json;
namespace fs = std::filesystem;

json itemToJson(const Item& item) {
    return {
        {"id", item.id},
        {"item_type", item.item_type},
        {"item_name", item.item_name},
        {"category", item.category},
        {"description", item.description},
        {"item_date", item.item_date},
        {"item_time", item.item_time},
        {"location", item.location},
        {"contact", item.contact},
        {"comments", item.comments},
        {"image_path", item.image_path},
        {"status", item.status}
    };
}

std::string makeFilename(const std::string& extension) {
    static std::mt19937_64 generator(
        std::random_device{}()
    );

    return std::to_string(generator()) + extension;
}

bool validType(const std::string& type) {
    return type == "lost" || type == "found";
}

int main() {
    fs::create_directories("uploads");

    Database database;

    if (!database.connect()) {
        return 1;
    }

    if (!database.createTable()) {
        return 1;
    }

    httplib::Server server;

    server.set_payload_max_length(5 * 1024 * 1024);

    server.set_default_headers({
        {"Access-Control-Allow-Origin", "*"},
        {"Access-Control-Allow-Headers", "Content-Type"},
        {"Access-Control-Allow-Methods",
         "GET, POST, PUT, DELETE, OPTIONS"}
    });

    server.Options(R"(/.*)",
        [](const httplib::Request&,
           httplib::Response& response) {
            response.status = 204;
        }
    );

    server.Get("/", [](const httplib::Request&,
                       httplib::Response& response) {
        response.set_content(
            "Lost and Found backend is running!",
            "text/plain"
        );
    });

    // Serve uploaded images.
    server.Get(R"(/uploads/(.+))",
        [](const httplib::Request& request,
           httplib::Response& response) {

            std::string filename = request.matches[1];

            if (filename.find("..") != std::string::npos ||
                filename.find('/') != std::string::npos ||
                filename.find('\\') != std::string::npos) {

                response.status = 400;
                return;
            }

            fs::path filePath = fs::path("uploads") / filename;

            if (!fs::exists(filePath)) {
                response.status = 404;
                return;
            }

            std::string extension = filePath.extension().string();

            std::string contentType = "application/octet-stream";

            if (extension == ".jpg" || extension == ".jpeg") {
                contentType = "image/jpeg";
            }
            else if (extension == ".png") {
                contentType = "image/png";
            }
            else if (extension == ".webp") {
                contentType = "image/webp";
            }

            response.set_file_content(filePath.string(), contentType);
        }
    );

    // Submit a report using JSON.
    server.Post("/api/items",
        [&database](const httplib::Request& request,
                    httplib::Response& response) {

            try {
                json data = json::parse(request.body);

                Item item;

                item.item_type = data.value("item_type", "");
                item.item_name = data.value("item_name", "");
                item.category = data.value("category", "");
                item.description = data.value("description", "");
                item.item_date = data.value("item_date", "");
                item.item_time = data.value("item_time", "");
                item.location = data.value("location", "");
                item.contact = data.value("contact", "");
                item.comments = data.value("comments", "");
                item.image_path = data.value("image_path", "");
                item.status = "active";

                if (!validType(item.item_type) ||
                    item.item_name.empty() ||
                    item.category.empty() ||
                    item.description.empty() ||
                    item.item_date.empty() ||
                    item.location.empty() ||
                    item.contact.empty()) {

                    response.status = 400;
                    response.set_content(
                        R"({"error":"Invalid or missing required fields"})",
                        "application/json"
                    );
                    return;
                }

                if (!database.addItem(item)) {
                    response.status = 500;
                    response.set_content(
                        R"({"error":"Database insert failed"})",
                        "application/json"
                    );
                    return;
                }

                response.status = 201;
                response.set_content(
                    R"({"message":"Report saved successfully"})",
                    "application/json"
                );
            }
            catch (const std::exception&) {
                response.status = 400;
                response.set_content(
                    R"({"error":"Invalid JSON"})",
                    "application/json"
                );
            }
        }
    );

    // Submit a report with an optional image.
    server.Post("/api/items/upload",
        [&database](const httplib::Request& request,
                    httplib::Response& response) {

            try {
               auto getField = [&request](const std::string& key) {
    return request.form.get_field(key);
};

                Item item;

                item.item_type = getField("item_type");
                item.item_name = getField("item_name");
                item.category = getField("category");
                item.description = getField("description");
                item.item_date = getField("item_date");
                item.item_time = getField("item_time");
                item.location = getField("location");
                item.contact = getField("contact");
                item.comments = getField("comments");
                item.status = "active";

                if (!validType(item.item_type) ||
                    item.item_name.empty() ||
                    item.category.empty() ||
                    item.description.empty() ||
                    item.item_date.empty() ||
                    item.location.empty() ||
                    item.contact.empty()) {

                    response.status = 400;
                    response.set_content(
                        R"({"error":"Invalid or missing required fields"})",
                        "application/json"
                    );
                    return;
                }

               if (request.form.has_file("image")) {
    const auto& file = request.form.get_file("image");

                    std::string extension =
                        fs::path(file.filename).extension().string();

                    std::transform(
                        extension.begin(),
                        extension.end(),
                        extension.begin(),
                        ::tolower
                    );

                    if (extension != ".jpg" &&
                        extension != ".jpeg" &&
                        extension != ".png" &&
                        extension != ".webp") {

                        response.status = 400;
                        response.set_content(
                            R"({"error":"Unsupported image format"})",
                            "application/json"
                        );
                        return;
                    }

                    item.image_path =
                        "uploads/" + makeFilename(extension);

                    std::ofstream output(
                        item.image_path,
                        std::ios::binary
                    );

                    if (!output) {
                        response.status = 500;
                        return;
                    }

                    output.write(
                        file.content.data(),
                        file.content.size()
                    );

                    output.close();
                }

                if (!database.addItem(item)) {
                    response.status = 500;
                    response.set_content(
                        R"({"error":"Database insert failed"})",
                        "application/json"
                    );
                    return;
                }

                response.status = 201;
                response.set_content(
                    json({
                        {"message", "Report saved successfully"},
                        {"image_path", item.image_path}
                    }).dump(),
                    "application/json"
                );
            }
            catch (const std::exception&) {
                response.status = 400;
                response.set_content(
                    R"({"error":"Invalid form submission"})",
                    "application/json"
                );
            }
        }
    );

    // Get all reports, filter by type, and search.
    server.Get("/api/items",
        [&database](const httplib::Request& request,
                    httplib::Response& response) {

            std::string type = "all";
            std::string search = "";

            if (request.has_param("type")) {
                type = request.get_param_value("type");
            }

            if (request.has_param("search")) {
                search = request.get_param_value("search");
            }

            if (type != "all" && !validType(type)) {
                response.status = 400;
                response.set_content(
                    R"({"error":"Invalid type filter"})",
                    "application/json"
                );
                return;
            }

            auto items = database.getItems(type, search);

            json result = json::array();

            for (const auto& item : items) {
                result.push_back(itemToJson(item));
            }

            response.set_content(
                result.dump(4),
                "application/json"
            );
        }
    );

    // Get one report by ID.
    server.Get(R"(/api/items/(\d+))",
        [&database](const httplib::Request& request,
                    httplib::Response& response) {

            int id = std::stoi(request.matches[1]);

            Item item;

            if (!database.getItem(id, item)) {
                response.status = 404;
                response.set_content(
                    R"({"error":"Item not found"})",
                    "application/json"
                );
                return;
            }

            response.set_content(
                itemToJson(item).dump(4),
                "application/json"
            );
        }
    );

    // Update a report.
    server.Put(R"(/api/items/(\d+))",
        [&database](const httplib::Request& request,
                    httplib::Response& response) {

            try {
                int id = std::stoi(request.matches[1]);

                json data = json::parse(request.body);

                Item item;

                item.id = id;
                item.item_type = data.value("item_type", "");
                item.item_name = data.value("item_name", "");
                item.category = data.value("category", "");
                item.description = data.value("description", "");
                item.item_date = data.value("item_date", "");
                item.item_time = data.value("item_time", "");
                item.location = data.value("location", "");
                item.contact = data.value("contact", "");
                item.comments = data.value("comments", "");

                if (!validType(item.item_type) ||
                    item.item_name.empty() ||
                    item.category.empty() ||
                    item.description.empty() ||
                    item.item_date.empty() ||
                    item.location.empty() ||
                    item.contact.empty()) {

                    response.status = 400;
                    response.set_content(
                        R"({"error":"Invalid or missing fields"})",
                        "application/json"
                    );
                    return;
                }

                if (!database.updateItem(item)) {
                    response.status = 404;
                    response.set_content(
                        R"({"error":"Item not found or update failed"})",
                        "application/json"
                    );
                    return;
                }

                response.set_content(
                    R"({"message":"Item updated successfully"})",
                    "application/json"
                );
            }
            catch (const std::exception&) {
                response.status = 400;
                response.set_content(
                    R"({"error":"Invalid update request"})",
                    "application/json"
                );
            }
        }
    );

    // Delete a report.
    server.Delete(R"(/api/items/(\d+))",
        [&database](const httplib::Request& request,
                    httplib::Response& response) {

            int id = std::stoi(request.matches[1]);

            if (!database.deleteItem(id)) {
                response.status = 404;
                response.set_content(
                    R"({"error":"Item not found"})",
                    "application/json"
                );
                return;
            }

            response.set_content(
                R"({"message":"Item deleted successfully"})",
                "application/json"
            );
        }
    );

    std::cout << "\nLost and Found backend\n";
    std::cout << "http://localhost:8080\n";
    std::cout << "Press Ctrl+C to stop.\n\n";

    if (!server.listen("127.0.0.1", 8080)) {
        std::cerr << "Could not start server.\n";
        return 1;
    }

    return 0;
}