#pragma once
#include <fstream>
#include <string>

namespace peerlink {

class MetricsLogger {
public:
    explicit MetricsLogger(const std::string& path) : out_(path, std::ios::out | std::ios::trunc) {
        if (out_.is_open()) {
            out_ << "event,value,unit\n";
        }
    }

    bool log(const std::string& event, double value, const std::string& unit) {
        if (!out_.is_open()) return false;
        out_ << event << "," << value << "," << unit << "\n";
        out_.flush();
        return out_.good();
    }

private:
    std::ofstream out_;
};

} // namespace peerlink
