#pragma once
#include <string>
#include <stdint.h>
bool accountHttpsRequest(const std::string& url, const std::string* body,
                         const std::string* bearer, std::string& response,
                         uint32_t& code, std::string& failure);
