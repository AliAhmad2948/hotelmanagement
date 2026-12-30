// =====================================================================
// Harborview Hotel Management System - Database Implementation
// Uses basic C++ and simple SQL queries (CREATE, SELECT, INSERT, UPDATE, DELETE)
// =====================================================================

#define _CRT_SECURE_NO_WARNINGS
#include "database.h"
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <sstream>

// Read an environment variable if set, otherwise use the default value
string getEnvOrDefault(const char* name, string fallback) {
    const char* value = getenv(name);
    if (value != nullptr && value[0] != '\0') {
        return string(value);
    }
    return fallback;
}

// Convert a text value like "true" or "1" to bool
bool isTrueText(string value) {
    return value == "1" || value == "true" || value == "TRUE" || value == "yes" || value == "YES";
}

// Convert a date string ("YYYY-MM-DD") into total days since 1970-01-01.
// Uses simple loops so the logic is easy to trace and explain.
int dateToDays(string date) {
    if (date.length() != 10 || date[4] != '-' || date[7] != '-') {
        return -1;
    }

    // Check that year, month, and day characters are digits
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (date[i] < '0' || date[i] > '9') return -1;
    }

    int year = stoi(date.substr(0, 4));
    int month = stoi(date.substr(5, 2));
    int day = stoi(date.substr(8, 2));

    if (year < 1970 || year > 2100 || month < 1 || month > 12) {
        return -1;
    }

    int daysInMonth[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    // Add days for all full years before this year
    int totalDays = 0;
    for (int y = 1970; y < year; y++) {
        bool leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
        if (leap) {
            totalDays += 366;
        } else {
            totalDays += 365;
        }
    }

    // Check leap year for February in the selected year
    bool thisYearLeap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (thisYearLeap) {
        daysInMonth[1] = 29;
    }

    if (day < 1 || day > daysInMonth[month - 1]) {
        return -1;
    }

    // Add days for full months before this month
    for (int m = 0; m < month - 1; m++) {
        totalDays += daysInMonth[m];
    }

    totalDays += day;
    return totalDays;
}

// Calculate number of nights between check-in and check-out
int calculateNights(string checkIn, string checkOut) {
    int startDay = dateToDays(checkIn);
    int endDay = dateToDays(checkOut);
    if (startDay < 0 || endDay < 0) {
        return -1;
    }
    return endDay - startDay;
}

// Helper to format a decimal number to 2 decimal places for SQL
string formatDouble(double value) {
    ostringstream out;
    out << fixed << setprecision(2) << value;
    return out.str();
}

// Safe helper to convert a nullable MySQL row column into a string
string safeStr(const char* value) {
    if (value == nullptr) return "";
    return string(value);
}

// Constructor initializes the connection pointer to null
Database::Database() {
    conn = nullptr;
}

// Destructor closes the connection automatically when object ends
Database::~Database() {
    disconnect();
}

// Connect to local XAMPP MariaDB (default) or cloud MySQL/TiDB via environment variables
bool Database::connect(string& errorMessage) {
    conn = mysql_init(nullptr);
    if (conn == nullptr) {
        errorMessage = "Could not initialize MySQL object.";
        return false;
    }

    // Use environment variables in Docker/cloud deployment; fall back to local XAMPP defaults
    string host = getEnvOrDefault("DB_HOST", DB_HOST);
    string user = getEnvOrDefault("DB_USER", DB_USER);
    string pass = getEnvOrDefault("DB_PASS", DB_PASS);
    string name = getEnvOrDefault("DB_NAME", DB_NAME);
    string portText = getEnvOrDefault("DB_PORT", to_string(DB_PORT));
    unsigned int port = DB_PORT;
    try {
        int parsedPort = stoi(portText);
        if (parsedPort > 0 && parsedPort <= 65535) {
            port = (unsigned int)parsedPort;
        }
    } catch (...) {
        port = DB_PORT;
    }

    // Enable strict TLS certificate verification when DB_SSL=true or DB_SSL_CA is provided
    string sslCa = getEnvOrDefault("DB_SSL_CA", "");
    string sslFlagText = getEnvOrDefault("DB_SSL", "");
    bool useSsl = !sslCa.empty() || isTrueText(sslFlagText);
    unsigned long clientFlags = 0;

    if (useSsl) {
        if (sslCa.empty()) {
            sslCa = "/etc/ssl/certs/ca-certificates.crt";
        }
        mysql_ssl_set(conn, nullptr, nullptr, sslCa.c_str(), nullptr, nullptr);
#ifdef MARIADB_BASE_VERSION
        my_bool verifyCert = 1;
        mysql_options(conn, MYSQL_OPT_SSL_VERIFY_SERVER_CERT, &verifyCert);
#else
        unsigned int verifyCert = 1;
        mysql_options(conn, MYSQL_OPT_SSL_VERIFY_SERVER_CERT, &verifyCert);
#endif
        clientFlags |= CLIENT_SSL;
    }

    if (mysql_real_connect(conn, host.c_str(), user.c_str(),
                           pass.c_str(), name.c_str(), port, nullptr, clientFlags) == nullptr) {
        errorMessage = string("Database connection failed: ") + mysql_error(conn);
        mysql_close(conn);
        conn = nullptr;
        return false;
    }

    return true;
}

