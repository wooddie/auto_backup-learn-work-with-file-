#include <iostream>
#include <filesystem>
#include <chrono>
#include <format>
#include <string>
#include <fstream>

namespace fs = std::filesystem;

void log_message(const std::string& message)
{
    std::ofstream log_file("log.txt", std::ios::app);
    log_file << std::format("{:%d-%m-%Y %H:%M:%S} ", std::chrono::system_clock::now()) << message << "\n";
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

        std::cerr << cont << " FAILED: " << ec.message()
            << " (Code: " << ec.value() << ")" << "\n";
        return false;
    }

    log_message(cont + (created ? ": Created." : ": Already exists."));
    std::cout << cont << (created ? ": Created.\n" : ": Already exists.\n");

    return true;
}

int main()
{
    int choice = 0;
    std::cout << "Enter 1 to backup database | 0 to exit.\n";
    std::cin >> choice;

    switch (choice)
    {
    case 1:
        {
            fs::path source = "C:/Users/Aser020/Documents/task_flow/task_flow/database.db";
            std::ifstream ifs(source, std::ios::in);
            if (!fs::exists(source) || !ifs.is_open())
            {
                log_message("Database does not exist.");
                std::cerr << "Database does not exist.\n";
                return 1;
            }

            ifs.close();

            auto now = std::chrono::system_clock::now();
            std::string formatted = std::format("{:%d-%m-%Y}", now);

            fs::path backup_root = "E:\\database_backup";
            fs::path backup_root_local = "D:\\backup";
            fs::path target_dir = backup_root / formatted;
            fs::path target_dir_local = backup_root_local / formatted;
            fs::path destination = target_dir / "database_backup.db";
            fs::path destination_local = target_dir_local / "database_backup.db";

            if (safe_create_directory(target_dir, "Main directory"))
            {
                try
                {
                    auto space_info = fs::space(target_dir.root_path());
                    if (space_info.available < file_size(source))
                    {
                        log_message("Not enough space on main disk.");
                        std::cerr << "Not enough space on main disk.\n";
                        return 1;
                    }

                    fs::copy_file(source, destination, fs::copy_options::overwrite_existing);
                    log_message("Main database backup created.");
                    std::cout << "Main database backup created.\n";
                }
                catch (const fs::filesystem_error& e)
                {
                    log_message("Main backup failed.");
                    std::cerr << "Main backup failed: " << e.what() << '\n';
                }
            }
            else
            {
                log_message("Skipping main backup.");
                std::cerr << "Skipping main backup.\n";
            }

            if (safe_create_directory(target_dir_local, "Local directory"))
            {
                try
                {
                    auto space_info_local = fs::space(target_dir_local.root_path());
                    if (space_info_local.available < file_size(source))
                    {
                        log_message("Not enough space on local disk.");
                        std::cerr << "Not enough space.\n";
                        return 1;
                    }

                    fs::copy_file(source, destination_local, fs::copy_options::overwrite_existing);
                    log_message("Local directory backup created.");
                    std::cout << "Local directory backup created.\n";
                }
                catch (const fs::filesystem_error& e)
                {
                    log_message("Local backup failed.");
                    std::cerr << "Local backup failed: " << e.what() << '\n';
                }
            }
            else
            {
                log_message("Skipping local backup.");
                std::cerr << "Skipping local backup.\n";
            }

            break;
        }

    case 0:
        std::exit(0);

    default:
        std::cerr << "Invalid choice.\n";
        break;
    }

    system("pause");

    return 0;
}
