#include "utils.h"

#include <flutter_windows.h>
#include <io.h>
#include <stdio.h>
#include <windows.h>

#include <iostream>

namespace {

constexpr wchar_t kWindowStateRegKey[] =
    L"Software\\Celechron";
constexpr wchar_t kWindowWidthRegValue[] = L"WindowWidth";
constexpr wchar_t kWindowHeightRegValue[] = L"WindowHeight";

}  // namespace

void CreateAndAttachConsole() {
  if (::AllocConsole()) {
    FILE *unused;
    if (freopen_s(&unused, "CONOUT$", "w", stdout)) {
      _dup2(_fileno(stdout), 1);
    }
    if (freopen_s(&unused, "CONOUT$", "w", stderr)) {
      _dup2(_fileno(stdout), 2);
    }
    std::ios::sync_with_stdio();
    FlutterDesktopResyncOutputStreams();
  }
}

std::vector<std::string> GetCommandLineArguments() {
  // Convert the UTF-16 command line arguments to UTF-8 for the Engine to use.
  int argc;
  wchar_t** argv = ::CommandLineToArgvW(::GetCommandLineW(), &argc);
  if (argv == nullptr) {
    return std::vector<std::string>();
  }

  std::vector<std::string> command_line_arguments;

  // Skip the first argument as it's the binary name.
  for (int i = 1; i < argc; i++) {
    command_line_arguments.push_back(Utf8FromUtf16(argv[i]));
  }

  ::LocalFree(argv);

  return command_line_arguments;
}

std::string Utf8FromUtf16(const wchar_t* utf16_string) {
  if (utf16_string == nullptr) {
    return std::string();
  }
  int target_length = ::WideCharToMultiByte(
      CP_UTF8, WC_ERR_INVALID_CHARS, utf16_string,
      -1, nullptr, 0, nullptr, nullptr);
  std::string utf8_string;
  if (target_length == 0 || target_length > utf8_string.max_size()) {
    return utf8_string;
  }
  utf8_string.resize(target_length);
  int converted_length = ::WideCharToMultiByte(
      CP_UTF8, WC_ERR_INVALID_CHARS, utf16_string,
      -1, utf8_string.data(),
      target_length, nullptr, nullptr);
  if (converted_length == 0) {
    return std::string();
  }
  return utf8_string;
}

bool LoadWindowSize(unsigned int* width, unsigned int* height) {
  if (width == nullptr || height == nullptr) {
    return false;
  }

  HKEY key;
  if (RegOpenKeyEx(HKEY_CURRENT_USER, kWindowStateRegKey, 0, KEY_READ, &key) !=
      ERROR_SUCCESS) {
    return false;
  }

  DWORD stored_width = 0;
  DWORD stored_height = 0;
  DWORD value_size = sizeof(DWORD);
  bool success =
      RegQueryValueEx(key, kWindowWidthRegValue, nullptr, nullptr,
                      reinterpret_cast<LPBYTE>(&stored_width), &value_size) ==
          ERROR_SUCCESS &&
      RegQueryValueEx(key, kWindowHeightRegValue, nullptr, nullptr,
                      reinterpret_cast<LPBYTE>(&stored_height), &value_size) ==
          ERROR_SUCCESS;

  RegCloseKey(key);

  if (success && stored_width > 0 && stored_height > 0) {
    *width = stored_width;
    *height = stored_height;
    return true;
  }
  return false;
}

void SaveWindowSize(unsigned int width, unsigned int height) {
  if (width == 0 || height == 0) {
    return;
  }

  HKEY key;
  DWORD disposition;
  if (RegCreateKeyEx(HKEY_CURRENT_USER, kWindowStateRegKey, 0, nullptr, 0,
                     KEY_WRITE, nullptr, &key, &disposition) != ERROR_SUCCESS) {
    return;
  }

  DWORD stored_width = width;
  DWORD stored_height = height;
  RegSetValueEx(key, kWindowWidthRegValue, 0, REG_DWORD,
                reinterpret_cast<const BYTE*>(&stored_width),
                sizeof(stored_width));
  RegSetValueEx(key, kWindowHeightRegValue, 0, REG_DWORD,
                reinterpret_cast<const BYTE*>(&stored_height),
                sizeof(stored_height));
  RegCloseKey(key);
}
