#pragma once

#include "vectorlite/vector_record.hpp"
#include <unordered_map>
#include <string>

namespace vectorlite {

/**
 * @brief Evaluates whether a VectorRecord satisfies a set of key-value metadata filters.
 *        To match, the record must contain all keys in the filter, and their values must match exactly.
 *        If the filters map is empty, this matches all records.
 * @param record The record to test.
 * @param filters Key-value criteria.
 * @return true if matched, false otherwise.
 */
bool matches(const VectorRecord& record, const std::unordered_map<std::string, std::string>& filters);

} // namespace vectorlite
