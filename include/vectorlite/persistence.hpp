#pragma once

#include "vectorlite/vector_store.hpp"
#include <string>

namespace vectorlite {

/**
 * @brief Serializes a VectorStore to a file in JSON format.
 * @param path File path to save.
 * @param store The VectorStore to serialize.
 * @throws std::runtime_error if the file cannot be written to.
 */
void saveJson(const std::string& path, const VectorStore& store);

/**
 * @brief Deserializes and loads a VectorStore from a JSON file.
 *        Validates dimension alignment and structural schema.
 * @param path File path to load.
 * @return VectorStore loaded with records.
 * @throws std::runtime_error if the file cannot be opened.
 * @throws std::invalid_argument if the JSON is malformed or dimension validation fails.
 */
VectorStore loadJson(const std::string& path);

} // namespace vectorlite
