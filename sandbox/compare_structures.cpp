#include <algorithm>
#include <atomic>
#include <boost/program_options.hpp>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <mutex>
#include <nlohmann/json.hpp>
#include <thread>
#include <vector>

#include "../src/simulation.h"
#include "../src/utils.h"

// Compares how long different starting structures stay connected under the
// distance model (edges appear with c / d^2). Runs every combination of
// --structures, --strengths and --p-removes --runs times and writes all the
// iteration counts to results.json, so the whole distribution can be plotted.

namespace po = boost::program_options;

struct Job {
    duck::SimulationSettings settings;
    std::vector<int> iterations;
    int num_still_connected = 0;
};

void run_job(Job& job, int runs) {
    for (int ii = 0; ii < runs; ii++) {
        auto graph = duck::make_simulation(job.settings);
        job.iterations.push_back(duck::run_until_disconnected(
            *graph, job.settings.max_iterations));
        if (graph->isConnected()) {
            job.num_still_connected++;
        }
    }
    std::sort(job.iterations.begin(), job.iterations.end());
}

int main(int argc, char** argv) {
    duck::SimulationSettings base;
    std::vector<std::string> structures = duck::structure_names();
    std::vector<double> strengths = {0.02, 0.05, 0.1};
    std::vector<double> p_removes = {0.05};
    int runs = 200;
    int num_threads = std::max(1u, std::thread::hardware_concurrency());
    std::string output_dir =
        "results/compare_structures" + duck::get_unique_name();

    po::options_description options("Options");
    options.add_options()("help,h", "show this help")(
        "structures", po::value(&structures)->multitoken(),
        "starting structures: random star preferential communities cliques")(
        "nodes", po::value(&base.num_nodes)->default_value(base.num_nodes),
        "number of nodes")(
        "edges", po::value(&base.num_edges)->default_value(base.num_edges),
        "number of edges in every starting graph")(
        "groups", po::value(&base.num_groups)->default_value(base.num_groups),
        "groups for communities and cliques")(
        "fraction-inside",
        po::value(&base.fraction_inside)->default_value(base.fraction_inside),
        "share of edges inside groups for communities")(
        "strengths", po::value(&strengths)->multitoken(),
        "values of c in c / d^2 (default 0.02 0.05 0.1)")(
        "p-removes", po::value(&p_removes)->multitoken(),
        "probabilities that an edge disappears (default 0.05)")(
        "runs", po::value(&runs)->default_value(runs),
        "simulations per combination")(
        "max-iterations",
        po::value(&base.max_iterations)->default_value(base.max_iterations),
        "stop a simulation after this many iterations")(
        "threads", po::value(&num_threads)->default_value(num_threads),
        "worker threads")("output-dir", po::value(&output_dir),
                          "where to write results.json");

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

    std::vector<Job> jobs;
    for (const auto& structure : structures) {
        for (double p_remove : p_removes) {
            for (double strength : strengths) {
                Job job;
                job.settings = base;
                job.settings.structure = structure;
                job.settings.p_remove = p_remove;
                job.settings.strength = strength;
                try {
                    duck::start_graph(job.settings);
                } catch (const std::invalid_argument& e) {
                    std::cerr << "Invalid settings for " << structure << ": "
                              << e.what() << std::endl;
                    return 1;
                }
                jobs.push_back(job);
            }
        }
    }

    auto start = std::chrono::steady_clock::now();
    std::cout << "Running " << jobs.size() << " combinations x " << runs
              << " runs on " << num_threads << " threads..." << std::endl;

    std::atomic<size_t> next_job(0);
    std::mutex cout_mutex;
    {
        std::vector<std::jthread> workers;
        for (int ii = 0; ii < num_threads; ii++) {
            workers.emplace_back([&] {
                for (size_t jj = next_job++; jj < jobs.size();
                     jj = next_job++) {
                    run_job(jobs[jj], runs);
                    std::lock_guard lock(cout_mutex);
                    std::cout << "  done " << jobs[jj].settings.structure
                              << ", c = " << jobs[jj].settings.strength
                              << ", p_remove = " << jobs[jj].settings.p_remove
                              << std::endl;
                }
            });
        }
    }

    nlohmann::json results = {{"settings", duck::settings_to_json(base)},
                              {"runs", runs},
                              {"results", nlohmann::json::array()}};
    results["settings"].erase("structure");
    results["settings"].erase("strength");
    results["settings"].erase("p_remove");

    std::cout << "\nIterations until disconnected (cap "
              << base.max_iterations << ")\n"
              << std::left << std::setw(14) << "structure" << std::right
              << std::setw(10) << "p_remove" << std::setw(8) << "c"
              << std::setw(8) << "25%" << std::setw(8) << "median"
              << std::setw(8) << "75%" << std::setw(16) << "still connected"
              << "\n";
    for (const auto& job : jobs) {
        const auto& its = job.iterations;
        int median = its[its.size() / 2];
        results["results"].push_back(
            {{"structure", job.settings.structure},
             {"p_remove", job.settings.p_remove},
             {"strength", job.settings.strength},
             {"median", median},
             {"num_still_connected", job.num_still_connected},
             {"iterations", its}});
        std::cout << std::left << std::setw(14) << job.settings.structure
                  << std::right << std::setw(10) << job.settings.p_remove
                  << std::setw(8) << job.settings.strength << std::setw(8)
                  << its[its.size() / 4] << std::setw(8) << median
                  << std::setw(8) << its[3 * its.size() / 4] << std::setw(16)
                  << job.num_still_connected << "\n";
    }

    duck::create_directory(output_dir);
    duck::write_json_to_file(results, output_dir, "results.json");
    auto seconds = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::steady_clock::now() - start);
    std::cout << "\nWrote " << output_dir << "/results.json in "
              << seconds.count() << " s" << std::endl;
}
