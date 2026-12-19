// INCLUDES //
#include <iostream>
#include <filesystem>
#include <string>
#include <string_view>
#include <optional>
#include <vector>
#include <cstdint>
#include <cstdlib>

// CONFIG //
namespace file_system = std::filesystem;
constexpr std::string_view EXIT_KEY {"#exit"};

// TYPES //
enum class analysis_mode {
    file_analysis,
    directory_analysis
};

enum class page {
    mode_chooser,
    path_chooser,
    stat_displayer,
    exit
};

struct file_data {
    std::string file_name {};
    std::string file_ext {};
    std::uintmax_t file_size {0};
};

struct context_container {
    analysis_mode chosen_mode;
    file_system::path target_path;
    std::vector<file_data> stored_data;
};

// HELPER FUNCTIONS //
bool is_valid_path(const file_system::path& path_arg) {
    std::error_code err_code;
    const auto status = file_system::status(path_arg, err_code);
    if (err_code) return false;
    return status.type() == file_system::file_type::regular || status.type() == file_system::file_type::directory;
}

std::optional<std::string> prompt_input(std::string_view msg) {
    std::cout << msg;
    std::string input {};
    if (!std::getline(std::cin, input) || input == EXIT_KEY) return std::nullopt;
    return input;
}

// ANALYSIS FUNCTIONS //
void analyse_file(context_container& context_arg, const file_system::path& path_arg) {
    std::error_code err_code;
    std::uintmax_t calculated_size = file_system::file_size(path_arg, err_code);

    context_arg.stored_data.push_back(file_data {
        .file_name = path_arg.filename().string(),
        .file_ext = path_arg.extension().string(),
        .file_size = (err_code) ? 0 : calculated_size
    });
}

void analyse_directory(context_container& context_arg, const file_system::path& path_arg) {
    std::error_code err_code;

    file_system::directory_iterator path_iterator(path_arg, err_code);
    if (err_code) {
        std::cerr << "[error]: " << err_code.message() << '\n';
        return;
    }

    for (const auto& entry : path_iterator) {
        if (file_system::is_regular_file(entry, err_code) && !err_code) {
            analyse_file(context_arg, entry.path());
        }
    }
}

// PAGES //
page mode_chooser_page(context_container& context_arg) {
    context_arg.stored_data.clear();

    std::cout << "\nthere are two analysis modes to choose from: file analysis | directory analysis.\n"
              << "type in 'file' to analyse a single file, and type in 'dir' to analyse every file inside the given directory\n\n";
    
    while (const auto returned_input = prompt_input("[enter choice]: ")) {
        if (!returned_input) break;

        if (returned_input == "file") {
            context_arg.chosen_mode = analysis_mode::file_analysis;
            return page::path_chooser;
        } else if (returned_input == "dir") {
            context_arg.chosen_mode = analysis_mode::directory_analysis;
            return page::path_chooser;
        }

        std::cout << "please type a valid mode.\n";
    }

    return page::exit;
}

page path_chooser_page(context_container& context_arg) {
    std::string_view msg {(context_arg.chosen_mode == analysis_mode::file_analysis) ? "[enter file path]: " : "[enter dir path]: "};
    std::error_code err_code;

    while (const auto returned_input = prompt_input(msg)) {
        if (!returned_input) break;
        file_system::path given_path {*returned_input};

        if (!is_valid_path(given_path) || 
           (file_system::is_regular_file(given_path, err_code) && !err_code && context_arg.chosen_mode == analysis_mode::directory_analysis) || 
           (file_system::is_directory(given_path, err_code) && !err_code && context_arg.chosen_mode == analysis_mode::file_analysis)) {
            std::cout << "please input a valid path\n";
            continue;
        }

        if (file_system::is_regular_file(given_path)) {
            analyse_file(context_arg, given_path);
        } else {
            analyse_directory(context_arg, given_path);
        }

        return page::stat_displayer;
    }

    return page::exit;
}

page stat_displayer_page(context_container& context_arg) {
    std::cout << '\n';

    for (size_t idx = 0; idx < context_arg.stored_data.size(); idx++) {
        const auto& file = context_arg.stored_data[idx];

        std::cout << '[' << (idx + 1) << "]:\n "
                  << "\t> File Name: " << file.file_name << '\n'
                  << "\t> File Extension: " << file.file_ext << '\n'
                  << "\t> File Size: " << file.file_size << " B\n";
    }

    std::cout << '\n';
    return page::mode_chooser;
}

// MAIN //
void init_application() {
    page current_page = page::mode_chooser;
    context_container context {};

    std::cout << "type #exit for any input prompt to exit out of this program.\n";

    while (current_page != page::exit) {
        switch (current_page) {
        case page::mode_chooser:
            current_page = mode_chooser_page(context);
            break;
        case page::path_chooser:
            current_page = path_chooser_page(context);
            break;
        case page::stat_displayer:
            current_page = stat_displayer_page(context);
            break;
        case page::exit:
            break;
        }
    }
    
}

int main() {
    try {
        init_application();
    } catch(const std::exception& err) {
        std::cerr << "[error]: " << err.what() << '\n';
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
