// =====================================================================
// Harborview Hotel Management System - Simple JavaScript Frontend
// Calls our compiled C++ CGI backend at /cgi-bin/hotel.cgi
// =====================================================================

// Path to the compiled C++ CGI executable inside XAMPP Apache
const API_URL = "/cgi-bin/hotel.cgi";

// Keep track of which tab is open and cache lists for editing
let currentSection = "dashboard";
let roomsList = [];
let customersList = [];

// Titles shown in the top header bar
const TITLES = {
  dashboard: ["Dashboard", "Simple overview of rooms, customers, and bookings"],
  rooms:     ["Room Management", "Add, edit, delete, and update room status"],
  customers: ["Customer Management", "Add, view, update, and delete hotel customers"],
  bookings:  ["Booking Management", "Reserve available rooms and view or cancel bookings"],
  billing:   ["Billing & Checkout", "Calculate bills, record payments, and complete checkout"]
};

// Escape HTML characters before inserting user text into tables
function escapeHtml(text) {
  return String(text || "")
    .replaceAll("&", "&amp;")
    .replaceAll("<", "&lt;")
    .replaceAll(">", "&gt;")
    .replaceAll('"', "&quot;")
    .replaceAll("'", "&#39;");
}

// Show a green success message or red error message at the top
function showMessage(text, isError) {
  const box = document.getElementById("messageBox");
  box.textContent = text;
  box.className = isError ? "message-box error" : "message-box success";
  box.hidden = false;

  setTimeout(function () {
    box.hidden = true;
  }, 4500);
}

// Format a number as currency (example: $120.00)
function formatMoney(value) {
  return "$" + Number(value || 0).toFixed(2);
}

// Return badge CSS class for a status word
function badgeClass(status) {
  return "badge badge-" + String(status || "").toLowerCase();
}

// Send a GET request to the C++ CGI backend
async function apiGet(action) {
  const response = await fetch(API_URL + "?action=" + encodeURIComponent(action));
  if (!response.ok) {
    throw new Error("Could not reach C++ CGI backend (" + response.status + "). Check XAMPP Apache.");
  }
  return await response.json();
}

// Send a POST form request to the C++ CGI backend
async function apiPost(action, fields) {
  const params = new URLSearchParams();
  params.append("action", action);
  for (const key in fields) {
    params.append(key, fields[key]);
  }

  const response = await fetch(API_URL, {
    method: "POST",
    headers: { "Content-Type": "application/x-www-form-urlencoded" },
    body: params.toString()
  });

  if (!response.ok) {
    throw new Error("Could not reach C++ CGI backend (" + response.status + "). Check XAMPP Apache.");
  }
  return await response.json();
}

// Switch between the 5 sections
function showSection(name, buttonEl) {
  currentSection = name;

  const sections = document.querySelectorAll(".section");
  for (let i = 0; i < sections.length; i++) {
    sections[i].classList.remove("active");
  }
  document.getElementById("section-" + name).classList.add("active");

  const buttons = document.querySelectorAll(".menu-btn");
  for (let i = 0; i < buttons.length; i++) {
    buttons[i].classList.remove("active");
  }
  if (buttonEl) {
    buttonEl.classList.add("active");
  }

  document.getElementById("pageTitle").textContent = TITLES[name][0];
  document.getElementById("pageSubtitle").textContent = TITLES[name][1];

  refreshCurrentSection();
}

// Helper for quick-action buttons on Dashboard
function goTo(name) {
  const buttons = document.querySelectorAll(".menu-btn");
  const index = ["dashboard", "rooms", "customers", "bookings", "billing"].indexOf(name);
  showSection(name, buttons[index]);
}

