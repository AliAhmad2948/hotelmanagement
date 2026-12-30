// =====================================================================
// Harborview Hotel Management System - Simple C++ CGI Backend
//
// How this works with XAMPP Apache CGI:
//   1. Put compiled hotel.cgi in C:\xampp\cgi-bin\
//   2. JavaScript calls: /cgi-bin/hotel.cgi?action=get_rooms
//      (or sends POST form data like: action=add_room&room_number=105&...)
//   3. Apache runs this C++ program and sends our cout output back to Chrome.
//
// Notice: No custom HTTP server, no threads, no mutexes, no JSON parser!
// =====================================================================

#define _CRT_SECURE_NO_WARNINGS
#include "database.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

// Convert URL-encoded text (e.g., "Ali+Ahmed" or "a%40b.com") back to normal text
string urlDecode(string text) {
    string result;
    for (size_t i = 0; i < text.length(); i++) {
        if (text[i] == '+') {
            result += ' ';
        } else if (text[i] == '%' && i + 2 < text.length()) {
            string hex = text.substr(i + 1, 2);
            char letter = (char)strtol(hex.c_str(), nullptr, 16);
            result += letter;
            i += 2;
        } else {
            result += text[i];
        }
    }
    return result;
}

// Find one parameter value inside "key1=val1&key2=val2"
string getParam(string data, string key) {
    string search = key + "=";
    size_t start = 0;

    while (start < data.length()) {
        size_t amp = data.find('&', start);
        if (amp == string::npos) {
            amp = data.length();
        }

        string pair = data.substr(start, amp - start);
        if (pair.substr(0, search.length()) == search) {
            return urlDecode(pair.substr(search.length()));
        }

        start = amp + 1;
    }
    return "";
}

// Safely convert string to int / double
int toInt(string text) {
    try { return stoi(text); } catch (...) { return 0; }
}

double toDouble(string text) {
    try { return stod(text); } catch (...) { return 0.0; }
}

// Format money nicely as 120.50
string moneyText(double value) {
    ostringstream out;
    out << fixed << setprecision(2) << value;
    return out.str();
}

// Escape quotes/backslashes so printed JSON text stays valid
string escapeJson(string text) {
    string out;
    for (size_t i = 0; i < text.length(); i++) {
        char c = text[i];
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else out += c;
    }
    return out;
}

// Helper functions to print simple success or error JSON
void printMessage(bool ok, string message) {
    cout << "{\"success\":" << (ok ? "true" : "false")
         << ",\"message\":\"" << escapeJson(message) << "\"}";
}

// Read request parameters from GET (QUERY_STRING) or POST (cin)
string readRequestData() {
    const char* methodEnv = getenv("REQUEST_METHOD");
    string method = (methodEnv != nullptr) ? methodEnv : "GET";

    if (method == "POST") {
        const char* lenEnv = getenv("CONTENT_LENGTH");
        int length = (lenEnv != nullptr) ? toInt(lenEnv) : 0;
        if (length > 0 && length < 100000) {
            string body(length, '\0');
            cin.read(&body[0], length);
            return body;
        }
        return "";
    }

    const char* queryEnv = getenv("QUERY_STRING");
    if (queryEnv != nullptr) {
        return string(queryEnv);
    }
    return "";
}

