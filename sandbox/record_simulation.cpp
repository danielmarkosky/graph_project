#include <boost/program_options.hpp>
#include <filesystem>
#include <iostream>
#include <nlohmann/json.hpp>

#include "../src/simulation.h"
#include "../src/utils.h"

// Runs one simulation and records every iteration to a JSON file that
// viewer/index.html plays back.

namespace po = boost::program_options;

int main(int argc, char** argv) {
    duck::SimulationSettings s;
    s.max_iterations = 200;
    std::string output = "results/recording_" + duck::get_unique_name() + ".json";

    po::options_description options("Options");
    options.add_options()("help,h", "show this help")(
        "structure", po::value(&s.structure)->default_value(s.structure),
        "starting structure: random star preferential communities cliques")(
        "nodes", po::value(&s.num_nodes)->default_value(s.num_nodes),
        "number of nodes")(
        "edges", po::value(&s.num_edges)->default_value(s.num_edges),
        "number of edges in the starting graph")(
        "groups", po::value(&s.num_groups)->default_value(s.num_groups),
        "groups for communities and cliques")(
        "fraction-inside",
        po::value(&s.fraction_inside)->default_value(s.fraction_inside),
        "share of edges inside groups for communities")(
        "model", po::value(&s.model)->default_value(s.model),
        "distance (edges appear with c / d^2) or simple (constant p-add)")(
        "strength", po::value(&s.strength)->default_value(s.strength),
        "c in c / d^2, distance model")(
        "p-add", po::value(&s.p_add)->default_value(s.p_add),
        "probability that an edge appears, simple model")(
        "p-remove", po::value(&s.p_remove)->default_value(s.p_remove),
        "probability that an edge disappears")(
        "max-iterations",
        po::value(&s.max_iterations)->default_value(s.max_iterations),
        "stop after this many iterations")(
        "keep-going", "keep iterating after the graph splits")(
        "output,o", po::value(&output), "recording file to write");

    po::variables_map vm;
    try {
        po::store(po::parse_command_line(argc, argv, options), vm);
        po::notify(vm);
    } catch (const po::error& e) {
        std::cerr << e.what() << "\n\n" << options << std::endl;
        return 1;
    }
    if (vm.count("help")) {
        std::cout << options << std::endl;
        return 0;
    }

    nlohmann::json recording;
    try {
        recording = duck::record_simulation(s, vm.count("keep-going") > 0);
    } catch (const std::invalid_argument& e) {
        std::cerr << "Invalid settings: " << e.what() << std::endl;
        return 1;
    }

    std::filesystem::path path(output);
    std::string directory = path.parent_path().string();
    if (directory.empty()) {
        directory = ".";
    }
    duck::create_directory(directory);
    duck::write_json_to_file(recording, directory, path.filename().string());

    const auto& iterations = recording["iterations"];
    bool split = !iterations.empty() and !iterations.back()["connected"];
    std::cout << "Recorded " << iterations.size() << " iterations"
              << (split ? ", the graph split." : ".") << "\nWrote " << output
              << "\nOpen viewer/index.html in a browser and load this file."
              << std::endl;
}
