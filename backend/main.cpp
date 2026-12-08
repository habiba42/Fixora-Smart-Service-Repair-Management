#include <drogon/drogon.h>
#include <openssl/crypto.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/sha.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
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
        "/api/bookings",
        "/api/payments"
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
                "WHERE NOT EXISTS ("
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
                        "COALESCE(p.payment_status, 'Not paid') AS payment_status "
                        "FROM bookings b "
                        "JOIN services s ON s.service_id = b.service_id "
                        "JOIN technicians t ON t.technician_id = b.technician_id "
                        "LEFT JOIN LATERAL ("
                        " SELECT payment_status FROM payments "
                        " WHERE booking_id = b.booking_id "
                        " ORDER BY payment_date DESC LIMIT 1"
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

    // PAYMENT RECORDING - PENDING ONLY UNTIL A REAL PAYMENT GATEWAY IS VERIFIED
    app().registerHandler(
        "/api/payments",
        [](const HttpRequestPtr& request,
           std::function<void(const HttpResponsePtr&)>&& rawCallback)
        {
            ResponseCallback callback = std::move(rawCallback);
            auto json = request->getJsonObject();
            const std::string tokenHash = requestTokenHash(request);

            if (tokenHash.empty())
            {
                callback(errorResponse("Please log in before making a payment.",
                                       k401Unauthorized));
                return;
            }

            if (!json || !json->isMember("booking_id") ||
                !json->isMember("amount") || !json->isMember("payment_method") ||
                !(*json)["amount"].isNumeric())
            {
                callback(errorResponse("Booking ID, amount and payment method are required.",
                                       k400BadRequest));
                return;
            }

            const int bookingId = (*json)["booking_id"].asInt();
            const double amount = (*json)["amount"].asDouble();
            const std::string method = trim((*json)["payment_method"].asString());

            if (bookingId <= 0 || amount <= 0 || method.empty())
            {
                callback(errorResponse("Invalid payment information.",
                                       k400BadRequest));
                return;
            }

            auto db = app().getDbClient();
            db->execSqlAsync(
                "SELECT b.booking_id FROM bookings b "
                "JOIN customer_sessions cs ON cs.customer_id = b.customer_id "
                "WHERE b.booking_id = $1 AND cs.token_hash = $2 "
                "AND cs.expires_at > NOW() LIMIT 1",
                [db, callback, bookingId, amount, method](const orm::Result& owned)
                {
                    if (owned.empty())
                    {
                        callback(errorResponse("Booking not found for this customer.",
                                               k404NotFound));
                        return;
                    }

                    db->execSqlAsync(
                        "INSERT INTO payments "
                        "(booking_id, amount, payment_method, payment_status) "
                        "VALUES ($1, $2, $3, 'Pending') "
                        "RETURNING payment_id, payment_status",
                        [callback](const orm::Result& result)
                        {
                            Json::Value body;
                            body["status"] = "pending";
                            body["message"] =
                                "Payment record created. No gateway charge has been made.";
                            body["payment_id"] = result[0]["payment_id"].as<int>();
                            body["payment_status"] =
                                result[0]["payment_status"].as<std::string>();
                            callback(jsonResponse(body, k202Accepted));
                        },
                        [callback](const orm::DrogonDbException& e)
                        {
                            LOG_ERROR << "Payment record failed: " << e.base().what();
                            callback(errorResponse("Could not create payment record.",
                                                   k500InternalServerError));
                        },
                        bookingId,
                        amount,
                        method);
                },
                [callback](const orm::DrogonDbException& e)
                {
                    LOG_ERROR << "Payment ownership check failed: " << e.base().what();
                    callback(errorResponse("Could not verify the booking.",
                                           k500InternalServerError));
                },
                bookingId,
                tokenHash);
        },
        {Post});

    LOG_INFO << "Fixora API started on the configured Drogon listener.";
    app().run();
    return 0;
}
