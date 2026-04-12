#pragma once

#include "vectorlite/vector_record.hpp"
#include <vector>
#include <string>
#include <unordered_map>
#include <optional>
#include <stdexcept>

namespace vectorlite {

/**
 * @brief In-memory storage for VectorRecords with validation of vector dimensions and unique IDs.
 */
class VectorStore {
public:
    VectorStore() = default;

    /**
     * @brief Adds a record to the vector store.
     * @param record The VectorRecord to add.
     * @throws std::invalid_argument if the embedding is empty, if its dimension mismatches
     *         existing records, or if the ID already exists.
     */
    void add(const VectorRecord& record);

    /**
     * @brief Gets a record by its unique ID.
     * @param id The record ID.
     * @return std::optional containing the record if found, or std::nullopt.
     */
    std::optional<VectorRecord> get(const std::string& id) const;

    /**
     * @brief Removes a record by its unique ID.
     * @param id The record ID.
     * @return true if the record was found and removed, false otherwise.
     */
    bool remove(const std::string& id);

    /**
     * @brief Returns a reference to all stored records.
     * @return const std::vector<VectorRecord>&
     */
    const std::vector<VectorRecord>& all() const;

    /**
     * @brief Returns the number of records in the store.
     * @return size_t
     */
    size_t size() const;

    /**
     * @brief Returns the expected embedding dimension of the store.
     *        If empty, returns 0.
     * @return size_t
     */
    size_t dimension() const;

    /**
     * @brief Sets the expected embedding dimension (typically used when loading from persistent storage).
     * @param dim Expected dimension.
     */
    void set_dimension(size_t dim);

    /**
     * @brief Clears the store.
     */
    void clear();

private:
    std::vector<VectorRecord> m_records;
    std::unordered_map<std::string, size_t> m_id_to_index;
    size_t m_dimension = 0;
};

} // namespace vectorlite
