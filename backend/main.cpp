#include <drogon/drogon.h>
#include <drogon/HttpClient.h>
#include "adminAuth.h"
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/sha.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <cmath>
#include <iomanip>
#include <memory>
#include <sstream>
#include <functional>
#include <string>
#include <utility>
#include <vector>

using namespace drogon;

using ResponseCallback = std::function<void(const HttpResponsePtr&)>;

namespace
{
constexpr int PBKDF2_ITERATIONS = 210000;
constexpr int SESSION_DAYS = 30;

void addCors(const HttpResponsePtr& response)
{
    response->addHeader("Access-Control-Allow-Origin", "*");
    response->addHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    response->addHeader("Access-Control-Allow-Headers", "Content-Type, Authorization");
    response->addHeader("Access-Control-Max-Age", "86400");
}

HttpResponsePtr jsonResponse(Json::Value body,
                             HttpStatusCode status = k200OK)
{
    auto response = HttpResponse::newHttpJsonResponse(body);
    response->setStatusCode(status);
    addCors(response);
    return response;
}

HttpResponsePtr errorResponse(const std::string& message,
                              HttpStatusCode status)
{
    Json::Value body;
    body["status"] = "error";
    body["message"] = message;
    return jsonResponse(body, status);
}

std::string trim(const std::string& value)
{
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return "";

    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::string lower(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

bool validEmail(const std::string& email)
{
    const auto at = email.find('@');
    return at != std::string::npos &&
           at > 0 &&
           email.find('.', at) != std::string::npos &&
           email.find(' ') == std::string::npos;
}

bool validDateFormat(const std::string& date)
{
    if (date.size() != 10 || date[4] != '-' || date[7] != '-')
        return false;

    for (size_t i = 0; i < date.size(); ++i)
    {
        if (i == 4 || i == 7)
            continue;
        if (!std::isdigit(static_cast<unsigned char>(date[i])))
            return false;
    }
    return true;
}

std::string toHex(const unsigned char* data, size_t length)
{
    static const char* digits = "0123456789abcdef";
    std::string output;
    output.reserve(length * 2);

    for (size_t i = 0; i < length; ++i)
    {
        output.push_back(digits[(data[i] >> 4) & 0x0f]);
        output.push_back(digits[data[i] & 0x0f]);
    }
    return output;
}

bool fromHex(const std::string& input, std::vector<unsigned char>& output)
{
    if (input.size() % 2 != 0)
        return false;

    output.clear();
    output.reserve(input.size() / 2);

    auto valueOf = [](char c) -> int
    {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };

    for (size_t i = 0; i < input.size(); i += 2)
    {
        const int high = valueOf(input[i]);
        const int low = valueOf(input[i + 1]);
        if (high < 0 || low < 0)
            return false;
        output.push_back(static_cast<unsigned char>((high << 4) | low));
    }
    return true;
}

std::string randomHex(size_t byteCount)
{
    std::vector<unsigned char> bytes(byteCount);
    if (RAND_bytes(bytes.data(), static_cast<int>(bytes.size())) != 1)
        return "";
    return toHex(bytes.data(), bytes.size());
}

std::string sha256Hex(const std::string& value)
{
    std::array<unsigned char, SHA256_DIGEST_LENGTH> digest{};
    SHA256(reinterpret_cast<const unsigned char*>(value.data()),
           value.size(), digest.data());
    return toHex(digest.data(), digest.size());
}

std::string makePasswordHash(const std::string& password)
{
    std::array<unsigned char, 16> salt{};
    std::array<unsigned char, 32> derived{};

    if (RAND_bytes(salt.data(), static_cast<int>(salt.size())) != 1)
        return "";

    if (PKCS5_PBKDF2_HMAC(
            password.c_str(),
            static_cast<int>(password.size()),
            salt.data(),
            static_cast<int>(salt.size()),
            PBKDF2_ITERATIONS,
            EVP_sha256(),
            static_cast<int>(derived.size()),
            derived.data()) != 1)
        return "";

    return "pbkdf2_sha256$" + std::to_string(PBKDF2_ITERATIONS) +
           "$" + toHex(salt.data(), salt.size()) +
           "$" + toHex(derived.data(), derived.size());
}

bool verifyPassword(const std::string& password,
                    const std::string& storedHash)
{
    std::vector<std::string> parts;
    size_t start = 0;

    while (true)
    {
        const auto end = storedHash.find('$', start);
        parts.push_back(storedHash.substr(
            start, end == std::string::npos ? std::string::npos : end - start));
        if (end == std::string::npos)
            break;
        start = end + 1;
    }

    if (parts.size() != 4 || parts[0] != "pbkdf2_sha256")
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

    std::vector<unsigned char> salt;
    std::vector<unsigned char> expected;
    if (!fromHex(parts[2], salt) || !fromHex(parts[3], expected) ||
        salt.size() != 16 || expected.size() != 32)
        return false;

    std::array<unsigned char, 32> actual{};
    if (PKCS5_PBKDF2_HMAC(
            password.c_str(),
            static_cast<int>(password.size()),
            salt.data(),
            static_cast<int>(salt.size()),
            iterations,
            EVP_sha256(),
            static_cast<int>(actual.size()),
            actual.data()) != 1)
        return false;

    return CRYPTO_memcmp(actual.data(), expected.data(), actual.size()) == 0;
}

std::string bearerToken(const HttpRequestPtr& request)
{
    const std::string header = request->getHeader("authorization");
    const std::string prefix = "Bearer ";

    if (header.size() <= prefix.size() ||
        header.compare(0, prefix.size(), prefix) != 0)
        return "";

    return trim(header.substr(prefix.size()));
}

std::string requestTokenHash(const HttpRequestPtr& request)
{
    const std::string token = bearerToken(request);
    if (token.size() < 40 || token.size() > 200)
        return "";
    return sha256Hex(token);
}

template <typename DbPtr>
void issueSession(DbPtr db,
                  int customerId,
                  const std::string& name,
                  const std::string& email,
                  ResponseCallback callback)
{
    const std::string token = randomHex(32);
    if (token.empty())
    {
        callback(errorResponse("Could not create a secure session.", k500InternalServerError));
        return;
    }

    const std::string tokenHash = sha256Hex(token);

    db->execSqlAsync(
        "INSERT INTO customer_sessions "
        "(customer_id, token_hash, expires_at) "
        "VALUES ($1, $2, NOW() + INTERVAL '30 days')",
        [callback, token, customerId, name, email](const orm::Result&)
        {
            Json::Value body;
            body["status"] = "success";
            body["message"] = "Authentication successful.";
            body["token"] = token;
            body["customer"]["customer_id"] = customerId;
            body["customer"]["name"] = name;
            body["customer"]["email"] = email;
            callback(jsonResponse(body));
        },
        [callback](const orm::DrogonDbException& e)
        {
            LOG_ERROR << "Session creation failed: " << e.base().what();
            callback(errorResponse("Could not create your session.", k500InternalServerError));
        },
        customerId,
        tokenHash);
}

template <typename DbPtr>
void issueTechnicianSession(DbPtr db,
                            int technicianId,
                            const std::string& name,
                            const std::string& email,
                            ResponseCallback callback)
{
    const std::string token = randomHex(32);
    if (token.empty())
    {
        callback(errorResponse("Could not create a secure technician session.", k500InternalServerError));
        return;
    }
    const std::string tokenHash = sha256Hex(token);
    db->execSqlAsync(
        "INSERT INTO technician_sessions (technician_id, token_hash, expires_at) "
        "VALUES ($1, $2, NOW() + INTERVAL '30 days')",
        [callback, token, technicianId, name, email](const orm::Result&)
        {
            Json::Value body;
            body["status"] = "success";
            body["message"] = "Technician login successful.";
            body["token"] = token;
            body["technician"]["technician_id"] = technicianId;
            body["technician"]["name"] = name;
            body["technician"]["email"] = email;
            callback(jsonResponse(body));
        },
        [callback](const orm::DrogonDbException& e)
        {
            LOG_ERROR << "Technician session creation failed: " << e.base().what();
            callback(errorResponse("Could not create technician session.", k500InternalServerError));
        },
        technicianId, tokenHash);
}

void registerOptions(const std::string& path)
{
    app().registerHandler(
        path,
        [](const HttpRequestPtr&,
           std::function<void(const HttpResponsePtr&)>&& callback)
        {
            auto response = HttpResponse::newHttpResponse();
            response->setStatusCode(k204NoContent);
            addCors(response);
            callback(response);
        },
        {Options});
}

template <typename AuthorizedWork>
void withAdminSession(const HttpRequestPtr& request,
                      ResponseCallback callback,
                      AuthorizedWork authorizedWork)
{
    const std::string token = bearerToken(request);
    if (token.empty() || token.size() > 200)
    {
        callback(errorResponse("Admin login required.", k401Unauthorized));
        return;
    }

    const std::string tokenHash = FixoraAdminAuth::hashToken(token);
    auto db = app().getDbClient();
    db->execSqlAsync(
        "SELECT s.admin_id FROM admin_sessions s "
        "JOIN admins a ON a.admin_id = s.admin_id "
        "WHERE s.token_hash = $1 AND s.expires_at > NOW() "
        "AND a.is_active = TRUE LIMIT 1",
        [db, callback, authorizedWork](const orm::Result& auth)
        {
            if (auth.empty())
            {
                callback(errorResponse("Unauthorized admin access.", k401Unauthorized));
                return;
            }
            authorizedWork(db, callback);
        },
        [callback](const orm::DrogonDbException& e)
        {
            LOG_ERROR << "Admin session check failed: " << e.base().what();
            callback(errorResponse("Could not verify admin access.",
                                   k500InternalServerError));
        },
        tokenHash);

}

std::string envValue(const char* name, const std::string& fallback = "")
{
    const char* value = std::getenv(name);
    return value ? trim(value) : fallback;
}

struct SslCommerzConfig
{
    std::string mode;
    std::string storeId;
    std::string storePassword;
    std::string publicApiUrl;
    std::string frontendUrl;
    std::string host;
};

SslCommerzConfig loadSslCommerzConfig()
{
    SslCommerzConfig config;
    config.mode = lower(envValue("FIXORA_SSLCOMMERZ_MODE", "sandbox"));
    config.storeId = envValue("SSLCOMMERZ_STORE_ID");
    config.storePassword = envValue("SSLCOMMERZ_STORE_PASSWORD");
    config.publicApiUrl = envValue("FIXORA_PUBLIC_API_URL");
    while (!config.publicApiUrl.empty() && config.publicApiUrl.back() == '/')
        config.publicApiUrl.pop_back();
    config.frontendUrl = envValue("FIXORA_FRONTEND_URL",
                                  "http://127.0.0.1:5500/website/");
    config.host = config.mode == "live"
        ? "https://securepay.sslcommerz.com"
        : "https://sandbox.sslcommerz.com";
    return config;
}

double jsonAmount(const Json::Value& value)
{
    if (value.isNumeric())
        return value.asDouble();
    if (value.isString())
    {
        try { return std::stod(value.asString()); }
        catch (...) { return -1.0; }
    }
    return -1.0;
}

std::string gatewayPaymentMethod(const std::string& cardType,
                                 const std::string& preferred)
{
    const std::string type = lower(cardType);
    if (type.find("bkash") != std::string::npos)
        return "bKash";
    if (type.find("nagad") != std::string::npos)
        return "Nagad";
    if (cardType.empty())
        return preferred;
    return "SSLCommerz - " + cardType;
}

HttpResponsePtr redirectToCustomer(const std::string& result,
                                   int bookingId)
{
    const auto config = loadSslCommerzConfig();
    std::string url = config.frontendUrl;
    if (!url.empty() && url.back() != '/')
        url += "/";
    url += "?payment=" + result + "&booking_id=" + std::to_string(bookingId);
    auto response = HttpResponse::newHttpResponse();
    response->setStatusCode(k302Found);
    response->addHeader("Location", url);
    return response;
}

void validateSslCommerzTransaction(
    const std::string& tranId,
    const std::string& valId,
    std::function<void(bool, int, const std::string&)>&& done)
{
    const auto config = loadSslCommerzConfig();
    auto donePtr = std::make_shared<std::function<void(bool, int, const std::string&)>>(
        std::move(done));
    if (config.storeId.empty() || config.storePassword.empty())
    {
        (*donePtr)(false, 0, "SSLCommerz credentials are not configured.");
        return;
    }

    auto db = app().getDbClient();
    db->execSqlAsync(
        "SELECT payment_id, booking_id, amount, payment_method "
        "FROM payments WHERE transaction_ref = $1 "
        "ORDER BY payment_id DESC LIMIT 1",
        [db, config, tranId, valId, donePtr](const orm::Result& rows)
        {
            if (rows.empty())
            {
                (*donePtr)(false, 0, "Payment transaction was not found.");
                return;
            }

            const int paymentId = rows[0]["payment_id"].as<int>();
            const int bookingId = rows[0]["booking_id"].as<int>();
            const double expectedAmount = rows[0]["amount"].as<double>();
            const std::string preferredMethod = rows[0]["payment_method"].as<std::string>();

            auto client = HttpClient::newHttpClient(config.host);
            auto validationRequest = HttpRequest::newHttpRequest();
            validationRequest->setMethod(Get);
            validationRequest->setPath("/validator/api/validationserverAPI.php");
            validationRequest->setQueryParameter("val_id", valId);
            validationRequest->setQueryParameter("store_id", config.storeId);
            validationRequest->setQueryParameter("store_passwd", config.storePassword);
            validationRequest->setQueryParameter("format", "json");

            client->sendRequest(
                validationRequest,
                [db, tranId, paymentId, bookingId, expectedAmount,
                 preferredMethod, donePtr]
                (ReqResult result, const HttpResponsePtr& response)
                {
                    if (result != ReqResult::Ok || !response ||
                        response->statusCode() != k200OK)
                    {
                        (*donePtr)(false, bookingId,
                             "Could not reach SSLCommerz transaction validation.");
                        return;
                    }

                    const auto validation = response->getJsonObject();
                    if (!validation)
                    {
                        (*donePtr)(false, bookingId,
                             "SSLCommerz returned an unreadable validation response.");
                        return;
                    }

                    const std::string status = (*validation)["status"].asString();
                    const std::string returnedTranId = (*validation)["tran_id"].asString();
                    std::string currency = (*validation)["currency"].asString();
                    if (currency.empty())
                        currency = (*validation)["currency_type"].asString();
                    const double returnedAmount = jsonAmount((*validation)["amount"]);
                    int riskLevel = 0;
                    if ((*validation).isMember("risk_level"))
                    {
                        const auto& riskValue = (*validation)["risk_level"];
                        if (riskValue.isNumeric()) riskLevel = riskValue.asInt();
                        else if (riskValue.isString())
                        {
                            try { riskLevel = std::stoi(riskValue.asString()); }
                            catch (...) { riskLevel = 1; }
                        }
                    }

                    const bool validStatus = status == "VALID" || status == "VALIDATED";
                    const bool validDetails = returnedTranId == tranId &&
                        currency == "BDT" && returnedAmount >= 0 &&
                        std::abs(returnedAmount - expectedAmount) < 0.01;

                    if (!validStatus || !validDetails)
                    {
                        (*donePtr)(false, bookingId,
                             "SSLCommerz validation did not match the expected transaction, amount and currency.");
                        return;
                    }

                    const std::string finalStatus = riskLevel == 1
                        ? "Review" : "Successful";
                    const std::string actualMethod = gatewayPaymentMethod(
                        (*validation)["card_type"].asString(), preferredMethod);

                    db->execSqlAsync(
                        "UPDATE payments SET payment_status = $1, payment_method = $2, "
                        "payment_date = NOW() WHERE payment_id = $3 "
                        "AND transaction_ref = $4",
                        [donePtr, bookingId, finalStatus](const orm::Result&)
                        {
                            (*donePtr)(true, bookingId, finalStatus);
                        },
                        [donePtr, bookingId](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Could not save validated payment: " << e.base().what();
                            (*donePtr)(false, bookingId, "Validated payment could not be saved.");
                        },
                        finalStatus, actualMethod, paymentId, tranId);
                },
                20.0);
        },
        [donePtr](const orm::DrogonDbException& e)
        {
            LOG_ERROR << "Payment lookup for validation failed: " << e.base().what();
            (*donePtr)(false, 0, "Could not find the payment record for validation.");
        },
        tranId);
}

} // namespace

int main()
{
    app().loadConfigFile("config.json");

    // CORS preflight for the website's API requests.
    const std::vector<std::string> apiPaths = {
        "/api/auth/signup",
        "/api/auth/login",
        "/api/auth/logout",
        "/api/auth/me",
        "/api/services",
        "/api/technicians",
        "/api/technician-auth/signup",
        "/api/technician-auth/login",
        "/api/technician-auth/me",
        "/api/technician-auth/logout",
        "/api/technician/bookings",
        "/api/technician/bookings/status",
        "/api/bookings",
        "/api/payments",
        "/api/payments/cash",
        "/api/payments/sslcommerz/initiate",
        "/api/payments/sslcommerz/success",
        "/api/payments/sslcommerz/fail",
        "/api/payments/sslcommerz/cancel",
        "/api/payments/sslcommerz/ipn",
        "/api/admin/login",
        "/api/admin/me",
        "/api/admin/logout",
        "/api/admin/dashboard",
        "/api/admin/bookings",
        "/api/admin/bookings/update",
        "/api/admin/technicians",
        "/api/admin/technicians/approval",
        "/api/admin/technicians/create",
        "/api/admin/technicians/update",
        "/api/admin/customers",
        "/api/admin/customers/create",
        "/api/admin/customers/update",
        "/api/admin/services",
        "/api/admin/services/create",
        "/api/admin/services/update",
        "/api/admin/payments",
        "/api/admin/payments/collect-cash"
    };
    for (const auto& path : apiPaths)
        registerOptions(path);

    // Basic backend route.
    app().registerHandler(
        "/",
        [](const HttpRequestPtr&,
           std::function<void(const HttpResponsePtr&)>&& callback)
        {
            Json::Value body;
            body["status"] = "success";
            body["message"] = "Welcome to Fixora Backend!";
            callback(jsonResponse(body));
        },
        {Get});

    // Health check.
    app().registerHandler(
        "/api/health",
        [](const HttpRequestPtr&,
           std::function<void(const HttpResponsePtr&)>&& callback)
        {
            Json::Value body;
            body["status"] = "success";
            body["message"] = "Fixora Backend is Running!";
            callback(jsonResponse(body));
        },
        {Get});

    // PostgreSQL connection test.
    app().registerHandler(
        "/api/db-test",
        [](const HttpRequestPtr&,
           std::function<void(const HttpResponsePtr&)>&& callback)
        {
            auto db = app().getDbClient();
            db->execSqlAsync(
                "SELECT current_database() AS db",
                [callback](const orm::Result& result)
                {
                    Json::Value body;
                    body["status"] = "success";
                    body["database"] = result[0]["db"].as<std::string>();
                    callback(jsonResponse(body));
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Database test failed: " << e.base().what();
                    callback(errorResponse("Database connection failed.",
                                           k500InternalServerError));
                });
        },
        {Get});

    // CUSTOMER SIGNUP
    app().registerHandler(
        "/api/auth/signup",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            auto json = request->getJsonObject();

            if (!json || !json->isMember("name") ||
                !json->isMember("email") || !json->isMember("password"))
            {
                callback(errorResponse("Name, email and password are required.",
                                       k400BadRequest));
                return;
            }

            const std::string name = trim((*json)["name"].asString());
            const std::string email = lower(trim((*json)["email"].asString()));
            const std::string password = (*json)["password"].asString();

            if (name.empty() || name.size() > 100 ||
                !validEmail(email) || email.size() > 100 ||
                password.size() < 8 || password.size() > 200)
            {
                callback(errorResponse(
                    "Enter a valid name and email. Password must be at least 8 characters.",
                    k400BadRequest));
                return;
            }

            const std::string passwordHash = makePasswordHash(password);
            if (passwordHash.empty())
            {
                callback(errorResponse("Secure password hashing failed.",
                                       k500InternalServerError));
                return;
            }

            auto db = app().getDbClient();
            db->execSqlAsync(
                "INSERT INTO customers (name, email, password_hash) "
                "VALUES ($1, $2, $3) "
                "ON CONFLICT (LOWER(email)) WHERE email IS NOT NULL "
                "DO UPDATE SET name = EXCLUDED.name, "
                "password_hash = EXCLUDED.password_hash "
                "WHERE customers.password_hash IS NULL "
                "RETURNING customer_id, name, email",
                [db, callback](const orm::Result& result)
                {
                    if (result.empty())
                    {
                        callback(errorResponse(
                            "An account with this email already exists. Please log in.",
                            k409Conflict));
                        return;
                    }

                    issueSession(
                        db,
                        result[0]["customer_id"].as<int>(),
                        result[0]["name"].as<std::string>(),
                        result[0]["email"].as<std::string>(),
                        callback);
                },
                [callback](const orm::DrogonDbException& e)
                {
                    const std::string message = e.base().what();
                    LOG_ERROR << "Signup failed: " << message;

                    if (message.find("duplicate key") != std::string::npos ||
                        message.find("customers_email_unique_idx") != std::string::npos)
                    {
                        callback(errorResponse("An account with this email already exists.",
                                               k409Conflict));
                    }
                    else
                    {
                        callback(errorResponse("Could not create the account.",
                                               k500InternalServerError));
                    }
                },
                name,
                email,
                passwordHash);
        },
        {Post});

    // CUSTOMER LOGIN
    app().registerHandler(
        "/api/auth/login",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            auto json = request->getJsonObject();

            if (!json || !json->isMember("email") || !json->isMember("password"))
            {
                callback(errorResponse("Email and password are required.",
                                       k400BadRequest));
                return;
            }

            const std::string email = lower(trim((*json)["email"].asString()));
            const std::string password = (*json)["password"].asString();

            if (!validEmail(email) || password.empty())
            {
                callback(errorResponse("Invalid email or password.",
                                       k400BadRequest));
                return;
            }

            auto db = app().getDbClient();
            db->execSqlAsync(
                "SELECT customer_id, name, email, password_hash "
                "FROM customers WHERE LOWER(email) = $1 LIMIT 1",
                [db, callback, password](const orm::Result& result)
                {
                    if (result.empty() || result[0]["password_hash"].isNull())
                    {
                        callback(errorResponse("Incorrect email or password.",
                                               k401Unauthorized));
                        return;
                    }

                    const std::string storedHash =
                        result[0]["password_hash"].as<std::string>();

                    if (!verifyPassword(password, storedHash))
                    {
                        callback(errorResponse("Incorrect email or password.",
                                               k401Unauthorized));
                        return;
                    }

                    issueSession(
                        db,
                        result[0]["customer_id"].as<int>(),
                        result[0]["name"].as<std::string>(),
                        result[0]["email"].as<std::string>(),
                        callback);
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Login failed: " << e.base().what();
                    callback(errorResponse("Login could not be completed.",
                                           k500InternalServerError));
                },
                email);
        },
        {Post});