// Reload data for whichever section is currently visible
async function refreshCurrentSection() {
  const statusEl = document.getElementById("connectionText");
  try {
    if (currentSection === "dashboard") await loadDashboard();
    if (currentSection === "rooms")     await loadRooms();
    if (currentSection === "customers") await loadCustomers();
    if (currentSection === "bookings")  await loadBookings();
    if (currentSection === "billing")   await loadBills();
    statusEl.textContent = "Backend Connected";
  } catch (err) {
    statusEl.textContent = "Backend Offline";
    showMessage(err.message, true);
  }
}

// =====================================================================
// A. DASHBOARD
// =====================================================================
async function loadDashboard() {
  const data = await apiGet("dashboard");
  if (data.success === false) {
    showMessage(data.message, true);
    return;
  }

  document.getElementById("statTotalRooms").textContent     = data.totalRooms;
  document.getElementById("statAvailableRooms").textContent = data.availableRooms;
  document.getElementById("statOccupiedRooms").textContent  = data.occupiedRooms;
  document.getElementById("statTotalCustomers").textContent = data.totalCustomers;
  document.getElementById("statTotalBookings").textContent  = data.totalBookings;
}

// =====================================================================
// B. ROOM MANAGEMENT
// =====================================================================
async function loadRooms() {
  const data = await apiGet("get_rooms");
  if (data.success === false) {
    showMessage(data.message, true);
    return;
  }
  roomsList = data;

  const tbody = document.getElementById("roomsTableBody");
  if (roomsList.length === 0) {
    tbody.innerHTML = '<tr><td colspan="6" class="empty">No rooms found. Add your first room above.</td></tr>';
    return;
  }

  let html = "";
  for (let i = 0; i < roomsList.length; i++) {
    const r = roomsList[i];
    const nextStatus = (r.status === "Available") ? "Occupied" : "Available";
    html += "<tr>"
      + "<td>" + r.room_id + "</td>"
      + "<td><strong>" + escapeHtml(r.room_number) + "</strong></td>"
      + "<td>" + escapeHtml(r.room_type) + "</td>"
      + "<td>" + formatMoney(r.price) + "</td>"
      + "<td><span class='" + badgeClass(r.status) + "'>" + escapeHtml(r.status) + "</span></td>"
      + "<td>"
      +   "<button class='btn btn-secondary btn-sm' onclick='editRoom(" + r.room_id + ")'>Edit</button>"
      +   "<button class='btn btn-gold btn-sm' onclick='toggleRoomStatus(" + r.room_id + ", \"" + nextStatus + "\")'>Mark " + nextStatus + "</button>"
      +   "<button class='btn btn-danger btn-sm' onclick='removeRoom(" + r.room_id + ")'>Delete</button>"
      + "</td>"
      + "</tr>";
  }
  tbody.innerHTML = html;
}

async function saveRoom(event) {
  event.preventDefault();
  const roomId = document.getElementById("roomId").value;
  const fields = {
    room_number: document.getElementById("roomNumber").value.trim(),
    room_type:   document.getElementById("roomType").value,
    price:       document.getElementById("roomPrice").value,
    status:      document.getElementById("roomStatus").value
  };

  try {
    let result;
    if (roomId) {
      fields.room_id = roomId;
      result = await apiPost("update_room", fields);
    } else {
      result = await apiPost("add_room", fields);
    }
    showMessage(result.message, !result.success);
    if (result.success) {
      resetRoomForm();
      await loadRooms();
    }
  } catch (err) {
    showMessage(err.message, true);
  }
}

function editRoom(roomId) {
  for (let i = 0; i < roomsList.length; i++) {
    const r = roomsList[i];
    if (r.room_id === roomId) {
      document.getElementById("roomId").value = r.room_id;
      document.getElementById("roomNumber").value = r.room_number;
      document.getElementById("roomType").value = r.room_type;
      document.getElementById("roomPrice").value = r.price;
      document.getElementById("roomStatus").value = r.status;
      document.getElementById("roomFormTitle").textContent = "Update Room #" + r.room_number;
      document.getElementById("roomSubmitBtn").textContent = "Update Room";
      window.scrollTo({ top: 0, behavior: "smooth" });
      return;
    }
  }
}

