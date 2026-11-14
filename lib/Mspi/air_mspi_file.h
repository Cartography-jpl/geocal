#pragma once
#include <string>
#include <filesystem>

namespace GeoCal {

//-----------------------------------------------------------------------
/// Normalize a path without looking at the file system (it might not
/// exist, and we don't want symbolic links followed): "." and "name/.."
/// are removed. This is std::filesystem::path::lexically_normal, except
/// that a trailing separator is dropped ("a/b/.." gives "a", not "a/"),
/// as the copy of Boost 1.61's lexically_normal this used to be did.
//-----------------------------------------------------------------------

std::filesystem::path lexically_normal(const std::filesystem::path& p);
std::string air_mspi_permanent_file_name(const std::string& Fname);
std::string air_mspi_local_file_name(const std::string& Fname);
}
