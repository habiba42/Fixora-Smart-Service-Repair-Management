
#include <iostream>
#include <string>
#include <conio.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

using namespace std;

string toHex(const unsigned char* data, size_t length)
{
    const char* digits = "0123456789abcdef";
    string result;

    for (size_t i = 0; i < length; ++i)
    {
        result += digits[data[i] >> 4];
        result += digits[data[i] & 0x0f];
    }

    return result;
}

string readPassword()
{
    string password;
    char ch;

    cout << "Enter Admin password: ";

    while ((ch = _getch()) != '\r')
    {
        if (ch == '\b')
        {
            if (!password.empty())
                password.pop_back();
        }
        else if (ch >= 32 && ch <= 126)
        {
            password += ch;
        }
    }

    cout << "\n";
    return password;
}

int main()
{
    string password = readPassword();

    if (password.size() < 12)
    {
        cout << "Password must contain at least 12 characters.\n";
        return 1;
    }

    unsigned char salt[16]{};
    unsigned char derived[32]{};

    if (RAND_bytes(salt, sizeof(salt)) != 1)
        return 1;

    if (PKCS5_PBKDF2_HMAC(
        password.c_str(),
        static_cast<int>(password.size()),
        salt,
        sizeof(salt),
        210000,
        EVP_sha256(),
        sizeof(derived),
        derived) != 1)
        return 1;

    string hash =
        "pbkdf2_sha256$210000$" +
        toHex(salt, sizeof(salt)) + "$" +
        toHex(derived, sizeof(derived));

    cout << "\nAdmin password hash:\n\n";
    cout << hash << "\n";

    return 0;
}
