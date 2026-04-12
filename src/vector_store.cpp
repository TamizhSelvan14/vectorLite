#include "vectorlite/vector_store.hpp"
#include <sstream>

namespace vectorlite {

void VectorStore::add(const VectorRecord& record) {
    if (record.embedding.empty()) {
        throw std::invalid_argument("Cannot add record with an empty embedding.");
    }

    if (m_id_to_index.find(record.id) != m_id_to_index.end()) {
        throw std::invalid_argument("Record with ID '" + record.id + "' already exists.");
    }

    if (m_dimension == 0) {
        m_dimension = record.embedding.size();
    } else if (record.embedding.size() != m_dimension) {
        std::stringstream ss;
        ss << "Embedding dimension mismatch. Expected: " << m_dimension 
           << ", Got: " << record.embedding.size();
        throw std::invalid_argument(ss.str());
    }

    m_records.push_back(record);
    m_id_to_index[record.id] = m_records.size() - 1;
}

std::optional<VectorRecord> VectorStore::get(const std::string& id) const {
    auto it = m_id_to_index.find(id);
    if (it == m_id_to_index.end()) {
        return std::nullopt;
    }
    return m_records[it->second];
}

bool VectorStore::remove(const std::string& id) {
    auto it = m_id_to_index.find(id);
    if (it == m_id_to_index.end()) {
        return false;
    }

    size_t index_to_remove = it->second;

    // Erase the record from the vector
    m_records.erase(m_records.begin() + index_to_remove);

    // Erase from the ID map
    m_id_to_index.erase(it);

    // Update index mapping for elements after the removed item
    for (size_t i = index_to_remove; i < m_records.size(); ++i) {
        m_id_to_index[m_records[i].id] = i;
    }

    // Reset dimension if store becomes empty
    if (m_records.empty()) {
        m_dimension = 0;
    }

    return true;
}

const std::vector<VectorRecord>& VectorStore::all() const {
    return m_records;
}

size_t VectorStore::size() const {
    return m_records.size();
}

size_t VectorStore::dimension() const {
    return m_dimension;
}

void VectorStore::set_dimension(size_t dim) {
    if (!m_records.empty() && dim != m_dimension) {
        std::stringstream ss;
        ss << "Cannot change dimension of non-empty VectorStore. Current: " << m_dimension 
           << ", Requested: " << dim;
        throw std::invalid_argument(ss.str());
    }
    m_dimension = dim;
}

void VectorStore::clear() {
    m_records.clear();
    m_id_to_index.clear();
    m_dimension = 0;
}

} // namespace vectorlite