// Close database connection cleanly
void Database::disconnect() {
    if (conn != nullptr) {
        mysql_close(conn);
        conn = nullptr;
    }
}

// Escape special characters (like single quotes) before putting text in SQL
string Database::cleanText(string text) {
    string result;
    if (conn == nullptr) return text;

    // Worst case: every character is escaped (2x length + 1 null byte)
    char* buffer = new char[text.length() * 2 + 1];
    mysql_real_escape_string(conn, buffer, text.c_str(), (unsigned long)text.length());
    result = buffer;
    delete[] buffer;
    return result;
}

// Run a simple SELECT COUNT(*) query and return the integer count
int Database::getCount(string sql) {
    if (mysql_query(conn, sql.c_str()) != 0) {
        return 0;
    }

    MYSQL_RES* result = mysql_store_result(conn);
    if (result == nullptr) {
        return 0;
    }

    int count = 0;
    MYSQL_ROW row = mysql_fetch_row(result);
    if (row != nullptr && row[0] != nullptr) {
        count = stoi(row[0]);
    }

    mysql_free_result(result);
    return count;
}

// =====================================================================
// A. Dashboard
// =====================================================================

DashboardCounts Database::getDashboardCounts() {
    DashboardCounts counts;
    counts.totalRooms     = getCount("SELECT COUNT(*) FROM rooms;");
    counts.availableRooms = getCount("SELECT COUNT(*) FROM rooms WHERE status = 'Available';");
    counts.occupiedRooms  = getCount("SELECT COUNT(*) FROM rooms WHERE status = 'Occupied';");
    counts.totalCustomers = getCount("SELECT COUNT(*) FROM customers;");
    counts.totalBookings  = getCount("SELECT COUNT(*) FROM bookings;");
    return counts;
}

// =====================================================================
// B. Room Management
// =====================================================================

vector<Room> Database::getRooms() {
    vector<Room> list;
    string sql = "SELECT room_id, room_number, room_type, price, status FROM rooms ORDER BY room_number ASC;";

    if (mysql_query(conn, sql.c_str()) != 0) {
        return list;
    }

    MYSQL_RES* result = mysql_store_result(conn);
    if (result == nullptr) {
        return list;
    }

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result)) != nullptr) {
        Room r;
        r.room_id     = stoi(safeStr(row[0]));
        r.room_number = safeStr(row[1]);
        r.room_type   = safeStr(row[2]);
        r.price       = stod(safeStr(row[3]));
        r.status      = safeStr(row[4]);
        list.push_back(r);
    }

    mysql_free_result(result);
    return list;
}

bool Database::addRoom(string number, string type, double price, string status, string& errorMessage) {
    if (number.empty() || type.empty() || price <= 0) {
        errorMessage = "Please enter valid room number, room type, and positive price.";
        return false;
    }
    if (status != "Available" && status != "Occupied") {
        status = "Available";
    }

    string sql = "INSERT INTO rooms (room_number, room_type, price, status) VALUES ('"
               + cleanText(number) + "', '"
               + cleanText(type) + "', "
               + formatDouble(price) + ", '"
               + cleanText(status) + "');";

    if (mysql_query(conn, sql.c_str()) != 0) {
        errorMessage = "Could not add room (room number may already exist): " + string(mysql_error(conn));
        return false;
    }
    return true;
}

