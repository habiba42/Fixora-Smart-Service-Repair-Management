
#ifndef FIXORA_ADMIN_AUTH_H
#define FIXORA_ADMIN_AUTH_H

#include <string>
#include <vector>
#include <cstddef>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/sha.h>

namespace FixoraAdminAuth
{
    constexpr int PBKDF2_ITERATIONS = 210000;

    // Convert binary data to hexadecimal string
    inline std::string toHex(
        const unsigned char* data,
        size_t length)
    {
        static const char* digits = "0123456789abcdef";
        std::string result;

        for (size_t i = 0; i < length; ++i)
        {
            result.push_back(digits[data[i] >> 4]);
            result.push_back(digits[data[i] & 0x0f]);
        }

        return result;
    }

    // Generate secure PBKDF2 password hash
    inline std::string hashPassword(
        const std::string& password)
    {
        unsigned char salt[16]{};
        unsigned char derived[32]{};

        if (password.size() < 12 ||
            RAND_bytes(salt, sizeof(salt)) != 1)
            return "";

        if (PKCS5_PBKDF2_HMAC(
            password.c_str(),
            static_cast<int>(password.size()),
            salt,
            sizeof(salt),
            PBKDF2_ITERATIONS,
            EVP_sha256(),
            sizeof(derived),
            derived) != 1)
            return "";

        return "pbkdf2_sha256$" +
            std::to_string(PBKDF2_ITERATIONS) + "$" +
            toHex(salt, sizeof(salt)) + "$" +
            toHex(derived, sizeof(derived));
    }

    // Verify password against stored PBKDF2 hash
    inline bool verifyPassword(
        const std::string& password,
        const std::string& storedHash)
    {
        std::vector<std::string> parts;
        size_t start = 0;

        while (true)
        {
            size_t end = storedHash.find('$', start);

            parts.push_back(storedHash.substr(
                start,
                end == std::string::npos
                    ? std::string::npos
                    : end - start));

            if (end == std::string::npos)
                break;

            start = end + 1;
        }

        if (parts.size() != 4 ||
            parts[0] != "pbkdf2_sha256")
            return false;

        int iterations = 0;

        try
        {
            iterations = std::stoi(parts[1]);
        }
        catch (...)
        {
            return false;
        }

        if (iterations < 100000 || iterations > 1000000)
            return false;

        auto decodeHex = [](const std::string& input,
                            std::vector<unsigned char>& output)
        {
            if (input.size() % 2 != 0)
                return false;

            output.clear();

            auto digit = [](char c) -> int
            {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                return -1;
            };

            for (size_t i = 0; i < input.size(); i += 2)
            {
                int high = digit(input[i]);
                int low = digit(input[i + 1]);

                if (high < 0 || low < 0)
                    return false;

                output.push_back(
                    static_cast<unsigned char>((high << 4) | low));
            }

            return true;
        };

        std::vector<unsigned char> salt;
        std::vector<unsigned char> expected;

        if (!decodeHex(parts[2], salt) ||
            !decodeHex(parts[3], expected) ||
            salt.size() != 16 ||
            expected.size() != 32)
            return false;

        unsigned char actual[32]{};

        if (PKCS5_PBKDF2_HMAC(
            password.c_str(),
            static_cast<int>(password.size()),
            salt.data(),
            static_cast<int>(salt.size()),
            iterations,
            EVP_sha256(),
            sizeof(actual),
            actual) != 1)
            return false;

        return CRYPTO_memcmp(
            actual,
            expected.data(),
            sizeof(actual)) == 0;
    }

    // Generate cryptographically secure session token
    inline std::string generateToken()
    {
        unsigned char token[32]{};

        if (RAND_bytes(token, sizeof(token)) != 1)
            return "";

        return toHex(token, sizeof(token));
    }

    // Hash session token before database storage
    inline std::string hashToken(
        const std::string& token)
    {
        unsigned char digest[SHA256_DIGEST_LENGTH]{};

        SHA256(
            reinterpret_cast<const unsigned char*>(token.data()),
            token.size(),
            digest);

        return toHex(digest, sizeof(digest));
    }
}

#endif
