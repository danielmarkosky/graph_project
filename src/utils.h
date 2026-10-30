#pragma once

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <random>
#include <sstream>
#include <string>
#include <unordered_map>

namespace duck {

// Random engine behind all the random functions; one per thread.
std::mt19937& random_engine();

bool chance_with_probability(double);

// Uniformly random integer from [min, max].
int random_int(int min, int max);

std::string get_unique_name();

nlohmann::json get_json_from_map(
    const std::unordered_map<std::string, std::unordered_map<int, double>>&);

nlohmann::json get_json_from_vector(const std::vector<std::pair<int, int>>&);

void create_directory(const std::string& path);

void write_json_to_file(const nlohmann::json&, const std::string& path,
                        const std::string& filename);

}  // namespace duck
