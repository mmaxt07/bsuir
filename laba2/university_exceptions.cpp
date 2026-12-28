#include "university_base.h"

namespace univ::exceptions {

UniversityException::UniversityException(const std::string& message)
    : std::runtime_error(message) {}

} // namespace univ::exceptions