/*
	Loads settings from a TOML config file.
*/

#pragma once

#include <string>

// Fills 'settings'. Returns false and describes every problem in 'error' if the file is invalid.
bool LoadTomlSettings(const char *szFile, std::string &error);