bool Database::updateRoom(int roomId, string number, string type, double price, string status, string& errorMessage) {
    if (roomId <= 0 || number.empty() || type.empty() || price <= 0) {
        errorMessage = "Please provide valid room details.";
        return false;
    }
    if (status != "Available" && status != "Occupied") {
        status = "Available";
    }

    string sql = "UPDATE rooms SET room_number = '" + cleanText(number)
               + "', room_type = '" + cleanText(type)
               + "', price = " + formatDouble(price)
               + ", status = '" + cleanText(status)
               + "' WHERE room_id = " + to_string(roomId) + ";";

    if (mysql_query(conn, sql.c_str()) != 0) {
        errorMessage = "Could not update room: " + string(mysql_error(conn));
        return false;
    }
    return true;
}

bool Database::deleteRoom(int roomId, string& errorMessage) {
    if (roomId <= 0) {
        errorMessage = "Invalid room ID.";
        return false;
    }

    string sql = "DELETE FROM rooms WHERE room_id = " + to_string(roomId) + ";";
    if (mysql_query(conn, sql.c_str()) != 0) {
        errorMessage = "Cannot delete this room because it is linked to an existing booking.";
        return false;
    }
    return true;
}

bool Database::changeRoomStatus(int roomId, string status, string& errorMessage) {
    if (roomId <= 0 || (status != "Available" && status != "Occupied")) {
        errorMessage = "Status must be Available or Occupied.";
        return false;
    }

    string sql = "UPDATE rooms SET status = '" + cleanText(status)
               + "' WHERE room_id = " + to_string(roomId) + ";";

    if (mysql_query(conn, sql.c_str()) != 0) {
        errorMessage = "Could not change room status: " + string(mysql_error(conn));
        return false;
    }
    return true;
}

// =====================================================================
// C. Customer Management
// =====================================================================

vector<Customer> Database::getCustomers() {
    vector<Customer> list;
    string sql = "SELECT customer_id, name, phone, email FROM customers ORDER BY customer_id DESC;";

    if (mysql_query(conn, sql.c_str()) != 0) {
        return list;
    }

    MYSQL_RES* result = mysql_store_result(conn);
    if (result == nullptr) {
        return list;
    }

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result)) != nullptr) {
        Customer c;
        c.customer_id = stoi(safeStr(row[0]));
        c.name        = safeStr(row[1]);
        c.phone       = safeStr(row[2]);
        c.email       = safeStr(row[3]);
        list.push_back(c);
    }

    mysql_free_result(result);
    return list;
}

bool Database::addCustomer(string name, string phone, string email, string& errorMessage) {
    if (name.empty() || phone.empty() || email.empty()) {
        errorMessage = "Name, phone, and email are required.";
        return false;
    }

    string sql = "INSERT INTO customers (name, phone, email) VALUES ('"
               + cleanText(name) + "', '"
               + cleanText(phone) + "', '"
               + cleanText(email) + "');";

    if (mysql_query(conn, sql.c_str()) != 0) {
        errorMessage = "Could not add customer: " + string(mysql_error(conn));
        return false;
    }
    return true;
}

bool Database::updateCustomer(int customerId, string name, string phone, string email, string& errorMessage) {
    if (customerId <= 0 || name.empty() || phone.empty() || email.empty()) {
        errorMessage = "Please fill in all customer fields.";
        return false;
    }

    string sql = "UPDATE customers SET name = '" + cleanText(name)
               + "', phone = '" + cleanText(phone)
               + "', email = '" + cleanText(email)
               + "' WHERE customer_id = " + to_string(customerId) + ";";

    if (mysql_query(conn, sql.c_str()) != 0) {
        errorMessage = "Could not update customer: " + string(mysql_error(conn));
        return false;
    }
    return true;
}

bool Database::deleteCustomer(int customerId, string& errorMessage) {
    if (customerId <= 0) {
        errorMessage = "Invalid customer ID.";
        return false;
    }

    string sql = "DELETE FROM customers WHERE customer_id = " + to_string(customerId) + ";";
    if (mysql_query(conn, sql.c_str()) != 0) {
        errorMessage = "Cannot delete this customer because they have existing bookings.";
        return false;
    }
    return true;
}

// =====================================================================
// D. Booking Management
// =====================================================================

