#include "vectorlite/similarity.hpp"
#include <cmath>
#include <stdexcept>
#include <sstream>

namespace vectorlite {

double dotProduct(const std::vector<float>& a, const std::vector<float>& b) {
    if (a.size() != b.size()) {
        std::stringstream ss;
        ss << "Vector dimension mismatch in dotProduct. Vector A size: " << a.size()
           << ", Vector B size: " << b.size();
        throw std::invalid_argument(ss.str());
    }

    double sum = 0.0;
    const size_t size = a.size();
    for (size_t i = 0; i < size; ++i) {
        sum += static_cast<double>(a[i]) * static_cast<double>(b[i]);
    }
    return sum;
}

double norm(const std::vector<float>& a) {
    double sum = 0.0;
    const size_t size = a.size();
    for (size_t i = 0; i < size; ++i) {
        sum += static_cast<double>(a[i]) * static_cast<double>(a[i]);
    }
    return std::sqrt(sum);
}

double cosineSimilarity(const std::vector<float>& a, const std::vector<float>& b) {
    if (a.size() != b.size()) {
        std::stringstream ss;
        ss << "Vector dimension mismatch in cosineSimilarity. Vector A size: " << a.size()
           << ", Vector B size: " << b.size();
        throw std::invalid_argument(ss.str());
    }

    double norm_a = norm(a);
    double norm_b = norm(b);

    if (norm_a == 0.0 || norm_b == 0.0) {
        return 0.0;
    }

    double dot = dotProduct(a, b);
    return dot / (norm_a * norm_b);
}

} // namespace vectorlite
