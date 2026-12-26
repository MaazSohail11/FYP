#pragma once

#include <string>

namespace fyp_prototype {

// Minimal thread-safe logger: stderr + optional file (%APPDATA%\FYP Prototype\fyp_prototype.log).
void logInit(const std::wstring& filePath);
void logInfo(const std::string& msg);
void logError(const std::string& msg);

// UTF-8 <-> UTF-16 helpers used across the Windows code.
std::string toUtf8(const std::wstring& w);
std::wstring toWide(const std::string& s);

// Directory that contains the running executable (with trailing backslash).
std::wstring exeDirectory();
// %APPDATA%\FYP Prototype\ (created on demand, trailing backslash).
std::wstring appDataDirectory();

}  // namespace fyp_prototype
