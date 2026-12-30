-- =====================================================================
-- Harborview Hotel Management System
-- Sample Data for MySQL / MariaDB (Import AFTER schema.sql)
-- =====================================================================

USE hotel_management;

-- Sample Rooms (6 rooms: 4 Available, 2 Occupied)
INSERT INTO rooms (room_number, room_type, price, status) VALUES
('101', 'Single', 60.00,  'Available'),
('102', 'Single', 65.00,  'Occupied'),
('201', 'Double', 95.00,  'Available'),
('202', 'Double', 100.00, 'Occupied'),
('301', 'Deluxe', 150.00, 'Available'),
('401', 'Suite',  240.00, 'Available');

-- Sample Customers (4 customers)
INSERT INTO customers (name, phone, email) VALUES
('Ali Ahmed',  '0300-1234567', 'ali.ahmed@example.com'),
('Sara Khan',  '0321-7654321', 'sara.khan@example.com'),
('Usman Raza', '0333-4567890', 'usman.raza@example.com'),
('Hina Malik', '0345-9876543', 'hina.malik@example.com');

-- Sample Bookings (2 Active bookings matching Occupied rooms 102 and 202)
INSERT INTO bookings (customer_id, room_id, check_in, check_out, total_amount, status) VALUES
(1, 2, '2026-12-30', '2027-01-02', 195.00, 'Active'),
(2, 4, '2026-12-31', '2027-01-02', 200.00, 'Active');

-- Sample Payments (1 Paid, 1 Pending)
INSERT INTO payments (booking_id, amount, payment_status) VALUES
(1, 195.00, 'Paid'),
(2, 200.00, 'Pending');