function resetRoomForm() {
  document.getElementById("roomForm").reset();
  document.getElementById("roomId").value = "";
  document.getElementById("roomFormTitle").textContent = "Add New Room";
  document.getElementById("roomSubmitBtn").textContent = "Add Room";
}

async function toggleRoomStatus(roomId, newStatus) {
  try {
    const result = await apiPost("change_room_status", { room_id: roomId, status: newStatus });
    showMessage(result.message, !result.success);
    await loadRooms();
  } catch (err) {
    showMessage(err.message, true);
  }
}

async function removeRoom(roomId) {
  if (!confirm("Delete this room?")) return;
  try {
    const result = await apiPost("delete_room", { room_id: roomId });
    showMessage(result.message, !result.success);
    await loadRooms();
  } catch (err) {
    showMessage(err.message, true);
  }
}

// =====================================================================
// C. CUSTOMER MANAGEMENT
// =====================================================================
async function loadCustomers() {
  const data = await apiGet("get_customers");
  if (data.success === false) {
    showMessage(data.message, true);
    return;
  }
  customersList = data;

  const tbody = document.getElementById("customersTableBody");
  if (customersList.length === 0) {
    tbody.innerHTML = '<tr><td colspan="5" class="empty">No customers found. Add your first customer above.</td></tr>';
    return;
  }

  let html = "";
  for (let i = 0; i < customersList.length; i++) {
    const c = customersList[i];
    html += "<tr>"
      + "<td>" + c.customer_id + "</td>"
      + "<td><strong>" + escapeHtml(c.name) + "</strong></td>"
      + "<td>" + escapeHtml(c.phone) + "</td>"
      + "<td>" + escapeHtml(c.email) + "</td>"
      + "<td>"
      +   "<button class='btn btn-secondary btn-sm' onclick='editCustomer(" + c.customer_id + ")'>Edit</button>"
      +   "<button class='btn btn-danger btn-sm' onclick='removeCustomer(" + c.customer_id + ")'>Delete</button>"
      + "</td>"
      + "</tr>";
  }
  tbody.innerHTML = html;
}

async function saveCustomer(event) {
  event.preventDefault();
  const customerId = document.getElementById("customerId").value;
  const fields = {
    name:  document.getElementById("customerName").value.trim(),
    phone: document.getElementById("customerPhone").value.trim(),
    email: document.getElementById("customerEmail").value.trim()
  };

  try {
    let result;
    if (customerId) {
      fields.customer_id = customerId;
      result = await apiPost("update_customer", fields);
    } else {
      result = await apiPost("add_customer", fields);
    }
    showMessage(result.message, !result.success);
    if (result.success) {
      resetCustomerForm();
      await loadCustomers();
    }
  } catch (err) {
    showMessage(err.message, true);
  }
}

function editCustomer(customerId) {
  for (let i = 0; i < customersList.length; i++) {
    const c = customersList[i];
    if (c.customer_id === customerId) {
      document.getElementById("customerId").value = c.customer_id;
      document.getElementById("customerName").value = c.name;
      document.getElementById("customerPhone").value = c.phone;
      document.getElementById("customerEmail").value = c.email;
      document.getElementById("customerFormTitle").textContent = "Update Customer";
      document.getElementById("customerSubmitBtn").textContent = "Update Customer";
      window.scrollTo({ top: 0, behavior: "smooth" });
      return;
    }
  }
}

function resetCustomerForm() {
  document.getElementById("customerForm").reset();
  document.getElementById("customerId").value = "";
  document.getElementById("customerFormTitle").textContent = "Add New Customer";
  document.getElementById("customerSubmitBtn").textContent = "Add Customer";
}

async function removeCustomer(customerId) {
  if (!confirm("Delete this customer?")) return;
  try {
    const result = await apiPost("delete_customer", { customer_id: customerId });
    showMessage(result.message, !result.success);
    await loadCustomers();
  } catch (err) {
    showMessage(err.message, true);
  }
}

