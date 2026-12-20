#include "services/benchmark.hpp"
#include "engine/custom_difficulty.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    services::BenchmarkConfig config;
    int custom_columns = -1;
    int custom_rows = -1;
    int custom_mines = -1;
    for (int argument = 1; argument + 1 < argc; ++argument) {
        const std::string option = argv[argument];
        if (option == "--games") {
            config.games_per_difficulty = static_cast<std::size_t>(std::strtoull(argv[++argument], nullptr, 10));
        } else if (option == "--output") {
            config.csv_path = argv[++argument];
        } else if (option == "--seed") {
            config.seed = std::strtoull(argv[++argument], nullptr, 10);
        } else if (option == "--cols") {
            custom_columns = std::atoi(argv[++argument]);
        } else if (option == "--rows") {
            custom_rows = std::atoi(argv[++argument]);
        } else if (option == "--mines") {
            custom_mines = std::atoi(argv[++argument]);
        }
    }
    if (custom_columns != -1 || custom_rows != -1 || custom_mines != -1) {
        if (!engine::valid_custom_difficulty(custom_columns, custom_rows, custom_mines)) {
            std::cerr << "Custom benchmark requires valid --cols, --rows, and --mines values.\n";
            return 2;
        }
        config.custom_difficulty = engine::Difficulty{"Custom", custom_columns, custom_rows, custom_mines};
    }
    const auto rows = services::BenchmarkRunner::run(config);
    std::cout << "difficulty,wins,games,win_rate,normal_ms,guess_free_ms\n";
    for (const services::BenchmarkRow& row : rows) {
        std::cout << row.difficulty << ',' << row.wins << ',' << row.games << ','
                  << row.win_rate << ',' << row.normal_generation_ms << ','
                  << row.guess_free_generation_ms << '\n';
    }
    if (!config.csv_path.empty()) {
        std::cout << "CSV written to " << config.csv_path << '\n';
    }
    return 0;
}
