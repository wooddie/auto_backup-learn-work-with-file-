#include <iostream>
#include <filesystem>
#include <chrono>
#include <format>
#include <string>
#include <fstream>
#include <mutex>
#include <thread>
#include <sstream>
#include <ctime>
#include <iomanip>

namespace fs = std::filesystem;

void log_message(const std::string& message)
{
    static std::mutex log_mtx;
    std::lock_guard<std::mutex> lock(log_mtx);

    std::ofstream log_file("log.txt", std::ios::app);
    const auto now = std::chrono::system_clock::now();
    auto now_sec = std::chrono::floor<std::chrono::seconds>(now);
    log_file << std::format("{:%d-%m-%Y %H:%M:%S} ", now_sec) << ": " << message << "\n";
}

void check_database(const fs::path& source)
{
    std::ifstream ifs(source, std::ios::in);
    if (!fs::exists(source) || !ifs.is_open())
    {
        log_message("Database does not exist.");
        std::cerr << "Database does not exist.\n";
        return;
    }

    ifs.close();
}

bool is_drive_ready(const fs::path& p)
{
    const fs::path root = p.root_path();
    return fs::exists(root);
}

bool safe_create_directory(const fs::path& p, const std::string& cont)
{
    if (!is_drive_ready(p.root_path()))
    {
        log_message("FAILED: " + p.root_path().string() + " is not accessible.");
        std::cerr << cont << " FAILED: " << p.root_path() << " is not accessible.\n";
        return false;
    }

    std::error_code ec;
    const bool created = fs::create_directories(p, ec);

    if (ec)
    {
        log_message(ec.message());

        std::cerr << cont << " FAILED: " << ec.message() << " (Code: " << ec.value() << ")" << "\n";
        return false;
    }

    log_message(cont + (created ? ": Created." : ": Already exists."));
    std::cout << cont << (created ? ": Created.\n" : ": Already exists.\n");

    return true;
}

void perform_backup(const fs::path& source, const fs::path& destination, const std::string& name)
{
    if (!safe_create_directory(destination.parent_path(), name))
    {
        return;
    }

    std::error_code ec;
    const auto space_info = fs::space(destination.root_path(), ec);
    if (ec)
    {
        log_message(name + " FAILED: Cannot check disk space: " + ec.message());
        return;
    }

    if (space_info.available < fs::file_size(source))
    {
        log_message(name + " FAILED: Not enough space.");
        return;
    }

    try
    {
        fs::copy_file(source, destination, fs::copy_options::overwrite_existing);
        log_message(name + " backup created successfully.");
        std::cout << name << " backup successful.\n";
    }
    catch (const fs::filesystem_error& e)
    {
        log_message(name + " FAILED: " + e.what());
    }
}

std::chrono::system_clock::time_point parse_date(const std::string& date_str)
{
    std::tm tm = {};
    std::istringstream ss(date_str);

    ss >> std::get_time(&tm, "%d-%m-%Y");

    if (ss.fail())
    {
        return std::chrono::system_clock::time_point::min();
    }

    std::time_t tt = std::mktime(&tm);

    return std::chrono::system_clock::from_time_t(tt);
}

struct backupConfig
{
    fs::path root;
    std::string name;
    int retention_days = 30;

    void cleanup() const
    {
        for (const auto& entry : fs::directory_iterator(root))
        {
            if (entry.is_directory())
            {
                auto folder_time = parse_date(entry.path().filename().string());

                if (folder_time == std::chrono::system_clock::time_point::min())
                {
                    continue;
                }
                auto now = std::chrono::system_clock::now();

                auto diff = std::chrono::duration_cast<std::chrono::days>(now - folder_time).count();

                if (diff > retention_days)
                {
                    fs::remove_all(entry.path());
                }
            }
        }
    }

    [[nodiscard]] fs::path get_destination(const std::string& date) const
    {
        return root / date / "backup_database.db";
    }
};

int main()
{
    const fs::path source = "C:/Users/Aser020/Documents/task_flow/task_flow/database.db";

    const std::string formatted = std::format("{:%d-%m-%Y}", std::chrono::system_clock::now());

    const std::vector<backupConfig> configs = {
        {"D:\\backup", "Local"},
        {"E:\\database_backup", "Main"}
    };

    std::vector<std::jthread> workers;

    for (const auto& config : configs)
    {
        config.cleanup();

        workers.emplace_back(perform_backup, source, config.get_destination(formatted), config.name);
    }

    return 0;
}