int main() {
    // Check if running from Apache CGI or double-clicked in terminal
    if (getenv("REQUEST_METHOD") == nullptr) {
        cout << "Harborview Hotel Management System - C++ CGI Backend\n";
        cout << "This program runs through XAMPP Apache CGI (/cgi-bin/hotel.cgi).\n";
        return 0;
    }

    // Required CGI HTTP header before printing JSON output
    cout << "Content-Type: application/json; charset=UTF-8\r\n";
    cout << "Cache-Control: no-store\r\n\r\n";

    string data = readRequestData();
    string action = getParam(data, "action");

    // Connect to XAMPP MySQL / MariaDB
    Database db;
    string errorMessage;
    if (!db.connect(errorMessage)) {
        printMessage(false, errorMessage);
        return 0;
    }

    // ---------------- A. DASHBOARD ----------------
    if (action == "dashboard") {
        DashboardCounts c = db.getDashboardCounts();
        cout << "{"
             << "\"totalRooms\":" << c.totalRooms << ","
             << "\"availableRooms\":" << c.availableRooms << ","
             << "\"occupiedRooms\":" << c.occupiedRooms << ","
             << "\"totalCustomers\":" << c.totalCustomers << ","
             << "\"totalBookings\":" << c.totalBookings
             << "}";
    }
    // ---------------- B. ROOMS ----------------
    else if (action == "get_rooms") {
        vector<Room> rooms = db.getRooms();
        cout << "[";
        for (size_t i = 0; i < rooms.size(); i++) {
            if (i > 0) cout << ",";
            cout << "{"
                 << "\"room_id\":" << rooms[i].room_id << ","
                 << "\"room_number\":\"" << escapeJson(rooms[i].room_number) << "\","
                 << "\"room_type\":\"" << escapeJson(rooms[i].room_type) << "\","
                 << "\"price\":" << moneyText(rooms[i].price) << ","
                 << "\"status\":\"" << escapeJson(rooms[i].status) << "\""
                 << "}";
        }
        cout << "]";
    }
    else if (action == "add_room") {
        bool ok = db.addRoom(
            getParam(data, "room_number"),
            getParam(data, "room_type"),
            toDouble(getParam(data, "price")),
            getParam(data, "status"),
            errorMessage
        );
        printMessage(ok, ok ? "Room added successfully." : errorMessage);
    }
    else if (action == "update_room") {
        bool ok = db.updateRoom(
            toInt(getParam(data, "room_id")),
            getParam(data, "room_number"),
            getParam(data, "room_type"),
            toDouble(getParam(data, "price")),
            getParam(data, "status"),
            errorMessage
        );
        printMessage(ok, ok ? "Room updated successfully." : errorMessage);
    }
    else if (action == "delete_room") {
        bool ok = db.deleteRoom(toInt(getParam(data, "room_id")), errorMessage);
        printMessage(ok, ok ? "Room deleted successfully." : errorMessage);
    }
    else if (action == "change_room_status") {
        bool ok = db.changeRoomStatus(
            toInt(getParam(data, "room_id")),
            getParam(data, "status"),
            errorMessage
        );
        printMessage(ok, ok ? "Room status updated." : errorMessage);
    }
    // ---------------- C. CUSTOMERS ----------------
    else if (action == "get_customers") {
        vector<Customer> customers = db.getCustomers();
        cout << "[";
        for (size_t i = 0; i < customers.size(); i++) {
            if (i > 0) cout << ",";
            cout << "{"
                 << "\"customer_id\":" << customers[i].customer_id << ","
                 << "\"name\":\"" << escapeJson(customers[i].name) << "\","
                 << "\"phone\":\"" << escapeJson(customers[i].phone) << "\","
                 << "\"email\":\"" << escapeJson(customers[i].email) << "\""
                 << "}";
        }
        cout << "]";
    }
    else if (action == "add_customer") {
        bool ok = db.addCustomer(
            getParam(data, "name"),
            getParam(data, "phone"),
            getParam(data, "email"),
            errorMessage
        );
        printMessage(ok, ok ? "Customer added successfully." : errorMessage);
    }
    else if (action == "update_customer") {
        bool ok = db.updateCustomer(
            toInt(getParam(data, "customer_id")),
            getParam(data, "name"),
            getParam(data, "phone"),
            getParam(data, "email"),
            errorMessage
        );
        printMessage(ok, ok ? "Customer updated successfully." : errorMessage);
    }
    else if (action == "delete_customer") {
        bool ok = db.deleteCustomer(toInt(getParam(data, "customer_id")), errorMessage);
        printMessage(ok, ok ? "Customer deleted successfully." : errorMessage);
    }
    // ---------------- D. BOOKINGS ----------------
    else if (action == "get_bookings") {
        vector<Booking> bookings = db.getBookings();
        cout << "[";
        for (size_t i = 0; i < bookings.size(); i++) {
            if (i > 0) cout << ",";
            cout << "{"
                 << "\"booking_id\":" << bookings[i].booking_id << ","
                 << "\"customer_id\":" << bookings[i].customer_id << ","
                 << "\"room_id\":" << bookings[i].room_id << ","
                 << "\"customer_name\":\"" << escapeJson(bookings[i].customer_name) << "\","
                 << "\"room_number\":\"" << escapeJson(bookings[i].room_number) << "\","
                 << "\"check_in\":\"" << escapeJson(bookings[i].check_in) << "\","
                 << "\"check_out\":\"" << escapeJson(bookings[i].check_out) << "\","
                 << "\"total_amount\":" << moneyText(bookings[i].total_amount) << ","
                 << "\"status\":\"" << escapeJson(bookings[i].status) << "\""
                 << "}";
        }
        cout << "]";
    }
    else if (action == "add_booking") {
        double total = 0.0;
        bool ok = db.addBooking(
            toInt(getParam(data, "customer_id")),
            toInt(getParam(data, "room_id")),
            getParam(data, "check_in"),
            getParam(data, "check_out"),
            total,
            errorMessage
        );
        if (ok) {
            cout << "{\"success\":true,\"total_amount\":" << moneyText(total)
                 << ",\"message\":\"Booking confirmed! Total bill: $" << moneyText(total) << "\"}";
        } else {
            printMessage(false, errorMessage);
        }
    }
    else if (action == "cancel_booking") {
        bool ok = db.cancelBooking(toInt(getParam(data, "booking_id")), errorMessage);
        printMessage(ok, ok ? "Booking cancelled and room is now Available." : errorMessage);
    }
    // ---------------- E. BILLING AND CHECKOUT ----------------
    else if (action == "get_bills") {
        vector<Payment> bills = db.getPayments();
        cout << "[";
        for (size_t i = 0; i < bills.size(); i++) {
            int nights = calculateNights(bills[i].check_in, bills[i].check_out);
            if (nights < 0) nights = 0;
            if (i > 0) cout << ",";
            cout << "{"
                 << "\"payment_id\":" << bills[i].payment_id << ","
                 << "\"booking_id\":" << bills[i].booking_id << ","
                 << "\"customer_name\":\"" << escapeJson(bills[i].customer_name) << "\","
                 << "\"room_number\":\"" << escapeJson(bills[i].room_number) << "\","
                 << "\"check_in\":\"" << escapeJson(bills[i].check_in) << "\","
                 << "\"check_out\":\"" << escapeJson(bills[i].check_out) << "\","
                 << "\"nights\":" << nights << ","
                 << "\"room_price\":" << moneyText(bills[i].room_price) << ","
                 << "\"amount\":" << moneyText(bills[i].amount) << ","
                 << "\"payment_status\":\"" << escapeJson(bills[i].payment_status) << "\","
                 << "\"booking_status\":\"" << escapeJson(bills[i].booking_status) << "\""
                 << "}";
        }
        cout << "]";
    }
    else if (action == "record_payment") {
        bool ok = db.recordPayment(toInt(getParam(data, "payment_id")), errorMessage);
        printMessage(ok, ok ? "Payment recorded as Paid." : errorMessage);
    }
    else if (action == "checkout") {
        bool ok = db.completeCheckout(toInt(getParam(data, "booking_id")), errorMessage);
        printMessage(ok, ok ? "Checkout completed. Room is now Available." : errorMessage);
    }
    else {
        printMessage(false, "Unknown action.");
    }

    db.disconnect();
    return 0;
}