vector<Booking> Database::getBookings() {
    vector<Booking> list;

    // Simple JOIN to display customer name and room number next to each booking
    string sql = "SELECT b.booking_id, b.customer_id, b.room_id, c.name, r.room_number, "
                 "b.check_in, b.check_out, b.total_amount, b.status "
                 "FROM bookings b "
                 "JOIN customers c ON b.customer_id = c.customer_id "
                 "JOIN rooms r ON b.room_id = r.room_id "
                 "ORDER BY b.booking_id DESC;";

    if (mysql_query(conn, sql.c_str()) != 0) {
        return list;
    }

    MYSQL_RES* result = mysql_store_result(conn);
    if (result == nullptr) {
        return list;
    }

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result)) != nullptr) {
        Booking b;
        b.booking_id    = stoi(safeStr(row[0]));
        b.customer_id   = stoi(safeStr(row[1]));
        b.room_id       = stoi(safeStr(row[2]));
        b.customer_name = safeStr(row[3]);
        b.room_number   = safeStr(row[4]);
        b.check_in      = safeStr(row[5]);
        b.check_out     = safeStr(row[6]);
        b.total_amount  = stod(safeStr(row[7]));
        b.status        = safeStr(row[8]);
        list.push_back(b);
    }

    mysql_free_result(result);
    return list;
}

bool Database::addBooking(int customerId, int roomId, string checkIn, string checkOut,
                          double& totalOut, string& errorMessage) {
    if (customerId <= 0 || roomId <= 0) {
        errorMessage = "Please select a valid customer and room.";
        return false;
    }

    int nights = calculateNights(checkIn, checkOut);
    if (nights <= 0) {
        errorMessage = "Check-out date must be after check-in date.";
        return false;
    }

    // Step 1: Check that the room exists and is Available
    string roomSql = "SELECT price, status FROM rooms WHERE room_id = " + to_string(roomId) + ";";
    if (mysql_query(conn, roomSql.c_str()) != 0) {
        errorMessage = "Could not check room: " + string(mysql_error(conn));
        return false;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (res == nullptr) {
        errorMessage = "Failed reading room details.";
        return false;
    }

    MYSQL_ROW row = mysql_fetch_row(res);
    if (row == nullptr) {
        mysql_free_result(res);
        errorMessage = "Selected room does not exist.";
        return false;
    }

    double price = stod(safeStr(row[0]));
    string roomStatus = safeStr(row[1]);
    mysql_free_result(res);

    // Simple rule: prevent booking an already occupied room
    if (roomStatus != "Available") {
        errorMessage = "This room is already Occupied. Please pick an Available room.";
        return false;
    }

    // Step 2: Check that the customer exists
    int custExists = getCount("SELECT COUNT(*) FROM customers WHERE customer_id = " + to_string(customerId) + ";");
    if (custExists == 0) {
        errorMessage = "Selected customer does not exist.";
        return false;
    }

    // Step 3: Calculate total price = room price * number of nights
    totalOut = price * nights;

    // Step 4: Insert the new booking
    string insertBooking = "INSERT INTO bookings (customer_id, room_id, check_in, check_out, total_amount, status) VALUES ("
                         + to_string(customerId) + ", "
                         + to_string(roomId) + ", '"
                         + cleanText(checkIn) + "', '"
                         + cleanText(checkOut) + "', "
                         + formatDouble(totalOut) + ", 'Active');";

    if (mysql_query(conn, insertBooking.c_str()) != 0) {
        errorMessage = "Could not create booking: " + string(mysql_error(conn));
        return false;
    }

    unsigned long long newBookingId = mysql_insert_id(conn);

    // Step 5: Create a matching Pending payment (bill) record
    string insertPayment = "INSERT INTO payments (booking_id, amount, payment_status) VALUES ("
                         + to_string(newBookingId) + ", "
                         + formatDouble(totalOut) + ", 'Pending');";

    if (mysql_query(conn, insertPayment.c_str()) != 0) {
        errorMessage = "Booking saved, but could not create bill record: " + string(mysql_error(conn));
        return false;
    }

    // Step 6: Mark the room as Occupied
    string updateRoomSql = "UPDATE rooms SET status = 'Occupied' WHERE room_id = " + to_string(roomId) + ";";
    if (mysql_query(conn, updateRoomSql.c_str()) != 0) {
        errorMessage = "Booking saved, but could not update room status: " + string(mysql_error(conn));
        return false;
    }

    return true;
}

bool Database::cancelBooking(int bookingId, string& errorMessage) {
    if (bookingId <= 0) {
        errorMessage = "Invalid booking ID.";
        return false;
    }

    // Find the room ID and status of this booking
    string findSql = "SELECT room_id, status FROM bookings WHERE booking_id = " + to_string(bookingId) + ";";
    if (mysql_query(conn, findSql.c_str()) != 0) {
        errorMessage = "Could not find booking: " + string(mysql_error(conn));
        return false;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    MYSQL_ROW row = (res != nullptr) ? mysql_fetch_row(res) : nullptr;
    if (row == nullptr) {
        if (res != nullptr) mysql_free_result(res);
        errorMessage = "Booking not found.";
        return false;
    }

    int roomId = stoi(safeStr(row[0]));
    string status = safeStr(row[1]);
    mysql_free_result(res);

    if (status != "Active") {
        errorMessage = "Only Active bookings can be cancelled.";
        return false;
    }

    // Update booking status to Cancelled and free the room
    string cancelSql = "UPDATE bookings SET status = 'Cancelled' WHERE booking_id = " + to_string(bookingId) + ";";
    if (mysql_query(conn, cancelSql.c_str()) != 0) {
        errorMessage = "Could not cancel booking: " + string(mysql_error(conn));
        return false;
    }

    string freeRoomSql = "UPDATE rooms SET status = 'Available' WHERE room_id = " + to_string(roomId) + ";";
    mysql_query(conn, freeRoomSql.c_str());

    return true;
}

// =====================================================================
// E. Billing and Checkout
// =====================================================================

vector<Payment> Database::getPayments() {
    vector<Payment> list;

    // Simple JOINs to display bill details cleanly
    string sql = "SELECT p.payment_id, p.booking_id, c.name, r.room_number, "
                 "b.check_in, b.check_out, r.price, p.amount, p.payment_status, b.status "
                 "FROM payments p "
                 "JOIN bookings b ON p.booking_id = b.booking_id "
                 "JOIN customers c ON b.customer_id = c.customer_id "
                 "JOIN rooms r ON b.room_id = r.room_id "
                 "ORDER BY p.payment_id DESC;";

    if (mysql_query(conn, sql.c_str()) != 0) {
        return list;
    }

    MYSQL_RES* result = mysql_store_result(conn);
    if (result == nullptr) {
        return list;
    }

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result)) != nullptr) {
        Payment p;
        p.payment_id     = stoi(safeStr(row[0]));
        p.booking_id     = stoi(safeStr(row[1]));
        p.customer_name  = safeStr(row[2]);
        p.room_number    = safeStr(row[3]);
        p.check_in       = safeStr(row[4]);
        p.check_out      = safeStr(row[5]);
        p.room_price     = stod(safeStr(row[6]));
        p.amount         = stod(safeStr(row[7]));
        p.payment_status = safeStr(row[8]);
        p.booking_status = safeStr(row[9]);
        list.push_back(p);
    }

    mysql_free_result(result);
    return list;
}