    // CURRENT CUSTOMER / SESSION VALIDATION
    app().registerHandler(
        "/api/auth/me",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const std::string tokenHash = requestTokenHash(request);

            if (tokenHash.empty())
            {
                callback(errorResponse("Please log in.", k401Unauthorized));
                return;
            }

            auto db = app().getDbClient();
            db->execSqlAsync(
                "SELECT c.customer_id, c.name, c.email "
                "FROM customer_sessions cs "
                "JOIN customers c ON c.customer_id = cs.customer_id "
                "WHERE cs.token_hash = $1 AND cs.expires_at > NOW() "
                "LIMIT 1",
                [callback](const orm::Result& result)
                {
                    if (result.empty())
                    {
                        callback(errorResponse("Your session has expired. Please log in again.",
                                               k401Unauthorized));
                        return;
                    }

                    Json::Value body;
                    body["status"] = "success";
                    body["customer"]["customer_id"] =
                        result[0]["customer_id"].as<int>();
                    body["customer"]["name"] =
                        result[0]["name"].as<std::string>();
                    body["customer"]["email"] =
                        result[0]["email"].as<std::string>();
                    callback(jsonResponse(body));
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Session validation failed: " << e.base().what();
                    callback(errorResponse("Could not validate the session.",
                                           k500InternalServerError));
                },
                tokenHash);
        },
        {Get});

    // CUSTOMER LOGOUT
    app().registerHandler(
        "/api/auth/logout",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const std::string tokenHash = requestTokenHash(request);

            if (tokenHash.empty())
            {
                callback(errorResponse("No active session was supplied.",
                                       k401Unauthorized));
                return;
            }

            auto db = app().getDbClient();
            db->execSqlAsync(
                "DELETE FROM customer_sessions WHERE token_hash = $1",
                [callback](const orm::Result&)
                {
                    Json::Value body;
                    body["status"] = "success";
                    body["message"] = "Logged out successfully.";
                    callback(jsonResponse(body));
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Logout failed: " << e.base().what();
                    callback(errorResponse("Logout could not be completed.",
                                           k500InternalServerError));
                },
                tokenHash);
        },
        {Post});

    // LIVE SERVICE SEARCH / SERVICE DIRECTORY
    app().registerHandler(
        "/api/services",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const std::string query = trim(request->getParameter("q"));
            auto db = app().getDbClient();

            db->execSqlAsync(
                "SELECT service_id, service_name, base_price "
                "FROM services "
                "WHERE $1 = '' OR service_name ILIKE '%' || $1 || '%' "
                "ORDER BY service_name",
                [callback](const orm::Result& result)
                {
                    Json::Value body;
                    body["status"] = "success";
                    body["services"] = Json::Value(Json::arrayValue);

                    for (const auto& row : result)
                    {
                        Json::Value item;
                        item["service_id"] = row["service_id"].as<int>();
                        item["service_name"] = row["service_name"].as<std::string>();
                        item["base_price"] = row["base_price"].as<double>();
                        body["services"].append(item);
                    }
                    callback(jsonResponse(body));
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Service search failed: " << e.base().what();
                    callback(errorResponse("Could not load services.",
                                           k500InternalServerError));
                },
                query);
        },
        {Get});

    // AVAILABLE TECHNICIANS FOR A DATE
    // ==========================================
    // TECHNICIAN REGISTRATION AND AUTHENTICATION
    // ==========================================

    app().registerHandler(
        "/api/technician-auth/signup",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const auto json = request->getJsonObject();
            if (!json || !json->isMember("name") || !json->isMember("email") ||
                !json->isMember("phone") || !json->isMember("password"))
            {
                callback(errorResponse("Name, email, phone and password are required.", k400BadRequest));
                return;
            }
            const std::string name = trim((*json)["name"].asString());
            const std::string email = lower(trim((*json)["email"].asString()));
            const std::string phone = trim((*json)["phone"].asString());
            const std::string password = (*json)["password"].asString();
            if (name.empty() || name.size() > 100 || !validEmail(email) ||
                email.size() > 150 || phone.empty() || phone.size() > 30 ||
                password.size() < 8 || password.size() > 200)
            {
                callback(errorResponse("Enter valid details. Password must contain at least 8 characters.", k400BadRequest));
                return;
            }
            const std::string passwordHash = makePasswordHash(password);
            if (passwordHash.empty())
            {
                callback(errorResponse("Secure password hashing failed.", k500InternalServerError));
                return;
            }
            auto db = app().getDbClient();
            db->execSqlAsync(
                "INSERT INTO technicians (name, phone, email, password_hash, distance, rating, active_jobs, is_approved) "
                "VALUES ($1, $2, $3, $4, 0, 0, 0, FALSE) "
                "RETURNING technician_id",
                [callback](const orm::Result& result)
                {
                    Json::Value body;
                    body["status"] = "success";
                    body["message"] = "Registration submitted. Your account will be available after admin approval.";
                    body["technician_id"] = result[0]["technician_id"].as<int>();
                    body["approval_required"] = true;
                    callback(jsonResponse(body, k201Created));
                },
                [callback](const orm::DrogonDbException& e)
                {
                    const std::string message = e.base().what();
                    LOG_ERROR << "Technician signup failed: " << message;
                    if (message.find("duplicate key") != std::string::npos)
                        callback(errorResponse("An account with this email already exists. Please log in or contact Fixora.", k409Conflict));
                    else
                        callback(errorResponse("Could not submit technician registration. Check that the technician portal migration has been run.", k500InternalServerError));
                },
                name, phone, email, passwordHash);
        },
        {Post});

    app().registerHandler(
        "/api/technician-auth/login",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const auto json = request->getJsonObject();
            if (!json || !json->isMember("email") || !json->isMember("password"))
            {
                callback(errorResponse("Email and password are required.", k400BadRequest));
                return;
            }
            const std::string email = lower(trim((*json)["email"].asString()));
            const std::string password = (*json)["password"].asString();
            if (!validEmail(email) || password.empty())
            {
                callback(errorResponse("Invalid email or password.", k400BadRequest));
                return;
            }
            auto db = app().getDbClient();
            db->execSqlAsync(
                "SELECT technician_id, name, email, password_hash, is_approved "
                "FROM technicians WHERE LOWER(email) = $1 LIMIT 1",
                [db, callback, password](const orm::Result& result)
                {
                    if (result.empty() || result[0]["password_hash"].isNull() ||
                        !verifyPassword(password, result[0]["password_hash"].as<std::string>()))
                    {
                        callback(errorResponse("Incorrect email or password.", k401Unauthorized));
                        return;
                    }
                    if (!result[0]["is_approved"].as<bool>())
                    {
                        callback(errorResponse("Your registration is awaiting Fixora admin approval.", k403Forbidden));
                        return;
                    }
                    issueTechnicianSession(
                        db,
                        result[0]["technician_id"].as<int>(),
                        result[0]["name"].as<std::string>(),
                        result[0]["email"].as<std::string>(),
                        callback);
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Technician login failed: " << e.base().what();
                    callback(errorResponse("Technician login could not be completed.", k500InternalServerError));
                },
                email);
        },
        {Post});

    app().registerHandler(
        "/api/technician-auth/me",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const std::string tokenHash = requestTokenHash(request);
            if (tokenHash.empty())
            {
                callback(errorResponse("Technician login required.", k401Unauthorized));
                return;
            }
            auto db = app().getDbClient();
            db->execSqlAsync(
                "SELECT t.technician_id, t.name, COALESCE(t.email, '') AS email "
                "FROM technician_sessions s JOIN technicians t ON t.technician_id = s.technician_id "
                "WHERE s.token_hash = $1 AND s.expires_at > NOW() AND t.is_approved = TRUE LIMIT 1",
                [callback](const orm::Result& result)
                {
                    if (result.empty())
                    {
                        callback(errorResponse("Technician session expired or account is not approved.", k401Unauthorized));
                        return;
                    }
                    Json::Value body;
                    body["status"] = "success";
                    body["technician"]["technician_id"] = result[0]["technician_id"].as<int>();
                    body["technician"]["name"] = result[0]["name"].as<std::string>();
                    body["technician"]["email"] = result[0]["email"].as<std::string>();
                    callback(jsonResponse(body));
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Technician session validation failed: " << e.base().what();
                    callback(errorResponse("Could not validate technician session.", k500InternalServerError));
                },
                tokenHash);
        },
        {Get});

    app().registerHandler(
        "/api/technician-auth/logout",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const std::string tokenHash = requestTokenHash(request);
            if (tokenHash.empty())
            {
                callback(errorResponse("Technician session not supplied.", k401Unauthorized));
                return;
            }
            auto db = app().getDbClient();
            db->execSqlAsync(
                "DELETE FROM technician_sessions WHERE token_hash = $1",
                [callback](const orm::Result&)
                {
                    Json::Value body;
                    body["status"] = "success";
                    body["message"] = "Technician logged out.";
                    callback(jsonResponse(body));
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Technician logout failed: " << e.base().what();
                    callback(errorResponse("Technician logout failed.", k500InternalServerError));
                },
                tokenHash);
        },
        {Post});

    app().registerHandler(
        "/api/technician/bookings",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const std::string tokenHash = requestTokenHash(request);
            if (tokenHash.empty())
            {
                callback(errorResponse("Technician login required.", k401Unauthorized));
                return;
            }
            auto db = app().getDbClient();
            db->execSqlAsync(
                "SELECT t.technician_id FROM technician_sessions s "
                "JOIN technicians t ON t.technician_id = s.technician_id "
                "WHERE s.token_hash = $1 AND s.expires_at > NOW() AND t.is_approved = TRUE LIMIT 1",
                [db, callback](const orm::Result& auth)
                {
                    if (auth.empty())
                    {
                        callback(errorResponse("Technician session expired.", k401Unauthorized));
                        return;
                    }
                    const int technicianId = auth[0]["technician_id"].as<int>();
                    db->execSqlAsync(
                        "SELECT b.booking_id, b.booking_date::text AS booking_date, b.problem, b.address, b.status, "
                        "s.service_name, c.name AS customer_name, COALESCE(c.phone, '') AS customer_phone "
                        "FROM bookings b JOIN services s ON s.service_id = b.service_id "
                        "JOIN customers c ON c.customer_id = b.customer_id "
                        "WHERE b.technician_id = $1 ORDER BY b.booking_date DESC, b.booking_id DESC",
                        [callback](const orm::Result& rows)
                        {
                            Json::Value body;
                            body["status"] = "success";
                            body["bookings"] = Json::Value(Json::arrayValue);
                            for (const auto& row : rows)
                            {
                                Json::Value item;
                                item["booking_id"] = row["booking_id"].as<int>();
                                item["booking_date"] = row["booking_date"].as<std::string>();
                                item["problem"] = row["problem"].as<std::string>();
                                item["address"] = row["address"].as<std::string>();
                                item["status"] = row["status"].as<std::string>();
                                item["service_name"] = row["service_name"].as<std::string>();
                                item["customer_name"] = row["customer_name"].as<std::string>();
                                item["customer_phone"] = row["customer_phone"].as<std::string>();
                                body["bookings"].append(item);
                            }
                            callback(jsonResponse(body));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Technician bookings load failed: " << e.base().what();
                            callback(errorResponse("Could not load assigned bookings.", k500InternalServerError));
                        },
                        technicianId);
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Technician booking authorization failed: " << e.base().what();
                    callback(errorResponse("Could not verify technician account.", k500InternalServerError));
                },
                tokenHash);
        },
        {Get});

    app().registerHandler(
        "/api/technician/bookings/status",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const auto json = request->getJsonObject();
            const std::string tokenHash = requestTokenHash(request);
            if (tokenHash.empty())
            {
                callback(errorResponse("Technician login required.", k401Unauthorized));
                return;
            }
            if (!json || !json->isMember("booking_id") || !json->isMember("status"))
            {
                callback(errorResponse("Booking ID and status are required.", k400BadRequest));
                return;
            }
            const int bookingId = (*json)["booking_id"].asInt();
            const std::string status = trim((*json)["status"].asString());
            if (bookingId <= 0 || (status != "In Progress" && status != "Completed"))
            {
                callback(errorResponse("Technicians may set a job to In Progress or Completed.", k400BadRequest));
                return;
            }
            auto db = app().getDbClient();
            db->execSqlAsync(
                "UPDATE bookings b SET status = $2 "
                "FROM technician_sessions ts, technicians t "
                "WHERE b.booking_id = $1 AND b.technician_id = ts.technician_id "
                "AND t.technician_id = ts.technician_id AND ts.token_hash = $3 "
                "AND ts.expires_at > NOW() AND t.is_approved = TRUE "
                "AND ((b.status IN ('Pending', 'Confirmed', 'Assigned') AND $2 = 'In Progress') "
                "OR (b.status = 'In Progress' AND $2 = 'Completed')) "
                "RETURNING b.booking_id, b.status",
                [callback](const orm::Result& result)
                {
                    if (result.empty())
                    {
                        callback(errorResponse("Booking not found, not assigned to you, or already closed.", k409Conflict));
                        return;
                    }
                    Json::Value body;
                    body["status"] = "success";
                    body["booking_id"] = result[0]["booking_id"].as<int>();
                    body["booking_status"] = result[0]["status"].as<std::string>();
                    body["message"] = "Booking status updated.";
                    callback(jsonResponse(body));
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Technician booking status update failed: " << e.base().what();
                    callback(errorResponse("Could not update booking status.", k500InternalServerError));
                },
                bookingId, status, tokenHash);
        },
        {Post});

    app().registerHandler(
        "/api/technicians",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const std::string date = trim(request->getParameter("date"));
            auto db = app().getDbClient();

            auto success = [callback](const orm::Result& result)
            {
                Json::Value body;
                body["status"] = "success";
                body["technicians"] = Json::Value(Json::arrayValue);

                for (const auto& row : result)
                {
                    Json::Value item;
                    item["technician_id"] = row["technician_id"].as<int>();
                    item["name"] = row["name"].as<std::string>();
                    item["phone"] = row["phone"].isNull()
                        ? "" : row["phone"].as<std::string>();
                    item["distance"] = row["distance"].isNull()
                        ? 0.0 : row["distance"].as<double>();
                    item["rating"] = row["rating"].isNull()
                        ? 0.0 : row["rating"].as<double>();
                    item["active_jobs"] = row["active_jobs"].isNull()
                        ? 0 : row["active_jobs"].as<int>();
                    body["technicians"].append(item);
                }
                callback(jsonResponse(body));
            };

            auto failure = [callback](const orm::DrogonDbException& e)
            {
                LOG_ERROR << "Technician search failed: " << e.base().what();
                callback(errorResponse("Could not load available technicians. Check the date.",
                                       k400BadRequest));
            };

            const std::string baseSql =
                "SELECT t.technician_id, t.name, t.phone, t.distance, t.rating, t.active_jobs "
                "FROM technicians t "
                "WHERE COALESCE(t.is_approved, TRUE) = TRUE "
                "AND NOT EXISTS ("
                " SELECT 1 FROM bookings b "
                " WHERE b.technician_id = t.technician_id "
                " AND b.booking_date = %DATE% "
                " AND b.status <> 'Cancelled'"
                ") "
                "ORDER BY t.rating DESC NULLS LAST, "
                "t.active_jobs ASC NULLS LAST, t.distance ASC NULLS LAST";

            if (date.empty())
            {
                std::string sql = baseSql;
                const auto pos = sql.find("%DATE%");
                sql.replace(pos, 6, "CURRENT_DATE");
                db->execSqlAsync(sql, success, failure);
            }
            else if (!validDateFormat(date))
            {
                callback(errorResponse("Date must use YYYY-MM-DD format.",
                                       k400BadRequest));
            }
            else
            {
                std::string sql = baseSql;
                const auto pos = sql.find("%DATE%");
                sql.replace(pos, 6, "$1::date");
                sql.replace(sql.find("WHERE"), 5,
                            "WHERE $1::date >= CURRENT_DATE AND");
                db->execSqlAsync(sql, success, failure, date);
            }
        },
        {Get});

    // CREATE BOOKING - CUSTOMER MUST BE LOGGED IN AND CHOOSE A TECHNICIAN
    app().registerHandler(
        "/api/bookings",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            auto json = request->getJsonObject();

            if (!json || !json->isMember("service_id") ||
                !json->isMember("technician_id") ||
                !json->isMember("problem") ||
                !json->isMember("address") ||
                !json->isMember("booking_date"))
            {
                callback(errorResponse(
                    "Service, technician, problem, address and date are required.",
                    k400BadRequest));
                return;
            }

            const int serviceId = (*json)["service_id"].asInt();
            const int technicianId = (*json)["technician_id"].asInt();
            const std::string problem = trim((*json)["problem"].asString());
            const std::string address = trim((*json)["address"].asString());
            const std::string bookingDate = trim((*json)["booking_date"].asString());
            const std::string tokenHash = requestTokenHash(request);

            if (tokenHash.empty())
            {
                callback(errorResponse("Please log in before booking.",
                                       k401Unauthorized));
                return;
            }

            if (serviceId <= 0 || technicianId <= 0 ||
                problem.empty() || address.empty() ||
                problem.size() > 2000 || address.size() > 500 ||
                !validDateFormat(bookingDate))
            {
                callback(errorResponse("Please provide valid booking information.",
                                       k400BadRequest));
                return;
            }

            auto db = app().getDbClient();
            db->execSqlAsync(
                "SELECT c.customer_id FROM customer_sessions cs "
                "JOIN customers c ON c.customer_id = cs.customer_id "
                "WHERE cs.token_hash = $1 AND cs.expires_at > NOW() LIMIT 1",
                [db, callback, serviceId, technicianId, problem, address,
                 bookingDate](const orm::Result& authResult)
                {
                    if (authResult.empty())
                    {
                        callback(errorResponse("Your session has expired. Please log in again.",
                                               k401Unauthorized));
                        return;
                    }

                    const int customerId = authResult[0]["customer_id"].as<int>();

                    db->execSqlAsync(
                        "INSERT INTO bookings "
                        "(customer_id, service_id, technician_id, problem, address, booking_date) "
                        "SELECT $1, $2, $3, $4, $5, $6::date "
                        "WHERE $6::date >= CURRENT_DATE "
                        "AND EXISTS (SELECT 1 FROM services WHERE service_id = $2) "
                        "AND EXISTS (SELECT 1 FROM technicians WHERE technician_id = $3) "
                        "AND NOT EXISTS ("
                        " SELECT 1 FROM bookings "
                        " WHERE technician_id = $3 "
                        " AND booking_date = $6::date "
                        " AND status <> 'Cancelled'"
                        ") "
                        "RETURNING booking_id, status",
                        [callback, technicianId](const orm::Result& saved)
                        {
                            if (saved.empty())
                            {
                                callback(errorResponse(
                                    "The selected technician is unavailable on that date, or the date/service is invalid.",
                                    k409Conflict));
                                return;
                            }

                            Json::Value body;
                            body["status"] = "success";
                            body["message"] = "Booking created successfully.";
                            body["booking_id"] = saved[0]["booking_id"].as<int>();
                            body["booking_status"] = saved[0]["status"].as<std::string>();
                            body["technician_id"] = technicianId;
                            callback(jsonResponse(body));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            const std::string message = e.base().what();
                            LOG_ERROR << "Booking creation failed: " << message;
                            if (message.find("duplicate key") != std::string::npos)
                            {
                                callback(errorResponse(
                                    "This technician has just been booked for that date. Please choose another.",
                                    k409Conflict));
                            }
                            else
                            {
                                callback(errorResponse("Could not create the booking.",
                                                       k500InternalServerError));
                            }
                        },
                        customerId,
                        serviceId,
                        technicianId,
                        problem,
                        address,
                        bookingDate);
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Booking authentication failed: " << e.base().what();
                    callback(errorResponse("Could not verify your account.",
                                           k500InternalServerError));
                },
                tokenHash);
        },
        {Post});

    // CUSTOMER BOOKING TRACKING - ONLY RETURNS THE LOGGED-IN CUSTOMER'S BOOKINGS
    app().registerHandler(
        "/api/bookings",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const std::string tokenHash = requestTokenHash(request);

            if (tokenHash.empty())
            {
                callback(errorResponse("Please log in to view your bookings.",
                                       k401Unauthorized));
                return;
            }

            auto db = app().getDbClient();
            db->execSqlAsync(
                "SELECT c.customer_id FROM customer_sessions cs "
                "JOIN customers c ON c.customer_id = cs.customer_id "
                "WHERE cs.token_hash = $1 AND cs.expires_at > NOW() LIMIT 1",
                [db, callback](const orm::Result& authResult)
                {
                    if (authResult.empty())
                    {
                        callback(errorResponse("Your session has expired. Please log in again.",
                                               k401Unauthorized));
                        return;
                    }

                    const int customerId = authResult[0]["customer_id"].as<int>();
                    db->execSqlAsync(
                        "SELECT b.booking_id, b.problem, b.address, "
                        "b.booking_date::text AS booking_date, b.status, "
                        "s.service_name, t.name AS technician_name, "
                        "t.phone AS technician_phone, "
                        "COALESCE(p.payment_status, 'Not paid') AS payment_status, "
                        "COALESCE(p.payment_method, '') AS payment_method, "
                        "COALESCE(p.amount, 0) AS payment_amount "
                        "FROM bookings b "
                        "JOIN services s ON s.service_id = b.service_id "
                        "JOIN technicians t ON t.technician_id = b.technician_id "
                        "LEFT JOIN LATERAL ("
                        " SELECT payment_status, payment_method, amount FROM payments "
                        " WHERE booking_id = b.booking_id "
                        " ORDER BY payment_id DESC LIMIT 1"
                        ") p ON TRUE "
                        "WHERE b.customer_id = $1 "
                        "ORDER BY b.booking_date DESC, b.booking_id DESC",
                        [callback](const orm::Result& result)
                        {
                            Json::Value body;
                            body["status"] = "success";
                            body["bookings"] = Json::Value(Json::arrayValue);

                            for (const auto& row : result)
                            {
                                Json::Value item;
                                item["booking_id"] = row["booking_id"].as<int>();
                                item["problem"] = row["problem"].as<std::string>();
                                item["address"] = row["address"].as<std::string>();
                                item["booking_date"] = row["booking_date"].as<std::string>();
                                item["status"] = row["status"].as<std::string>();
                                item["service_name"] = row["service_name"].as<std::string>();
                                item["technician_name"] = row["technician_name"].as<std::string>();
                                item["technician_phone"] = row["technician_phone"].isNull()
                                    ? "" : row["technician_phone"].as<std::string>();
                                item["payment_status"] = row["payment_status"].as<std::string>();
                                item["payment_method"] = row["payment_method"].as<std::string>();
                                item["payment_amount"] = row["payment_amount"].as<double>();
                                body["bookings"].append(item);
                            }
                            callback(jsonResponse(body));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Booking list failed: " << e.base().what();
                            callback(errorResponse("Could not load your bookings.",
                                                   k500InternalServerError));
                        },
                        customerId);
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Booking session check failed: " << e.base().what();
                    callback(errorResponse("Could not verify your account.",
                                           k500InternalServerError));
                },
                tokenHash);
        },
        {Get});

    // LEGACY PAYMENT ENDPOINT: disabled so clients cannot submit arbitrary amounts.
    app().registerHandler(
        "/api/payments",
        [](const HttpRequestPtr&,
           std::function<void(const HttpResponsePtr&)>&& callback)
        {
            callback(errorResponse(
                "This legacy payment endpoint is disabled. Use the secure Fixora checkout.",
                k400BadRequest));
        },
        {Post});

    // CASH AFTER SERVICE: amount is always read from the service record, never from the browser.
    app().registerHandler(
        "/api/payments/cash",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            auto json = request->getJsonObject();
            const std::string tokenHash = requestTokenHash(request);
            if (tokenHash.empty())
            {
                callback(errorResponse("Please log in before selecting cash payment.",
                                       k401Unauthorized));
                return;
            }
            if (!json || !json->isMember("booking_id"))
            {
                callback(errorResponse("Booking ID is required.", k400BadRequest));
                return;
            }
            const int bookingId = (*json)["booking_id"].asInt();
            if (bookingId <= 0)
            {
                callback(errorResponse("Invalid booking ID.", k400BadRequest));
                return;
            }

            auto db = app().getDbClient();
            db->execSqlAsync(
                "SELECT b.booking_id, b.status, s.base_price "
                "FROM bookings b JOIN services s ON s.service_id = b.service_id "
                "JOIN customer_sessions cs ON cs.customer_id = b.customer_id "
                "WHERE b.booking_id = $1 AND cs.token_hash = $2 "
                "AND cs.expires_at > NOW() LIMIT 1",
                [db, callback, bookingId](const orm::Result& owned)
                {
                    if (owned.empty())
                    {
                        callback(errorResponse("Booking not found for this customer.",
                                               k404NotFound));
                        return;
                    }
                    const std::string bookingStatus = owned[0]["status"].as<std::string>();
                    const double amount = owned[0]["base_price"].as<double>();
                    if (bookingStatus == "Cancelled")
                    {
                        callback(errorResponse("Cancelled bookings cannot use cash payment.",
                                               k409Conflict));
                        return;
                    }
                    db->execSqlAsync(
                        "SELECT payment_id, amount, payment_status, payment_method "
                        "FROM payments WHERE booking_id = $1 "
                        "ORDER BY payment_id DESC LIMIT 1",
                        [db, callback, bookingId, amount](const orm::Result& previous)
                        {
                            if (!previous.empty())
                            {
                                const std::string oldStatus = previous[0]["payment_status"].as<std::string>();
                                const std::string oldMethod = previous[0]["payment_method"].as<std::string>();
                                if (oldStatus == "Successful" || oldStatus == "Review" ||
                                    oldStatus == "Collected")
                                {
                                    callback(errorResponse("This booking already has a recorded payment.",
                                                           k409Conflict));
                                    return;
                                }
                                if (oldStatus == "Due" && oldMethod == "Cash after service")
                                {
                                    Json::Value body;
                                    body["status"] = "success";
                                    body["message"] = "Cash payment is already due after service completion.";
                                    body["payment_id"] = previous[0]["payment_id"].as<int>();
                                    body["amount"] = previous[0]["amount"].as<double>();
                                    body["payment_status"] = "Due";
                                    callback(jsonResponse(body));
                                    return;
                                }
                                if (oldStatus == "Initiated" || oldStatus == "Pending")
                                {
                                    callback(errorResponse("An online payment is already pending for this booking. Complete or cancel it before choosing cash.",
                                                           k409Conflict));
                                    return;
                                }
                            }
                            db->execSqlAsync(
                                "INSERT INTO payments (booking_id, amount, payment_method, payment_status) "
                                "VALUES ($1, $2, 'Cash after service', 'Due') "
                                "RETURNING payment_id, amount, payment_status",
                                [callback](const orm::Result& saved)
                                {
                                    Json::Value body;
                                    body["status"] = "success";
                                    body["message"] = "Cash is due after the technician completes the service.";
                                    body["payment_id"] = saved[0]["payment_id"].as<int>();
                                    body["amount"] = saved[0]["amount"].as<double>();
                                    body["payment_status"] = saved[0]["payment_status"].as<std::string>();
                                    callback(jsonResponse(body));
                                },
                                [callback](const orm::DrogonDbException& e)
                                {
                                    LOG_ERROR << "Cash payment record failed: " << e.base().what();
                                    callback(errorResponse("Could not record cash payment.",
                                                           k500InternalServerError));
                                },
                                bookingId, amount);
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Existing payment lookup failed: " << e.base().what();
                            callback(errorResponse("Could not check existing payments.",
                                                   k500InternalServerError));
                        },
                        bookingId);
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Cash booking ownership check failed: " << e.base().what();
                    callback(errorResponse("Could not verify this booking.",
                                           k500InternalServerError));
                },
                bookingId, tokenHash);
        },
        {Post});

    // ONLINE PAYMENT: initiate an SSLCommerz hosted checkout session for bKash/Nagad mobile banking.
    app().registerHandler(
        "/api/payments/sslcommerz/initiate",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            auto json = request->getJsonObject();
            const std::string tokenHash = requestTokenHash(request);
            if (tokenHash.empty())
            {
                callback(errorResponse("Please log in before making an online payment.",
                                       k401Unauthorized));
                return;
            }
            if (!json || !json->isMember("booking_id") || !json->isMember("payment_method"))
            {
                callback(errorResponse("Booking ID and preferred mobile banking method are required.",
                                       k400BadRequest));
                return;
            }
            const int bookingId = (*json)["booking_id"].asInt();
            const std::string preferred = lower(trim((*json)["payment_method"].asString()));
            if (bookingId <= 0 || (preferred != "bkash" && preferred != "nagad"))
            {
                callback(errorResponse("Choose bKash or Nagad and provide a valid booking ID.",
                                       k400BadRequest));
                return;
            }

            const auto config = loadSslCommerzConfig();
            if (config.storeId.empty() || config.storePassword.empty())
            {
                LOG_WARN << "SSLCommerz initiation blocked: merchant credentials are not configured.";
                callback(errorResponse("SSLCommerz Store ID and Store Password are not configured on the backend.",
                                       k503ServiceUnavailable));
                return;
            }
            if (config.publicApiUrl.rfind("https://", 0) != 0)
            {
                LOG_WARN << "SSLCommerz initiation blocked: FIXORA_PUBLIC_API_URL is not a public HTTPS URL.";
                callback(errorResponse("Online checkout requires a public HTTPS backend URL for SSLCommerz callbacks and IPN.",
                                       k503ServiceUnavailable));
                return;
            }

            auto db = app().getDbClient();
            db->execSqlAsync(
                "SELECT b.booking_id, b.status, s.service_name, s.base_price, "
                "c.name, COALESCE(c.email, '') AS email, COALESCE(c.phone, '') AS phone, "
                "b.address "
                "FROM bookings b JOIN services s ON s.service_id = b.service_id "
                "JOIN customers c ON c.customer_id = b.customer_id "
                "JOIN customer_sessions cs ON cs.customer_id = c.customer_id "
                "WHERE b.booking_id = $1 AND cs.token_hash = $2 "
                "AND cs.expires_at > NOW() LIMIT 1",
                [db, callback, config, bookingId, preferred](const orm::Result& owned)
                {
                    if (owned.empty())
                    {
                        callback(errorResponse("Booking not found for this customer.",
                                               k404NotFound));
                        return;
                    }
                    if (owned[0]["status"].as<std::string>() == "Cancelled")
                    {
                        callback(errorResponse("Cancelled bookings cannot be paid.",
                                               k409Conflict));
                        return;
                    }
                    const double amount = owned[0]["base_price"].as<double>();
                    const std::string customerName = owned[0]["name"].as<std::string>();
                    const std::string email = owned[0]["email"].as<std::string>();
                    const std::string phone = owned[0]["phone"].as<std::string>();
                    const std::string address = owned[0]["address"].as<std::string>();
                    const std::string serviceName = owned[0]["service_name"].as<std::string>();
                    if (amount < 10.0 || amount > 500000.0)
                    {
                        callback(errorResponse("SSLCommerz accepts BDT transactions from ৳10 to ৳500,000.",
                                               k400BadRequest));
                        return;
                    }
                    if (!validEmail(email) || phone.empty())
                    {
                        callback(errorResponse("Please add a valid email address and phone number to your customer profile before paying online.",
                                               k400BadRequest));
                        return;
                    }

                    db->execSqlAsync(
                        "SELECT payment_status FROM payments WHERE booking_id = $1 "
                        "ORDER BY payment_id DESC LIMIT 1",
                        [db, callback, config, bookingId, preferred, amount,
                         customerName, email, phone, address, serviceName](const orm::Result& previous)
                        {
                            if (!previous.empty())
                            {
                                const std::string status = previous[0]["payment_status"].as<std::string>();
                                if (status == "Successful" || status == "Review" ||
                                    status == "Due" || status == "Collected" ||
                                    status == "Initiated" || status == "Pending")
                                {
                                    callback(errorResponse("A payment is already recorded or pending for this booking.",
                                                           k409Conflict));
                                    return;
                                }
                            }

                            const std::string randomPart = randomHex(8);
                            const std::string tranId = "FX" + std::to_string(bookingId) + randomPart;
                            if (randomPart.empty())
                            {
                                callback(errorResponse("Could not generate a secure transaction reference.",
                                                       k500InternalServerError));
                                return;
                            }
                            db->execSqlAsync(
                                "INSERT INTO payments (booking_id, amount, payment_method, payment_status, transaction_ref) "
                                "VALUES ($1, $2, $3, 'Initiated', $4) RETURNING payment_id",
                                [callback, config, bookingId, preferred, tranId, amount,
                                 customerName, email, phone, address, serviceName](const orm::Result& saved)
                                {
                                    const int paymentId = saved[0]["payment_id"].as<int>();
                                    auto client = HttpClient::newHttpClient(config.host);
                                    auto gatewayRequest = HttpRequest::newHttpFormPostRequest();
                                    gatewayRequest->setPath("/gwprocess/v4/api.php");
                                    gatewayRequest->setBodyParameter("store_id", config.storeId);
                                    gatewayRequest->setBodyParameter("store_passwd", config.storePassword);
                                    std::ostringstream amountText;
                                    amountText << std::fixed << std::setprecision(2) << amount;
                                    gatewayRequest->setBodyParameter("total_amount", amountText.str());
                                    gatewayRequest->setBodyParameter("currency", "BDT");
                                    gatewayRequest->setBodyParameter("tran_id", tranId);
                                    gatewayRequest->setBodyParameter("success_url", config.publicApiUrl + "/api/payments/sslcommerz/success");
                                    gatewayRequest->setBodyParameter("fail_url", config.publicApiUrl + "/api/payments/sslcommerz/fail");
                                    gatewayRequest->setBodyParameter("cancel_url", config.publicApiUrl + "/api/payments/sslcommerz/cancel");
                                    gatewayRequest->setBodyParameter("ipn_url", config.publicApiUrl + "/api/payments/sslcommerz/ipn");
                                    gatewayRequest->setBodyParameter("cus_name", customerName.substr(0, 50));
                                    gatewayRequest->setBodyParameter("cus_email", email.substr(0, 50));
                                    gatewayRequest->setBodyParameter("cus_add1", address.substr(0, 50));
                                    gatewayRequest->setBodyParameter("cus_city", "Dhaka");
                                    gatewayRequest->setBodyParameter("cus_state", "Dhaka");
                                    gatewayRequest->setBodyParameter("cus_postcode", "1000");
                                    gatewayRequest->setBodyParameter("cus_country", "Bangladesh");
                                    gatewayRequest->setBodyParameter("cus_phone", phone.substr(0, 20));
                                    gatewayRequest->setBodyParameter("shipping_method", "NO");
                                    gatewayRequest->setBodyParameter("product_name", serviceName.substr(0, 100));
                                    gatewayRequest->setBodyParameter("product_category", "Home Service");
                                    gatewayRequest->setBodyParameter("product_profile", "general");
                                    // Restrict the hosted gateway to enabled mobile-banking channels.
                                    // The customer confirms the actual wallet on the SSLCommerz page.
                                    gatewayRequest->setBodyParameter("multi_card_name", "mobilebank");
                                    gatewayRequest->setBodyParameter("value_a", std::to_string(bookingId));
                                    gatewayRequest->setBodyParameter("value_b", std::to_string(paymentId));
                                    gatewayRequest->setBodyParameter("value_c", preferred);

                                    client->sendRequest(
                                        gatewayRequest,
                                        [callback, config, bookingId, paymentId, tranId]
                                        (ReqResult result, const HttpResponsePtr& response)
                                        {
                                            if (result != ReqResult::Ok || !response ||
                                                response->statusCode() != k200OK)
                                            {
                                                LOG_ERROR << "SSLCommerz session request failed. Result code: "
                                                          << static_cast<int>(result)
                                                          << ", response present: " << static_cast<bool>(response);
                                                auto db2 = app().getDbClient();
                                                db2->execSqlAsync(
                                                    "UPDATE payments SET payment_status = 'Failed' WHERE payment_id = $1 AND payment_status = 'Initiated'",
                                                    [callback](const orm::Result&)
                                                    {
                                                        callback(errorResponse("Could not connect to SSLCommerz. Your booking remains saved; retry payment from My Bookings after gateway connectivity is restored.",
                                                                               k502BadGateway));
                                                    },
                                                    [callback](const orm::DrogonDbException& e)
                                                    {
                                                        LOG_ERROR << "Failed to mark payment attempt as Failed: " << e.base().what();
                                                        callback(errorResponse("SSLCommerz connection failed and payment status could not be updated. Contact Fixora support before retrying.",
                                                                               k502BadGateway));
                                                    },
                                                    paymentId);
                                                return;
                                            }
                                            const auto gatewayJson = response->getJsonObject();
                                            if (!gatewayJson ||
                                                (*gatewayJson)["status"].asString() != "SUCCESS" ||
                                                !(*gatewayJson).isMember("GatewayPageURL"))
                                            {
                                                auto db2 = app().getDbClient();
                                                db2->execSqlAsync(
                                                    "UPDATE payments SET payment_status = 'Failed' WHERE payment_id = $1 AND payment_status = 'Initiated'",
                                                    [callback](const orm::Result&)
                                                    {
                                                        callback(errorResponse("SSLCommerz could not create a checkout session. Check your merchant credentials and enabled mobile-banking channels.",
                                                                               k502BadGateway));
                                                    },
                                                    [callback](const orm::DrogonDbException& e)
                                                    {
                                                        LOG_ERROR << "Failed to update rejected gateway attempt: " << e.base().what();
                                                        callback(errorResponse("SSLCommerz rejected the checkout session and payment status could not be updated.",
                                                                               k502BadGateway));
                                                    },
                                                    paymentId);
                                                return;
                                            }
                                            const std::string gatewayUrl = (*gatewayJson)["GatewayPageURL"].asString();
                                            const std::string allowedPrefix = config.mode == "live"
                                                ? "https://securepay.sslcommerz.com/"
                                                : "https://sandbox.sslcommerz.com/";
                                            if (gatewayUrl.rfind(allowedPrefix, 0) != 0)
                                            {
                                                callback(errorResponse("SSLCommerz returned an unexpected checkout URL.",
                                                                       k502BadGateway));
                                                return;
                                            }
                                            Json::Value body;
                                            body["status"] = "success";
                                            body["payment_id"] = paymentId;
                                            body["booking_id"] = bookingId;
                                            body["transaction_ref"] = tranId;
                                            body["gateway_url"] = gatewayUrl;
                                            body["message"] = "Redirecting to SSLCommerz hosted checkout.";
                                            callback(jsonResponse(body));
                                        },
                                        25.0);
                                },
                                [callback](const orm::DrogonDbException& e)
                                {
                                    LOG_ERROR << "Online payment record creation failed: " << e.base().what();
                                    callback(errorResponse("Could not create an online payment record.",
                                                           k500InternalServerError));
                                },
                                bookingId, amount,
                                preferred == "bkash" ? "bKash" : "Nagad",
                                tranId);
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Online payment duplicate check failed: " << e.base().what();
                            callback(errorResponse("Could not check existing payment records.",
                                                   k500InternalServerError));
                        },
                        bookingId);
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Online payment ownership check failed: " << e.base().what();
                    callback(errorResponse("Could not verify this booking.",
                                           k500InternalServerError));
                },
                bookingId, tokenHash);
        },
        {Post});

    // SSLCommerz success callback: always validate server-to-server before marking paid.
    app().registerHandler(
        "/api/payments/sslcommerz/success",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& callback)
        {
            const std::string tranId = trim(request->getParameter("tran_id"));
            const std::string valId = trim(request->getParameter("val_id"));
            if (tranId.empty() || valId.empty())
            {
                callback(redirectToCustomer("verification_pending", 0));
                return;
            }
            validateSslCommerzTransaction(
                tranId, valId,
                [callback](bool ok, int bookingId, const std::string& status)
                {
                    callback(redirectToCustomer(
                        ok && status == "Successful" ? "success" :
                        (ok && status == "Review" ? "review" : "verification_pending"),
                        bookingId));
                });
        },
        {Get, Post});

    // IPN callback is server-to-server and does not depend on a customer session.
    app().registerHandler(
        "/api/payments/sslcommerz/ipn",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& callback)
        {
            const std::string status = trim(request->getParameter("status"));
            const std::string tranId = trim(request->getParameter("tran_id"));
            const std::string valId = trim(request->getParameter("val_id"));
            if (status != "VALID" || tranId.empty() || valId.empty())
            {
                auto response = HttpResponse::newHttpResponse();
                response->setBody("ACK");
                callback(response);
                return;
            }
            validateSslCommerzTransaction(
                tranId, valId,
                [callback](bool, int, const std::string&)
                {
                    auto response = HttpResponse::newHttpResponse();
                    response->setBody("ACK");
                    callback(response);
                });
        },
        {Post});

    // Failed and cancelled callbacks never mark a transaction as paid.
    auto registerNonSuccessCallback = [](const std::string& path,
                                         const std::string& paymentStatus,
                                         const std::string& resultLabel)
    {
        app().registerHandler(
            path,
            [paymentStatus, resultLabel](const HttpRequestPtr& request,
                std::function<void(const HttpResponsePtr&)>&& callback)
            {
                const std::string tranId = trim(request->getParameter("tran_id"));
                auto finish = [callback, resultLabel](int bookingId)
                {
                    callback(redirectToCustomer(resultLabel, bookingId));
                };
                if (tranId.empty())
                {
                    finish(0);
                    return;
                }
                auto db = app().getDbClient();
                db->execSqlAsync(
                    "UPDATE payments SET payment_status = $1 "
                    "WHERE transaction_ref = $2 AND payment_status IN ('Initiated', 'Pending') "
                    "RETURNING booking_id",
                    [finish](const orm::Result& result)
                    {
                        finish(result.empty() ? 0 : result[0]["booking_id"].as<int>());
                    },
                    [finish](const orm::DrogonDbException& e)
                    {
                        LOG_ERROR << "Gateway callback status update failed: " << e.base().what();
                        finish(0);
                    },
                    paymentStatus, tranId);
            },
            {Get, Post});
    };
    registerNonSuccessCallback("/api/payments/sslcommerz/fail", "Failed", "failed");
    registerNonSuccessCallback("/api/payments/sslcommerz/cancel", "Cancelled", "cancelled");

    // Admin confirms that the technician has collected the cash after service completion.
    app().registerHandler(
        "/api/admin/payments/collect-cash",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            auto json = request->getJsonObject();
            if (!json || !json->isMember("payment_id"))
            {
                callback(errorResponse("Payment ID is required.", k400BadRequest));
                return;
            }
            const int paymentId = (*json)["payment_id"].asInt();
            if (paymentId <= 0)
            {
                callback(errorResponse("Invalid payment ID.", k400BadRequest));
                return;
            }
            withAdminSession(request, callback,
                [paymentId](auto db, ResponseCallback callback)
                {
                    db->execSqlAsync(
                        "UPDATE payments p SET payment_status = 'Collected', payment_date = NOW() "
                        "FROM bookings b WHERE p.payment_id = $1 AND p.booking_id = b.booking_id "
                        "AND p.payment_method = 'Cash after service' AND p.payment_status = 'Due' "
                        "AND b.status = 'Completed' RETURNING p.payment_id, p.booking_id, p.amount",
                        [callback](const orm::Result& result)
                        {
                            if (result.empty())
                            {
                                callback(errorResponse("Cash payment is not due, or it has already been collected.",
                                                       k409Conflict));
                                return;
                            }
                            Json::Value body;
                            body["status"] = "success";
                            body["message"] = "Cash collection recorded.";
                            body["payment_id"] = result[0]["payment_id"].as<int>();
                            body["booking_id"] = result[0]["booking_id"].as<int>();
                            body["amount"] = result[0]["amount"].as<double>();
                            body["payment_status"] = "Collected";
                            callback(jsonResponse(body));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Cash collection update failed: " << e.base().what();
                            callback(errorResponse("Could not record cash collection.",
                                                   k500InternalServerError));
                        },
                        paymentId);
                });
        },
        {Post});

    // ==========================================
    // FIXORA ADMIN LOGIN
    // ==========================================

    app().registerHandler(
        "/api/admin/login",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            auto json = request->getJsonObject();

            if (!json || !json->isMember("email") ||
                !json->isMember("password"))
            {
                callback(errorResponse(
                    "Email and password are required.",
                    k400BadRequest));
                return;
            }

            const std::string email =
                lower(trim((*json)["email"].asString()));

            const std::string password =
                (*json)["password"].asString();

            if (!validEmail(email) || password.empty())
            {
                callback(errorResponse(
                    "Invalid email or password.",
                    k400BadRequest));
                return;
            }

            auto db = app().getDbClient();

            db->execSqlAsync(
                "SELECT admin_id, name, email, password_hash "
                "FROM admins "
                "WHERE LOWER(email) = $1 "
                "AND is_active = TRUE LIMIT 1",

                [db, callback, password](const orm::Result& result)
                {
                    if (result.empty())
                    {
                        callback(errorResponse(
                            "Incorrect email or password.",
                            k401Unauthorized));
                        return;
                    }

                    const std::string storedHash =
                        result[0]["password_hash"].as<std::string>();

                    if (!FixoraAdminAuth::verifyPassword(
                            password, storedHash))
                    {
                        callback(errorResponse(
                            "Incorrect email or password.",
                            k401Unauthorized));
                        return;
                    }

                    const std::string token =
                        FixoraAdminAuth::generateToken();

                    if (token.empty())
                    {
                        callback(errorResponse(
                            "Could not create secure session.",
                            k500InternalServerError));
                        return;
                    }

                    const std::string tokenHash =
                        FixoraAdminAuth::hashToken(token);

                    const int adminId =
                        result[0]["admin_id"].as<int>();

                    const std::string name =
                        result[0]["name"].as<std::string>();

                    const std::string adminEmail =
                        result[0]["email"].as<std::string>();

                    db->execSqlAsync(
                        "INSERT INTO admin_sessions "
                        "(admin_id, token_hash, expires_at) "
                        "VALUES ($1, $2, NOW() + INTERVAL '30 days')",

                        [callback, token, adminId,
                         name, adminEmail](const orm::Result&)
                        {
                            Json::Value body;
                            body["status"] = "success";
                            body["message"] = "Admin login successful.";
                            body["token"] = token;
                            body["admin"]["admin_id"] = adminId;
                            body["admin"]["name"] = name;
                            body["admin"]["email"] = adminEmail;

                            callback(jsonResponse(body));
                        },

                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Admin session creation failed: "
                                      << e.base().what();

                            callback(errorResponse(
                                "Could not create admin session.",
                                k500InternalServerError));
                        },

                        adminId,
                        tokenHash);
                },

                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Admin login failed: "
                              << e.base().what();

                    callback(errorResponse(
                        "Admin login could not be completed.",
                        k500InternalServerError));
                },

                email);
        },
        {Post});


    // ==========================================
    // ADMIN SESSION VALIDATION
    // ==========================================

    app().registerHandler(
        "/api/admin/me",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);

            const std::string token =
                bearerToken(request);

            if (token.empty() || token.size() > 200)
            {
                callback(errorResponse(
                    "Admin login required.",
                    k401Unauthorized));
                return;
            }

            const std::string tokenHash =
                FixoraAdminAuth::hashToken(token);

            auto db = app().getDbClient();

            db->execSqlAsync(
                "SELECT a.admin_id, a.name, a.email "
                "FROM admin_sessions s "
                "JOIN admins a ON a.admin_id = s.admin_id "
                "WHERE s.token_hash = $1 "
                "AND s.expires_at > NOW() "
                "AND a.is_active = TRUE LIMIT 1",

                [callback](const orm::Result& result)
                {
                    if (result.empty())
                    {
                        callback(errorResponse(
                            "Admin session expired or invalid.",
                            k401Unauthorized));
                        return;
                    }

                    Json::Value body;
                    body["status"] = "success";
                    body["admin"]["admin_id"] =
                        result[0]["admin_id"].as<int>();
                    body["admin"]["name"] =
                        result[0]["name"].as<std::string>();
                    body["admin"]["email"] =
                        result[0]["email"].as<std::string>();

                    callback(jsonResponse(body));
                },

                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Admin session validation failed: "
                              << e.base().what();

                    callback(errorResponse(
                        "Could not validate admin session.",
                        k500InternalServerError));
                },

                tokenHash);
        },
        {Get});


    // ==========================================
    // ADMIN LOGOUT
    // ==========================================

    app().registerHandler(
        "/api/admin/logout",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);

            const std::string token = bearerToken(request);

            if (token.empty() || token.size() > 200)
            {
                callback(errorResponse(
                    "No active admin session supplied.",
                    k401Unauthorized));
                return;
            }

            const std::string tokenHash =
                FixoraAdminAuth::hashToken(token);

            auto db = app().getDbClient();

            db->execSqlAsync(
                "DELETE FROM admin_sessions WHERE token_hash = $1",

                [callback](const orm::Result&)
                {
                    Json::Value body;
                    body["status"] = "success";
                    body["message"] = "Admin logged out successfully.";

                    callback(jsonResponse(body));
                },

                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Admin logout failed: "
                              << e.base().what();

                    callback(errorResponse(
                        "Admin logout failed.",
                        k500InternalServerError));
                },

                tokenHash);
        },
        {Post});


    // ==========================================
    // ADMIN DASHBOARD STATISTICS
    // ==========================================

    app().registerHandler(
        "/api/admin/dashboard",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);

            const std::string token = bearerToken(request);

            if (token.empty() || token.size() > 200)
            {
                callback(errorResponse(
                    "Admin login required.",
                    k401Unauthorized));
                return;
            }

            const std::string tokenHash =
                FixoraAdminAuth::hashToken(token);

            auto db = app().getDbClient();

            db->execSqlAsync(
                "SELECT s.admin_id "
                "FROM admin_sessions s "
                "JOIN admins a ON a.admin_id = s.admin_id "
                "WHERE s.token_hash = $1 "
                "AND s.expires_at > NOW() "
                "AND a.is_active = TRUE",

                [db, callback](const orm::Result& auth)
                {
                    if (auth.empty())
                    {
                        callback(errorResponse(
                            "Unauthorized admin access.",
                            k401Unauthorized));
                        return;
                    }

                    db->execSqlAsync(
                        "SELECT "
                        "(SELECT COUNT(*) FROM customers) AS customers, "
                        "(SELECT COUNT(*) FROM technicians) AS technicians, "
                        "(SELECT COUNT(*) FROM services) AS services, "
                        "(SELECT COUNT(*) FROM bookings) AS bookings, "
                        "(SELECT COUNT(*) FROM payments) AS payments",

                        [callback](const orm::Result& result)
                        {
                            if (result.empty())
                            {
                                callback(errorResponse(
                                    "Dashboard data unavailable.",
                                    k500InternalServerError));
                                return;
                            }

                            Json::Value body;
                            body["status"] = "success";
                            body["dashboard"]["customers"] =
                                result[0]["customers"].as<int>();
                            body["dashboard"]["technicians"] =
                                result[0]["technicians"].as<int>();
                            body["dashboard"]["services"] =
                                result[0]["services"].as<int>();
                            body["dashboard"]["bookings"] =
                                result[0]["bookings"].as<int>();
                            body["dashboard"]["payments"] =
                                result[0]["payments"].as<int>();

                            callback(jsonResponse(body));
                        },

                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Admin dashboard failed: "
                                      << e.base().what();

                            callback(errorResponse(
                                "Could not load dashboard.",
                                k500InternalServerError));
                        });
                },

                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Admin authorization failed: "
                              << e.base().what();

                    callback(errorResponse(
                        "Could not verify admin access.",
                        k500InternalServerError));
                },

                tokenHash);
        },
        {Get});




    // ==========================================
    // ADMIN: LIST ALL BOOKINGS (REAL DATABASE DATA)
    // ==========================================

    app().registerHandler(
        "/api/admin/bookings",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const std::string token = bearerToken(request);

            if (token.empty() || token.size() > 200)
            {
                callback(errorResponse("Admin login required.", k401Unauthorized));
                return;
            }

            const std::string tokenHash = FixoraAdminAuth::hashToken(token);
            auto db = app().getDbClient();

            db->execSqlAsync(
                "SELECT s.admin_id FROM admin_sessions s "
                "JOIN admins a ON a.admin_id = s.admin_id "
                "WHERE s.token_hash = $1 AND s.expires_at > NOW() "
                "AND a.is_active = TRUE LIMIT 1",
                [db, callback](const orm::Result& auth)
                {
                    if (auth.empty())
                    {
                        callback(errorResponse("Unauthorized admin access.", k401Unauthorized));
                        return;
                    }

                    const std::string sql =
                        "SELECT b.booking_id, b.customer_id, "
                        "COALESCE(c.name, '') AS customer_name, "
                        "COALESCE(c.phone, '') AS customer_phone, "
                        "COALESCE(c.email, '') AS customer_email, "
                        "b.service_id, COALESCE(s.service_name, '') AS service_name, "
                        "COALESCE(s.base_price, 0) AS base_price, "
                        "COALESCE(b.technician_id, 0) AS technician_id, "
                        "COALESCE(t.name, 'Unassigned') AS technician_name, "
                        "COALESCE(t.phone, '') AS technician_phone, "
                        "COALESCE(b.problem, '') AS problem, "
                        "COALESCE(b.address, '') AS address, "
                        "b.booking_date::text AS booking_date, "
                        "COALESCE(b.status, 'Pending') AS status, "
                        "COALESCE(p.payment_status, 'Not paid') AS payment_status, "
                        "COALESCE(p.amount, 0) AS payment_amount, "
                        "COALESCE(p.payment_method, '') AS payment_method "
                        "FROM bookings b "
                        "LEFT JOIN customers c ON c.customer_id = b.customer_id "
                        "LEFT JOIN services s ON s.service_id = b.service_id "
                        "LEFT JOIN technicians t ON t.technician_id = b.technician_id "
                        "LEFT JOIN LATERAL ( "
                        "  SELECT p1.payment_status, p1.amount, p1.payment_method "
                        "  FROM payments p1 WHERE p1.booking_id = b.booking_id "
                        "  ORDER BY p1.payment_id DESC LIMIT 1 "
                        ") p ON TRUE "
                        "ORDER BY b.booking_date DESC, b.booking_id DESC";

                    db->execSqlAsync(
                        sql,
                        [callback](const orm::Result& result)
                        {
                            Json::Value body;
                            body["status"] = "success";
                            body["bookings"] = Json::Value(Json::arrayValue);

                            for (const auto& row : result)
                            {
                                Json::Value item;
                                item["booking_id"] = row["booking_id"].as<int>();
                                item["customer_id"] = row["customer_id"].as<int>();
                                item["customer_name"] = row["customer_name"].as<std::string>();
                                item["customer_phone"] = row["customer_phone"].as<std::string>();
                                item["customer_email"] = row["customer_email"].as<std::string>();
                                item["service_id"] = row["service_id"].as<int>();
                                item["service_name"] = row["service_name"].as<std::string>();
                                item["base_price"] = row["base_price"].as<double>();
                                item["technician_id"] = row["technician_id"].as<int>();
                                item["technician_name"] = row["technician_name"].as<std::string>();
                                item["technician_phone"] = row["technician_phone"].as<std::string>();
                                item["problem"] = row["problem"].as<std::string>();
                                item["address"] = row["address"].as<std::string>();
                                item["booking_date"] = row["booking_date"].as<std::string>();
                                item["status"] = row["status"].as<std::string>();
                                item["payment_status"] = row["payment_status"].as<std::string>();
                                item["payment_amount"] = row["payment_amount"].as<double>();
                                item["payment_method"] = row["payment_method"].as<std::string>();
                                body["bookings"].append(item);
                            }

                            callback(jsonResponse(body));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Admin bookings list failed: " << e.base().what();
                            callback(errorResponse("Could not load booking records.", k500InternalServerError));
                        });
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Admin bookings authorization failed: " << e.base().what();
                    callback(errorResponse("Could not verify admin access.", k500InternalServerError));
                },
                tokenHash);
        },
        {Get});


    // ==========================================
    // ADMIN: LIST TECHNICIANS FOR BOOKING ASSIGNMENT
    // ==========================================

    app().registerHandler(
        "/api/admin/technicians",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const std::string token = bearerToken(request);

            if (token.empty() || token.size() > 200)
            {
                callback(errorResponse("Admin login required.", k401Unauthorized));
                return;
            }

            const std::string tokenHash = FixoraAdminAuth::hashToken(token);
            auto db = app().getDbClient();
            db->execSqlAsync(
                "SELECT s.admin_id FROM admin_sessions s "
                "JOIN admins a ON a.admin_id = s.admin_id "
                "WHERE s.token_hash = $1 AND s.expires_at > NOW() "
                "AND a.is_active = TRUE LIMIT 1",
                [db, callback](const orm::Result& auth)
                {
                    if (auth.empty())
                    {
                        callback(errorResponse("Unauthorized admin access.", k401Unauthorized));
                        return;
                    }

                    db->execSqlAsync(
                        "SELECT technician_id, name, COALESCE(phone, '') AS phone, "
                        "COALESCE(email, '') AS email, COALESCE(is_approved, TRUE) AS is_approved, "
                        "COALESCE(distance, 0) AS distance, COALESCE(rating, 0) AS rating, "
                        "COALESCE(active_jobs, 0) AS active_jobs "
                        "FROM technicians ORDER BY is_approved ASC, name",
                        [callback](const orm::Result& result)
                        {
                            Json::Value body;
                            body["status"] = "success";
                            body["technicians"] = Json::Value(Json::arrayValue);
                            for (const auto& row : result)
                            {
                                Json::Value item;
                                item["technician_id"] = row["technician_id"].as<int>();
                                item["name"] = row["name"].as<std::string>();
                                item["phone"] = row["phone"].as<std::string>();
                                item["email"] = row["email"].as<std::string>();
                                item["is_approved"] = row["is_approved"].as<bool>();
                                item["distance"] = row["distance"].as<double>();
                                item["rating"] = row["rating"].as<double>();
                                item["active_jobs"] = row["active_jobs"].as<int>();
                                body["technicians"].append(item);
                            }
                            callback(jsonResponse(body));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Admin technician list failed: " << e.base().what();
                            callback(errorResponse("Could not load technicians.", k500InternalServerError));
                        });
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Admin technician authorization failed: " << e.base().what();
                    callback(errorResponse("Could not verify admin access.", k500InternalServerError));
                },
                tokenHash);
        },
        {Get});


    // ==========================================
    // ADMIN: UPDATE BOOKING STATUS / ASSIGN TECHNICIAN
    // ==========================================

    app().registerHandler(
        "/api/admin/bookings/update",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const auto json = request->getJsonObject();
            if (!json || !json->isMember("booking_id") || !json->isMember("status"))
            {
                callback(errorResponse("Booking ID and status are required.", k400BadRequest));
                return;
            }

            const int bookingId = (*json)["booking_id"].asInt();
            const std::string status = trim((*json)["status"].asString());
            const int technicianId = json->isMember("technician_id")
                ? (*json)["technician_id"].asInt() : -1;

            const std::vector<std::string> allowedStatuses = {
                "Pending", "Confirmed", "Assigned", "In Progress", "Completed", "Cancelled"
            };
            if (bookingId <= 0 ||
                std::find(allowedStatuses.begin(), allowedStatuses.end(), status) == allowedStatuses.end() ||
                technicianId < -1)
            {
                callback(errorResponse("Invalid booking update details.", k400BadRequest));
                return;
            }

            const std::string token = bearerToken(request);
            if (token.empty() || token.size() > 200)
            {
                callback(errorResponse("Admin login required.", k401Unauthorized));
                return;
            }

            const std::string tokenHash = FixoraAdminAuth::hashToken(token);
            auto db = app().getDbClient();
            db->execSqlAsync(
                "SELECT s.admin_id FROM admin_sessions s "
                "JOIN admins a ON a.admin_id = s.admin_id "
                "WHERE s.token_hash = $1 AND s.expires_at > NOW() "
                "AND a.is_active = TRUE LIMIT 1",
                [db, callback, bookingId, status, technicianId](const orm::Result& auth)
                {
                    if (auth.empty())
                    {
                        callback(errorResponse("Unauthorized admin access.", k401Unauthorized));
                        return;
                    }

                    db->execSqlAsync(
                        "UPDATE bookings SET status = $2, "
                        "technician_id = CASE "
                        "WHEN $3::integer = -1 THEN technician_id "
                        "WHEN $3::integer = 0 THEN NULL "
                        "ELSE $3::integer END "
                        "WHERE booking_id = $1 "
                        "RETURNING booking_id, status, COALESCE(technician_id, 0) AS technician_id",
                        [callback](const orm::Result& result)
                        {
                            if (result.empty())
                            {
                                callback(errorResponse("Booking not found.", k404NotFound));
                                return;
                            }
                            Json::Value body;
                            body["status"] = "success";
                            body["message"] = "Booking updated successfully.";
                            body["booking"]["booking_id"] = result[0]["booking_id"].as<int>();
                            body["booking"]["status"] = result[0]["status"].as<std::string>();
                            body["booking"]["technician_id"] = result[0]["technician_id"].as<int>();
                            callback(jsonResponse(body));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Admin booking update failed: " << e.base().what();
                            callback(errorResponse(
                                "Could not save the booking. Check that the technician exists and is not already assigned to another active booking on this date.",
                                k409Conflict));
                        },
                        bookingId,
                        status,
                        technicianId);
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Admin booking update authorization failed: " << e.base().what();
                    callback(errorResponse("Could not verify admin access.", k500InternalServerError));
                },
                tokenHash);
        },
        {Post});


    // ==========================================
    // ADMIN: CUSTOMER MANAGEMENT
    // ==========================================

    app().registerHandler(
        "/api/admin/customers",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            withAdminSession(request, callback,
                [](auto db, ResponseCallback callback)
                {
                    db->execSqlAsync(
                        "SELECT c.customer_id, COALESCE(c.name, '') AS name, "
                        "COALESCE(c.email, '') AS email, COALESCE(c.phone, '') AS phone, "
                        "(SELECT COUNT(*) FROM bookings b WHERE b.customer_id = c.customer_id) AS booking_count "
                        "FROM customers c ORDER BY c.customer_id DESC",
                        [callback](const orm::Result& result)
                        {
                            Json::Value body;
                            body["status"] = "success";
                            body["customers"] = Json::Value(Json::arrayValue);
                            for (const auto& row : result)
                            {
                                Json::Value item;
                                item["customer_id"] = row["customer_id"].as<int>();
                                item["name"] = row["name"].as<std::string>();
                                item["email"] = row["email"].as<std::string>();
                                item["phone"] = row["phone"].as<std::string>();
                                item["booking_count"] = row["booking_count"].as<int>();
                                body["customers"].append(item);
                            }
                            callback(jsonResponse(body));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Admin customer list failed: " << e.base().what();
                            callback(errorResponse("Could not load customers.",
                                                   k500InternalServerError));
                        });
                });
        },
        {Get});

    app().registerHandler(
        "/api/admin/customers/create",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const auto json = request->getJsonObject();
            if (!json || !json->isMember("name") || !json->isMember("email") ||
                !json->isMember("password"))
            {
                callback(errorResponse("Name, email and password are required.",
                                       k400BadRequest));
                return;
            }

            const std::string name = trim((*json)["name"].asString());
            const std::string email = lower(trim((*json)["email"].asString()));
            const std::string phone = json->isMember("phone")
                ? trim((*json)["phone"].asString()) : "";
            const std::string password = (*json)["password"].asString();
            if (name.empty() || name.size() > 100 || !validEmail(email) ||
                email.size() > 100 || phone.size() > 30 ||
                password.size() < 8 || password.size() > 200)
            {
                callback(errorResponse("Enter valid customer details. Password must be at least 8 characters.",
                                       k400BadRequest));
                return;
            }

            const std::string passwordHash = makePasswordHash(password);
            if (passwordHash.empty())
            {
                callback(errorResponse("Secure password hashing failed.",
                                       k500InternalServerError));
                return;
            }

            withAdminSession(request, callback,
                [name, email, phone, passwordHash](auto db, ResponseCallback callback)
                {
                    db->execSqlAsync(
                        "INSERT INTO customers (name, email, phone, password_hash) "
                        "VALUES ($1, $2, $3, $4) "
                        "RETURNING customer_id, name, email, COALESCE(phone, '') AS phone",
                        [callback](const orm::Result& result)
                        {
                            Json::Value body;
                            body["status"] = "success";
                            body["message"] = "Customer created successfully.";
                            body["customer"]["customer_id"] = result[0]["customer_id"].as<int>();
                            body["customer"]["name"] = result[0]["name"].as<std::string>();
                            body["customer"]["email"] = result[0]["email"].as<std::string>();
                            body["customer"]["phone"] = result[0]["phone"].as<std::string>();
                            callback(jsonResponse(body, k201Created));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            const std::string message = e.base().what();
                            LOG_ERROR << "Admin customer create failed: " << message;
                            if (message.find("duplicate key") != std::string::npos)
                                callback(errorResponse("A customer with this email already exists.", k409Conflict));
                            else
                                callback(errorResponse("Could not create customer.", k500InternalServerError));
                        },
                        name, email, phone, passwordHash);
                });
        },
        {Post});

    app().registerHandler(
        "/api/admin/customers/update",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const auto json = request->getJsonObject();
            if (!json || !json->isMember("customer_id") || !json->isMember("name") ||
                !json->isMember("email"))
            {
                callback(errorResponse("Customer ID, name and email are required.",
                                       k400BadRequest));
                return;
            }

            const int customerId = (*json)["customer_id"].asInt();
            const std::string name = trim((*json)["name"].asString());
            const std::string email = lower(trim((*json)["email"].asString()));
            const std::string phone = json->isMember("phone")
                ? trim((*json)["phone"].asString()) : "";
            const std::string password = json->isMember("password")
                ? (*json)["password"].asString() : "";
            if (customerId <= 0 || name.empty() || name.size() > 100 ||
                !validEmail(email) || email.size() > 100 || phone.size() > 30 ||
                (!password.empty() && (password.size() < 8 || password.size() > 200)))
            {
                callback(errorResponse("Enter valid customer details. A new password must be at least 8 characters.",
                                       k400BadRequest));
                return;
            }

            std::string passwordHash;
            if (!password.empty())
            {
                passwordHash = makePasswordHash(password);
                if (passwordHash.empty())
                {
                    callback(errorResponse("Secure password hashing failed.",
                                           k500InternalServerError));
                    return;
                }
            }

            withAdminSession(request, callback,
                [customerId, name, email, phone, passwordHash](auto db, ResponseCallback callback)
                {
                    db->execSqlAsync(
                        "UPDATE customers SET name = $2, email = $3, phone = $4, "
                        "password_hash = CASE WHEN $5 = '' THEN password_hash ELSE $5 END "
                        "WHERE customer_id = $1 "
                        "RETURNING customer_id, name, email, COALESCE(phone, '') AS phone",
                        [callback](const orm::Result& result)
                        {
                            if (result.empty())
                            {
                                callback(errorResponse("Customer not found.", k404NotFound));
                                return;
                            }
                            Json::Value body;
                            body["status"] = "success";
                            body["message"] = "Customer updated successfully.";
                            body["customer"]["customer_id"] = result[0]["customer_id"].as<int>();
                            body["customer"]["name"] = result[0]["name"].as<std::string>();
                            body["customer"]["email"] = result[0]["email"].as<std::string>();
                            body["customer"]["phone"] = result[0]["phone"].as<std::string>();
                            callback(jsonResponse(body));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            const std::string message = e.base().what();
                            LOG_ERROR << "Admin customer update failed: " << message;
                            if (message.find("duplicate key") != std::string::npos)
                                callback(errorResponse("Another customer already uses this email.", k409Conflict));
                            else
                                callback(errorResponse("Could not update customer.", k500InternalServerError));
                        },
                        customerId, name, email, phone, passwordHash);
                });
        },
        {Post});


    // Admin approval for self-registered professionals.
    app().registerHandler(
        "/api/admin/technicians/approval",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const auto json = request->getJsonObject();
            if (!json || !json->isMember("technician_id") || !json->isMember("is_approved") ||
                !(*json)["is_approved"].isBool())
            {
                callback(errorResponse("Technician ID and approval state are required.", k400BadRequest));
                return;
            }
            const int technicianId = (*json)["technician_id"].asInt();
            const bool approved = (*json)["is_approved"].asBool();
            if (technicianId <= 0)
            {
                callback(errorResponse("Invalid technician ID.", k400BadRequest));
                return;
            }
            withAdminSession(request, callback,
                [technicianId, approved](auto db, ResponseCallback callback)
                {
                    db->execSqlAsync(
                        "UPDATE technicians SET is_approved = $2 WHERE technician_id = $1 "
                        "RETURNING technician_id, is_approved",
                        [callback](const orm::Result& result)
                        {
                            if (result.empty())
                            {
                                callback(errorResponse("Technician not found.", k404NotFound));
                                return;
                            }
                            Json::Value body;
                            body["status"] = "success";
                            body["message"] = result[0]["is_approved"].as<bool>()
                                ? "Technician approved." : "Technician approval revoked.";
                            body["is_approved"] = result[0]["is_approved"].as<bool>();
                            callback(jsonResponse(body));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Technician approval update failed: " << e.base().what();
                            callback(errorResponse("Could not update technician approval.", k500InternalServerError));
                        },
                        technicianId, approved);
                });
        },
        {Post});

    // ==========================================
    // ADMIN: TECHNICIAN CREATE / UPDATE
    // ==========================================

    app().registerHandler(
        "/api/admin/technicians/create",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const auto json = request->getJsonObject();
            if (!json || !json->isMember("name") || !json->isMember("phone") ||
                !json->isMember("distance") || !(*json)["distance"].isNumeric())
            {
                callback(errorResponse("Name, phone and distance are required.", k400BadRequest));
                return;
            }
            const std::string name = trim((*json)["name"].asString());
            const std::string phone = trim((*json)["phone"].asString());
            const double distance = (*json)["distance"].asDouble();
            if (name.empty() || name.size() > 100 || phone.empty() || phone.size() > 30 ||
                distance < 0 || distance > 100000)
            {
                callback(errorResponse("Enter valid technician details.", k400BadRequest));
                return;
            }
            withAdminSession(request, callback,
                [name, phone, distance](auto db, ResponseCallback callback)
                {
                    db->execSqlAsync(
                        "INSERT INTO technicians (name, phone, distance, rating, active_jobs) "
                        "VALUES ($1, $2, $3, 0, 0) "
                        "RETURNING technician_id, name, COALESCE(phone, '') AS phone, "
                        "COALESCE(distance, 0) AS distance, COALESCE(rating, 0) AS rating, "
                        "COALESCE(active_jobs, 0) AS active_jobs",
                        [callback](const orm::Result& result)
                        {
                            Json::Value body;
                            body["status"] = "success";
                            body["message"] = "Technician created successfully.";
                            body["technician"]["technician_id"] = result[0]["technician_id"].as<int>();
                            body["technician"]["name"] = result[0]["name"].as<std::string>();
                            body["technician"]["phone"] = result[0]["phone"].as<std::string>();
                            body["technician"]["distance"] = result[0]["distance"].as<double>();
                            body["technician"]["rating"] = result[0]["rating"].as<double>();
                            body["technician"]["active_jobs"] = result[0]["active_jobs"].as<int>();
                            callback(jsonResponse(body, k201Created));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Admin technician create failed: " << e.base().what();
                            callback(errorResponse("Could not create technician.", k500InternalServerError));
                        },
                        name, phone, distance);
                });
        },
        {Post});

    app().registerHandler(
        "/api/admin/technicians/update",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const auto json = request->getJsonObject();
            if (!json || !json->isMember("technician_id") || !json->isMember("name") ||
                !json->isMember("phone") || !json->isMember("distance") ||
                !(*json)["distance"].isNumeric())
            {
                callback(errorResponse("Technician ID, name, phone and distance are required.", k400BadRequest));
                return;
            }
            const int technicianId = (*json)["technician_id"].asInt();
            const std::string name = trim((*json)["name"].asString());
            const std::string phone = trim((*json)["phone"].asString());
            const double distance = (*json)["distance"].asDouble();
            if (technicianId <= 0 || name.empty() || name.size() > 100 ||
                phone.empty() || phone.size() > 30 || distance < 0 || distance > 100000)
            {
                callback(errorResponse("Enter valid technician details.", k400BadRequest));
                return;
            }
            withAdminSession(request, callback,
                [technicianId, name, phone, distance](auto db, ResponseCallback callback)
                {
                    db->execSqlAsync(
                        "UPDATE technicians SET name = $2, phone = $3, distance = $4 "
                        "WHERE technician_id = $1 "
                        "RETURNING technician_id, name, COALESCE(phone, '') AS phone, "
                        "COALESCE(distance, 0) AS distance, COALESCE(rating, 0) AS rating, "
                        "COALESCE(active_jobs, 0) AS active_jobs",
                        [callback](const orm::Result& result)
                        {
                            if (result.empty())
                            {
                                callback(errorResponse("Technician not found.", k404NotFound));
                                return;
                            }
                            Json::Value body;
                            body["status"] = "success";
                            body["message"] = "Technician updated successfully.";
                            body["technician"]["technician_id"] = result[0]["technician_id"].as<int>();
                            body["technician"]["name"] = result[0]["name"].as<std::string>();
                            body["technician"]["phone"] = result[0]["phone"].as<std::string>();
                            body["technician"]["distance"] = result[0]["distance"].as<double>();
                            body["technician"]["rating"] = result[0]["rating"].as<double>();
                            body["technician"]["active_jobs"] = result[0]["active_jobs"].as<int>();
                            callback(jsonResponse(body));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Admin technician update failed: " << e.base().what();
                            callback(errorResponse("Could not update technician.", k500InternalServerError));
                        },
                        technicianId, name, phone, distance);
                });
        },
        {Post});


    // ==========================================
    // ADMIN: SERVICE MANAGEMENT
    // ==========================================

    app().registerHandler(
        "/api/admin/services",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            withAdminSession(request, callback,
                [](auto db, ResponseCallback callback)
                {
                    db->execSqlAsync(
                        "SELECT s.service_id, s.service_name, s.base_price, "
                        "(SELECT COUNT(*) FROM bookings b WHERE b.service_id = s.service_id) AS booking_count "
                        "FROM services s ORDER BY s.service_name",
                        [callback](const orm::Result& result)
                        {
                            Json::Value body;
                            body["status"] = "success";
                            body["services"] = Json::Value(Json::arrayValue);
                            for (const auto& row : result)
                            {
                                Json::Value item;
                                item["service_id"] = row["service_id"].as<int>();
                                item["service_name"] = row["service_name"].as<std::string>();
                                item["base_price"] = row["base_price"].as<double>();
                                item["booking_count"] = row["booking_count"].as<int>();
                                body["services"].append(item);
                            }
                            callback(jsonResponse(body));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Admin service list failed: " << e.base().what();
                            callback(errorResponse("Could not load services.", k500InternalServerError));
                        });
                });
        },
        {Get});

    app().registerHandler(
        "/api/admin/services/create",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const auto json = request->getJsonObject();
            if (!json || !json->isMember("service_name") || !json->isMember("base_price") ||
                !(*json)["base_price"].isNumeric())
            {
                callback(errorResponse("Service name and base price are required.", k400BadRequest));
                return;
            }
            const std::string serviceName = trim((*json)["service_name"].asString());
            const double basePrice = (*json)["base_price"].asDouble();
            if (serviceName.empty() || serviceName.size() > 120 || basePrice < 0 || basePrice > 100000000)
            {
                callback(errorResponse("Enter a valid service name and non-negative price.", k400BadRequest));
                return;
            }
            withAdminSession(request, callback,
                [serviceName, basePrice](auto db, ResponseCallback callback)
                {
                    db->execSqlAsync(
                        "INSERT INTO services (service_name, base_price) VALUES ($1, $2) "
                        "RETURNING service_id, service_name, base_price",
                        [callback](const orm::Result& result)
                        {
                            Json::Value body;
                            body["status"] = "success";
                            body["message"] = "Service created successfully.";
                            body["service"]["service_id"] = result[0]["service_id"].as<int>();
                            body["service"]["service_name"] = result[0]["service_name"].as<std::string>();
                            body["service"]["base_price"] = result[0]["base_price"].as<double>();
                            callback(jsonResponse(body, k201Created));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Admin service create failed: " << e.base().what();
                            callback(errorResponse("Could not create service.", k500InternalServerError));
                        },
                        serviceName, basePrice);
                });
        },
        {Post});

    app().registerHandler(
        "/api/admin/services/update",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            const auto json = request->getJsonObject();
            if (!json || !json->isMember("service_id") || !json->isMember("service_name") ||
                !json->isMember("base_price") || !(*json)["base_price"].isNumeric())
            {
                callback(errorResponse("Service ID, name and base price are required.", k400BadRequest));
                return;
            }
            const int serviceId = (*json)["service_id"].asInt();
            const std::string serviceName = trim((*json)["service_name"].asString());
            const double basePrice = (*json)["base_price"].asDouble();
            if (serviceId <= 0 || serviceName.empty() || serviceName.size() > 120 ||
                basePrice < 0 || basePrice > 100000000)
            {
                callback(errorResponse("Enter a valid service name and non-negative price.", k400BadRequest));
                return;
            }
            withAdminSession(request, callback,
                [serviceId, serviceName, basePrice](auto db, ResponseCallback callback)
                {
                    db->execSqlAsync(
                        "UPDATE services SET service_name = $2, base_price = $3 "
                        "WHERE service_id = $1 RETURNING service_id, service_name, base_price",
                        [callback](const orm::Result& result)
                        {
                            if (result.empty())
                            {
                                callback(errorResponse("Service not found.", k404NotFound));
                                return;
                            }
                            Json::Value body;
                            body["status"] = "success";
                            body["message"] = "Service updated successfully.";
                            body["service"]["service_id"] = result[0]["service_id"].as<int>();
                            body["service"]["service_name"] = result[0]["service_name"].as<std::string>();
                            body["service"]["base_price"] = result[0]["base_price"].as<double>();
                            callback(jsonResponse(body));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Admin service update failed: " << e.base().what();
                            callback(errorResponse("Could not update service.", k500InternalServerError));
                        },
                        serviceId, serviceName, basePrice);
                });
        },
        {Post});


    // ==========================================
    // ADMIN: PAYMENT RECORDS AND CASH COLLECTION
    // ==========================================

    app().registerHandler(
        "/api/admin/payments",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            withAdminSession(request, callback,
                [](auto db, ResponseCallback callback)
                {
                    db->execSqlAsync(
                        "SELECT p.payment_id, p.booking_id, COALESCE(c.name, '') AS customer_name, "
                        "COALESCE(c.email, '') AS customer_email, COALESCE(c.phone, '') AS customer_phone, "
                        "COALESCE(p.amount, 0) AS amount, COALESCE(p.payment_method, '') AS payment_method, "
                        "COALESCE(p.payment_status, 'Pending') AS payment_status, "
                        "COALESCE(b.status, '') AS booking_status, "
                        "p.payment_date::text AS payment_date "
                        "FROM payments p "
                        "LEFT JOIN bookings b ON b.booking_id = p.booking_id "
                        "LEFT JOIN customers c ON c.customer_id = b.customer_id "
                        "ORDER BY p.payment_date DESC NULLS LAST, p.payment_id DESC",
                        [callback](const orm::Result& result)
                        {
                            Json::Value body;
                            body["status"] = "success";
                            body["payments"] = Json::Value(Json::arrayValue);
                            for (const auto& row : result)
                            {
                                Json::Value item;
                                item["payment_id"] = row["payment_id"].as<int>();
                                item["booking_id"] = row["booking_id"].as<int>();
                                item["customer_name"] = row["customer_name"].as<std::string>();
                                item["customer_email"] = row["customer_email"].as<std::string>();
                                item["customer_phone"] = row["customer_phone"].as<std::string>();
                                item["amount"] = row["amount"].as<double>();
                                item["payment_method"] = row["payment_method"].as<std::string>();
                                item["payment_status"] = row["payment_status"].as<std::string>();
                                item["booking_status"] = row["booking_status"].as<std::string>();
                                item["payment_date"] = row["payment_date"].isNull()
                                    ? "" : row["payment_date"].as<std::string>();
                                body["payments"].append(item);
                            }
                            callback(jsonResponse(body));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Admin payment list failed: " << e.base().what();
                            callback(errorResponse("Could not load payment records.", k500InternalServerError));
                        });
                });
        },
        {Get});


    LOG_INFO << "Fixora API started on the configured Drogon listener.";
    app().run();
    return 0;
}
