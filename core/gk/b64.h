#pragma once
// Base64 used by DeliveryNode send/receive. Same sodium helpers as gamekit score.cpp.
#include <string>
#include <vector>

namespace gk {
std::string toBase64(const std::vector<unsigned char>& b);
bool fromBase64(const std::string& s, std::vector<unsigned char>& out);
}