// =====================================================================
// D. BOOKING MANAGEMENT
// =====================================================================
async function loadBookings() {
  const customers = await apiGet("get_customers");
  const rooms = await apiGet("get_rooms");
  const bookings = await apiGet("get_bookings");

  if (bookings.success === false) {
    showMessage(bookings.message, true);
    return;
  }

  // Fill customer dropdown
  const custSelect = document.getElementById("bookingCustomer");
  let custHtml = "";
  for (let i = 0; i < customers.length; i++) {
    custHtml += "<option value='" + customers[i].customer_id + "'>"
              + escapeHtml(customers[i].name) + " (" + escapeHtml(customers[i].phone) + ")</option>";
  }
  custSelect.innerHTML = custHtml || "<option value=''>No customers available</option>";

  // Fill available rooms dropdown ONLY
  const roomSelect = document.getElementById("bookingRoom");
  let roomHtml = "";
  for (let i = 0; i < rooms.length; i++) {
    if (rooms[i].status === "Available") {
      roomHtml += "<option value='" + rooms[i].room_id + "' data-price='" + rooms[i].price + "'>"
                + "Room " + escapeHtml(rooms[i].room_number) + " - " + escapeHtml(rooms[i].room_type)
                + " (" + formatMoney(rooms[i].price) + "/night)</option>";
    }
  }
  roomSelect.innerHTML = roomHtml || "<option value=''>No available rooms right now</option>";

  // Set default dates if empty
  setDefaultDates();
  updateBookingPreview();

  // Render bookings table
  const tbody = document.getElementById("bookingsTableBody");
  if (bookings.length === 0) {
    tbody.innerHTML = '<tr><td colspan="8" class="empty">No bookings yet.</td></tr>';
    return;
  }

  let html = "";
  for (let i = 0; i < bookings.length; i++) {
    const b = bookings[i];
    const actionBtn = (b.status === "Active")
      ? "<button class='btn btn-danger btn-sm' onclick='cancelBooking(" + b.booking_id + ")'>Cancel</button>"
      : "-";

    html += "<tr>"
      + "<td>" + b.booking_id + "</td>"
      + "<td><strong>" + escapeHtml(b.customer_name) + "</strong></td>"
      + "<td>Room " + escapeHtml(b.room_number) + "</td>"
      + "<td>" + escapeHtml(b.check_in) + "</td>"
      + "<td>" + escapeHtml(b.check_out) + "</td>"
      + "<td><strong>" + formatMoney(b.total_amount) + "</strong></td>"
      + "<td><span class='" + badgeClass(b.status) + "'>" + escapeHtml(b.status) + "</span></td>"
      + "<td>" + actionBtn + "</td>"
      + "</tr>";
  }
  tbody.innerHTML = html;
}

function setDefaultDates() {
  const ci = document.getElementById("checkInDate");
  const co = document.getElementById("checkOutDate");
  if (!ci.value) {
    const today = new Date();
    ci.value = today.toISOString().slice(0, 10);
  }
  if (!co.value) {
    const tomorrow = new Date();
    tomorrow.setDate(tomorrow.getDate() + 2);
    co.value = tomorrow.toISOString().slice(0, 10);
  }
}

function updateBookingPreview() {
  const roomSelect = document.getElementById("bookingRoom");
  const selected = roomSelect.options[roomSelect.selectedIndex];
  const ci = document.getElementById("checkInDate").value;
  const co = document.getElementById("checkOutDate").value;
  const preview = document.getElementById("bookingPreview");

  if (!selected || !selected.value || !ci || !co) {
    preview.textContent = "Select an available room and valid dates to calculate total price.";
    return;
  }

  const start = new Date(ci + "T00:00:00");
  const end = new Date(co + "T00:00:00");
  const nights = Math.round((end - start) / 86400000);
  const price = Number(selected.getAttribute("data-price") || 0);

  if (nights <= 0) {
    preview.textContent = "Check-out date must be after check-in date.";
    return;
  }

  const total = price * nights;
  preview.textContent = nights + " night(s) x " + formatMoney(price) + " = Total Price: " + formatMoney(total);
}

