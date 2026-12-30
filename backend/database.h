#ifndef DATABASE_H
#define DATABASE_H

// =====================================================================
// Harborview Hotel Management System - Simple C++ Header
// Defines simple classes: Room, Customer, Booking, Payment, Database
// Uses MySQL / MariaDB C API (works with XAMPP's MariaDB database)
// =====================================================================

#include <string>
#include <vector>
#include <mysql.h>

using namespace std;

// Default XAMPP MySQL / MariaDB connection settings
// Change DB_PASS if you set a password for root in XAMPP.
const string DB_HOST = "127.0.0.1";
const string DB_USER = "root";
const string DB_PASS = "";
const string DB_NAME = "hotel_management";
const unsigned int DB_PORT = 3306;

// Class 1: Represents one row in the rooms table
class Room {
public:
    int room_id;
    string room_number;
    string room_type;
    double price;
    string status;

    Room() {
        room_id = 0;
        price = 0.0;
        status = "Available";
    }
};

// Class 2: Represents one row in the customers table
class Customer {
public:
    int customer_id;
    string name;
    string phone;
    string email;

    Customer() {
        customer_id = 0;
    }
};

// Class 3: Represents one row in the bookings table (with names for display)
class Booking {
public:
    int booking_id;
    int customer_id;
    int room_id;
    string customer_name;
    string room_number;
    string check_in;
    string check_out;
    double total_amount;
    string status;

    Booking() {
        booking_id = 0;
        customer_id = 0;
        room_id = 0;
        total_amount = 0.0;
        status = "Active";
    }
};

// Class 4: Represents one bill / payment record
class Payment {
public:
    int payment_id;
    int booking_id;
    string customer_name;
    string room_number;
    string check_in;
    string check_out;
    double room_price;
    double amount;
    string payment_status;
    string booking_status;

    Payment() {
        payment_id = 0;
        booking_id = 0;
        room_price = 0.0;
        amount = 0.0;
        payment_status = "Pending";
    }
};

// Simple container for the 5 Dashboard numbers
class DashboardCounts {
public:
    int totalRooms;
    int availableRooms;
    int occupiedRooms;
    int totalCustomers;
    int totalBookings;

    DashboardCounts() {
        totalRooms = 0;
        availableRooms = 0;
        occupiedRooms = 0;
        totalCustomers = 0;
        totalBookings = 0;
    }
};

// Simple helper function to count nights between two YYYY-MM-DD dates
int calculateNights(string checkIn, string checkOut);

// Class 5: Handles MySQL / MariaDB connection and all SQL queries
class Database {
private:
    MYSQL* conn;  // Pointer to the active MySQL database connection

    // Helper functions used inside Database
    string cleanText(string text);
    int getCount(string sql);

public:
    Database();
    ~Database();

    // Connection management
    bool connect(string& errorMessage);
    void disconnect();

    // A. Dashboard
    DashboardCounts getDashboardCounts();

    // B. Room Management
    vector<Room> getRooms();
    bool addRoom(string number, string type, double price, string status, string& errorMessage);
    bool updateRoom(int roomId, string number, string type, double price, string status, string& errorMessage);
    bool deleteRoom(int roomId, string& errorMessage);
    bool changeRoomStatus(int roomId, string status, string& errorMessage);

    // C. Customer Management
    vector<Customer> getCustomers();
    bool addCustomer(string name, string phone, string email, string& errorMessage);
    bool updateCustomer(int customerId, string name, string phone, string email, string& errorMessage);
    bool deleteCustomer(int customerId, string& errorMessage);

    // D. Booking Management
    vector<Booking> getBookings();
    bool addBooking(int customerId, int roomId, string checkIn, string checkOut, double& totalOut, string& errorMessage);
    bool cancelBooking(int bookingId, string& errorMessage);

    // E. Billing and Checkout
    vector<Payment> getPayments();
    bool recordPayment(int paymentId, string& errorMessage);
    bool completeCheckout(int bookingId, string& errorMessage);
};

#endif
