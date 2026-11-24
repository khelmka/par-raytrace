#pragma once

#include <map>
#include <string_view>
#include <unordered_map>

namespace prt {
enum class JobAssignmentScheme {
  /// @brief (default) contains a queue of job descriptions that a set of workers will work through
  kDynamic,

  /// @brief cost of work is determined in the near-term and assigned appropriately
  kMixed,

  /// @brief complete, compile-time static job assignment
  kStatic,
};

using namespace std::literals::string_view_literals;
/// @brief maps a command line flag, eg. "--dynamic" to a valid JobAssignmentScheme
inline const std::unordered_map<std::string_view, JobAssignmentScheme> cmdlArgSchemeMap {
    std::make_pair("--dynamic"sv, JobAssignmentScheme::kDynamic),  // dynamic job assignment scheme
    std::make_pair("--mixed", JobAssignmentScheme::kMixed),        // mixed dynamic/static job assignment scheme
    std::make_pair("--static", JobAssignmentScheme::kStatic),      // static job assignment scheme
    std::make_pair("-D"sv, JobAssignmentScheme::kDynamic),         // shorthand for --dynamic
    std::make_pair("-M", JobAssignmentScheme::kMixed),             // shorthand for --mixed
    std::make_pair("-S", JobAssignmentScheme::kStatic),            // shorthand for --static
};

inline const std::map<JobAssignmentScheme, std::string_view> schemeTypeNameMap {
    std::make_pair(JobAssignmentScheme::kDynamic, "Dynamic"sv),
    std::make_pair(JobAssignmentScheme::kMixed, "Mixed"sv),
    std::make_pair(JobAssignmentScheme::kStatic, "Static"sv),
};
}  // namespace prt