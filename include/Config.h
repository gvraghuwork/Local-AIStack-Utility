#pragma once
#include "Macros.h"

bool GetEnvDefault(const wchar_t* key, wchar_t* out, size_t sz);
void ApplyEnvironment();
void EnsureWebUIDirs();
void LoadOrCreateConfig();
extern const char* DEFAULT_CONFIG_YAML;
void EnsureConfigYaml();
void GetExeDir(wchar_t* out, size_t sz);
void GetLogPath(wchar_t* out, size_t sz);
void WriteLogLine(const wchar_t* msg);
