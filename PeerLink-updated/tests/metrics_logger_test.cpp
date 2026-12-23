#include "metrics_logger.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
#include <string>

int main() {
    const std::string log_path = "metrics_tc19.csv";
    {
        peerlink::MetricsLogger logger(log_path);
        assert(logger.log("chat_latency", 12.4, "ms"));
        assert(logger.log("download_throughput", 19.91, "MiB/s"));
        assert(logger.log("failover_recovery", 420.0, "ms"));
    }

    std::ifstream in(log_path);
    assert(in.is_open());

    std::string line;
    int lines = 0;
    while (std::getline(in, line)) {
        std::cout << line << "\n";
        ++lines;
    }

    assert(lines == 4); // header + 3 metric rows
    std::cout << "\nTC-19 metrics logger tests passed\n";
    return 0;
}
