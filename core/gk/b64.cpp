#include "b64.h"
#include <cstring>
#include <sodium.h>

namespace gk {

std::string toBase64(const std::vector<unsigned char>& b) {
    std::string s(sodium_base64_encoded_len(b.size(), sodium_base64_VARIANT_ORIGINAL), '\0');
    sodium_bin2base64(s.data(), s.size(), b.data(), b.size(), sodium_base64_VARIANT_ORIGINAL);
    s.resize(std::strlen(s.c_str()));
    return s;
}

bool fromBase64(const std::string& s, std::vector<unsigned char>& out) {
    for (int variant : {sodium_base64_VARIANT_ORIGINAL, sodium_base64_VARIANT_ORIGINAL_NO_PADDING,
                        sodium_base64_VARIANT_URLSAFE, sodium_base64_VARIANT_URLSAFE_NO_PADDING}) {
        out.assign(s.size(), 0);
        size_t len = 0;
        if (sodium_base642bin(out.data(), out.size(), s.c_str(), s.size(), nullptr, &len, nullptr, variant) == 0) {
            out.resize(len);
            return true;
        }
    }
    out.clear();
    return false;
}

}