async function createBooking(event) {
  event.preventDefault();
  const fields = {
    customer_id: document.getElementById("bookingCustomer").value,
    room_id:     document.getElementById("bookingRoom").value,
    check_in:    document.getElementById("checkInDate").value,
    check_out:   document.getElementById("checkOutDate").value
  };

  if (!fields.customer_id || !fields.room_id) {
    showMessage("Please make sure a customer and an available room are selected.", true);
    return;
  }

  try {
    const result = await apiPost("add_booking", fields);
    showMessage(result.message, !result.success);
    if (result.success) {
      await loadBookings();
    }
  } catch (err) {
    showMessage(err.message, true);
  }
}

async function cancelBooking(bookingId) {
  if (!confirm("Cancel this booking and make the room Available again?")) return;
  try {
    const result = await apiPost("cancel_booking", { booking_id: bookingId });
    showMessage(result.message, !result.success);
    await loadBookings();
  } catch (err) {
    showMessage(err.message, true);
  }
}

// =====================================================================
// E. BILLING AND CHECKOUT
// =====================================================================
async function loadBills() {
  const bills = await apiGet("get_bills");
  if (bills.success === false) {
    showMessage(bills.message, true);
    return;
  }

  const tbody = document.getElementById("billsTableBody");
  if (bills.length === 0) {
    tbody.innerHTML = '<tr><td colspan="10" class="empty">No billing records yet.</td></tr>';
    return;
  }

  let html = "";
  for (let i = 0; i < bills.length; i++) {
    const b = bills[i];
    let actions = "";

    if (b.payment_status === "Pending" && b.booking_status !== "Cancelled") {
      actions += "<button class='btn btn-success btn-sm' onclick='payBill(" + b.payment_id + ")'>Record Payment</button>";
    }
    if (b.booking_status === "Active") {
      actions += "<button class='btn btn-primary btn-sm' onclick='checkoutGuest(" + b.booking_id + ")'>Complete Checkout</button>";
    }
    if (!actions) actions = "-";

    html += "<tr>"
      + "<td>#" + b.payment_id + "</td>"
      + "<td>#" + b.booking_id + "</td>"
      + "<td><strong>" + escapeHtml(b.customer_name) + "</strong></td>"
      + "<td>Room " + escapeHtml(b.room_number) + "</td>"
      + "<td>" + escapeHtml(b.check_in) + " to " + escapeHtml(b.check_out) + " (" + b.nights + " nights)</td>"
      + "<td>" + formatMoney(b.room_price) + "</td>"
      + "<td><strong>" + formatMoney(b.amount) + "</strong></td>"
      + "<td><span class='" + badgeClass(b.payment_status) + "'>" + escapeHtml(b.payment_status) + "</span></td>"
      + "<td><span class='" + badgeClass(b.booking_status) + "'>" + escapeHtml(b.booking_status) + "</span></td>"
      + "<td>" + actions + "</td>"
      + "</tr>";
  }
  tbody.innerHTML = html;
}

async function payBill(paymentId) {
  try {
    const result = await apiPost("record_payment", { payment_id: paymentId });
    showMessage(result.message, !result.success);
    await loadBills();
  } catch (err) {
    showMessage(err.message, true);
  }
}

async function checkoutGuest(bookingId) {
  if (!confirm("Complete checkout and set the room back to Available?")) return;
  try {
    const result = await apiPost("checkout", { booking_id: bookingId });
    showMessage(result.message, !result.success);
    await loadBills();
  } catch (err) {
    showMessage(err.message, true);
  }
}

// Start the page by loading Dashboard counts
document.addEventListener("DOMContentLoaded", function () {
  refreshCurrentSection();
});
