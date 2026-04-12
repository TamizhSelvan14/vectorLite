#include "vectorlite/metadata_filter.hpp"

namespace vectorlite {

bool matches(const VectorRecord& record, const std::unordered_map<std::string, std::string>& filters) {
    if (filters.empty()) {
        return true;
    }

    for (const auto& [key, value] : filters) {
        auto it = record.metadata.find(key);
        if (it == record.metadata.end()) {
            return false; // Key missing in record metadata
        }
        if (it->second != value) {
            return false; // Mismatched value
        }
    }

    return true;
}

} // namespace vectorlite