bool Database::recordPayment(int paymentId, string& errorMessage) {
    if (paymentId <= 0) {
        errorMessage = "Invalid payment ID.";
        return false;
    }

    string sql = "UPDATE payments SET payment_status = 'Paid' WHERE payment_id = " + to_string(paymentId) + ";";
    if (mysql_query(conn, sql.c_str()) != 0) {
        errorMessage = "Could not record payment: " + string(mysql_error(conn));
        return false;
    }
    return true;
}

bool Database::completeCheckout(int bookingId, string& errorMessage) {
    if (bookingId <= 0) {
        errorMessage = "Invalid booking ID.";
        return false;
    }

    string findSql = "SELECT room_id, status FROM bookings WHERE booking_id = " + to_string(bookingId) + ";";
    if (mysql_query(conn, findSql.c_str()) != 0) {
        errorMessage = "Could not load booking: " + string(mysql_error(conn));
        return false;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    MYSQL_ROW row = (res != nullptr) ? mysql_fetch_row(res) : nullptr;
    if (row == nullptr) {
        if (res != nullptr) mysql_free_result(res);
        errorMessage = "Booking not found.";
        return false;
    }

    int roomId = stoi(safeStr(row[0]));
    string status = safeStr(row[1]);
    mysql_free_result(res);

    if (status != "Active") {
        errorMessage = "Only Active bookings can be checked out.";
        return false;
    }

    // Mark booking as Completed and free the room back to Available
    string bookingSql = "UPDATE bookings SET status = 'Completed' WHERE booking_id = " + to_string(bookingId) + ";";
    if (mysql_query(conn, bookingSql.c_str()) != 0) {
        errorMessage = "Could not complete checkout: " + string(mysql_error(conn));
        return false;
    }

    string roomSql = "UPDATE rooms SET status = 'Available' WHERE room_id = " + to_string(roomId) + ";";
    if (mysql_query(conn, roomSql.c_str()) != 0) {
        errorMessage = "Checkout saved, but could not update room status: " + string(mysql_error(conn));
        return false;
    }

    return true;
}
