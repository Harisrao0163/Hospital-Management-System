// =====================================================
//  Hospital Management System - C++ Backend
//  Web server: cpp-httplib (httplib.h)
//  Database  : MySQL / MariaDB (libmysqlclient / libmariadb)
// =====================================================
#include "httplib.h"
#include <mysql.h>

#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

// ---------------- Database settings ----------------
// XAMPP default: user = root, password = khali
const char* DB_HOST = "127.0.0.1";
const char* DB_USER = "root";
const char* DB_PASS = "";
const char* DB_NAME = "hospital_db";
const unsigned int DB_PORT = 3306;
const int SERVER_PORT = 8080;

MYSQL* conn = nullptr;
mutex dbLock;   // aik hi DB connection hai, is liye ek waqt me ek query

typedef vector<vector<string>> Rows;

// =====================================================
//  Helper functions
// =====================================================

// SQL injection se bachne ke liye input escape karna
string sqlEscape(const string& s) {
    vector<char> buf(s.size() * 2 + 1);
    unsigned long len = mysql_real_escape_string(conn, buf.data(), s.c_str(), s.size());
    return string(buf.data(), len);
}

// HTML me data dikhate waqt special characters escape karna
string htmlEscape(const string& s) {
    string out;
    for (char c : s) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&#39;"; break;
            default: out += c;
        }
    }
    return out;
}

string urlEncode(const string& s) {
    const char* hex = "0123456789ABCDEF";
    string out;
    for (unsigned char c : s) {
        if (isalnum(c) || c == '-' || c == '_' || c == '.') out += c;
        else { out += '%'; out += hex[c >> 4]; out += hex[c & 15]; }
    }
    return out;
}

// String ko number me badalna (galat input par -1)
int toInt(const string& s) {
    try { size_t pos; int v = stoi(s, &pos); return pos == s.size() ? v : -1; }
    catch (...) { return -1; }
}

// SELECT query chala kar saari rows wapis karna
Rows selectQuery(const string& sql) {
    lock_guard<mutex> lock(dbLock);
    Rows rows;
    if (mysql_query(conn, sql.c_str()) != 0) {
        cerr << "Query error: " << mysql_error(conn) << "\n";
        return rows;
    }
    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) return rows;
    unsigned int cols = mysql_num_fields(res);
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        vector<string> r;
        for (unsigned int i = 0; i < cols; i++) r.push_back(row[i] ? row[i] : "");
        rows.push_back(r);
    }
    mysql_free_result(res);
    return rows;
}

// INSERT / UPDATE / DELETE chalana. Error ho to 'error' me message.
bool execQuery(const string& sql, string& error) {
    lock_guard<mutex> lock(dbLock);
    if (mysql_query(conn, sql.c_str()) != 0) {
        error = mysql_error(conn);
        cerr << "Query error: " << error << "\n";
        return false;
    }
    return true;
}

// COUNT(*) jaisi single value wali query
string singleValue(const string& sql) {
    Rows r = selectQuery(sql);
    return (r.empty() || r[0].empty()) ? "0" : r[0][0];
}

string readFile(const string& path) {
    ifstream f(path);
    stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

void replaceAll(string& s, const string& from, const string& to) {
    size_t pos = 0;
    while ((pos = s.find(from, pos)) != string::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
}

// templates/layout.html me title, message aur content daal kar poora page banana
string renderPage(const string& title, const string& content, const httplib::Request& req) {
    string page = readFile("templates/layout.html");
    string msg;
    if (req.has_param("ok"))  msg = "<div class='msg msg-ok'>"  + htmlEscape(req.get_param_value("ok"))  + "</div>";
    if (req.has_param("err")) msg = "<div class='msg msg-err'>" + htmlEscape(req.get_param_value("err")) + "</div>";
    replaceAll(page, "{{TITLE}}", htmlEscape(title));
    replaceAll(page, "{{MESSAGE}}", msg);
    replaceAll(page, "{{CONTENT}}", content);
    return page;
}

// Kaam ke baad wapis page par bhejna, saath message
void redirectOk(httplib::Response& res, const string& to, const string& msg) {
    res.set_redirect(to + "?ok=" + urlEncode(msg));
}
void redirectErr(httplib::Response& res, const string& to, const string& msg) {
    res.set_redirect(to + "?err=" + urlEncode(msg));
}

string deleteButton(const string& action, const string& id) {
    return "<form method='post' action='" + action + "' onsubmit=\"return confirm('Delete karna hai?');\">"
           "<input type='hidden' name='id' value='" + id + "'>"
           "<button class='btn btn-sm btn-red'>Delete</button></form>";
}

// =====================================================
//  DASHBOARD
// =====================================================
void dashboard(const httplib::Request& req, httplib::Response& res) {
    string patients = singleValue("SELECT COUNT(*) FROM patient");
    string doctors  = singleValue("SELECT COUNT(*) FROM doctor");
    string appts    = singleValue("SELECT COUNT(*) FROM appointment");
    string pending  = singleValue("SELECT COUNT(*) FROM appointment WHERE status='Pending'");

    string html =
        "<div class='stats'>"
        "<div class='stat'><div class='num'>" + patients + "</div><div class='label'>Patients</div></div>"
        "<div class='stat'><div class='num'>" + doctors  + "</div><div class='label'>Doctors</div></div>"
        "<div class='stat'><div class='num'>" + appts    + "</div><div class='label'>Appointments</div></div>"
        "<div class='stat'><div class='num'>" + pending  + "</div><div class='label'>Pending</div></div>"
        "</div>";

    // Department wise doctors (LEFT JOIN + GROUP BY)
    Rows depts = selectQuery(
        "SELECT dep.dept_name, COUNT(d.doctor_id) "
        "FROM department dep LEFT JOIN doctor d ON dep.dept_id = d.dept_id "
        "GROUP BY dep.dept_id, dep.dept_name ORDER BY dep.dept_id");

    html += "<div class='card'><h2>Departments</h2><table><tr><th>Department</th><th>Doctors</th></tr>";
    for (auto& r : depts)
        html += "<tr><td>" + htmlEscape(r[0]) + "</td><td>" + r[1] + "</td></tr>";
    html += "</table></div>";

    // Upcoming pending appointments (INNER JOIN)
    Rows upcoming = selectQuery(
        "SELECT p.name, d.name, a.appt_date, a.reason "
        "FROM appointment a "
        "JOIN patient p ON a.patient_id = p.patient_id "
        "JOIN doctor d  ON a.doctor_id  = d.doctor_id "
        "WHERE a.status = 'Pending' ORDER BY a.appt_date LIMIT 5");

    html += "<div class='card'><h2>Pending Appointments</h2><table>"
            "<tr><th>Patient</th><th>Doctor</th><th>Date</th><th>Reason</th></tr>";
    if (upcoming.empty()) html += "<tr><td colspan='4' class='empty'>Koi pending appointment nahi</td></tr>";
    for (auto& r : upcoming)
        html += "<tr><td>" + htmlEscape(r[0]) + "</td><td>" + htmlEscape(r[1]) + "</td><td>" +
                r[2] + "</td><td>" + htmlEscape(r[3]) + "</td></tr>";
    html += "</table></div>";

    res.set_content(renderPage("Dashboard", html, req), "text/html");
}

// =====================================================
//  PATIENTS
// =====================================================
string genderSelect(const string& selected) {
    string html = "<select name='gender'>";
    for (string g : {"Male", "Female", "Other"})
        html += "<option" + string(g == selected ? " selected" : "") + ">" + g + "</option>";
    return html + "</select>";
}

void patientsPage(const httplib::Request& req, httplib::Response& res) {
    string html =
        "<div class='card'><h2>Add New Patient</h2>"
        "<form method='post' action='/patients/add'><div class='form-grid'>"
        "<div><label>Name</label><input name='name' required></div>"
        "<div><label>Age</label><input type='number' name='age' min='0' max='120' required></div>"
        "<div><label>Gender</label>" + genderSelect("") + "</div>"
        "<div><label>Phone</label><input name='phone'></div>"
        "<div style='grid-column: span 2'><label>Address</label><input name='address'></div>"
        "</div><div class='form-actions'><button class='btn'>Add Patient</button></div></form></div>";

    Rows rows = selectQuery(
        "SELECT patient_id, name, age, gender, phone, address FROM patient ORDER BY patient_id DESC");

    html += "<div class='card'><h2>All Patients</h2><table>"
            "<tr><th>ID</th><th>Name</th><th>Age</th><th>Gender</th><th>Phone</th><th>Address</th><th>Actions</th></tr>";
    if (rows.empty()) html += "<tr><td colspan='7' class='empty'>Koi patient nahi</td></tr>";
    for (auto& r : rows) {
        html += "<tr><td>" + r[0] + "</td><td>" + htmlEscape(r[1]) + "</td><td>" + r[2] + "</td><td>" +
                htmlEscape(r[3]) + "</td><td>" + htmlEscape(r[4]) + "</td><td>" + htmlEscape(r[5]) + "</td>"
                "<td class='actions'><a class='btn btn-sm btn-grey' href='/patients/edit?id=" + r[0] + "'>Edit</a>" +
                deleteButton("/patients/delete", r[0]) + "</td></tr>";
    }
    html += "</table></div>";

    res.set_content(renderPage("Patients", html, req), "text/html");
}

void addPatient(const httplib::Request& req, httplib::Response& res) {
    string name = req.get_param_value("name");
    int age = toInt(req.get_param_value("age"));
    if (name.empty() || age < 0) return redirectErr(res, "/patients", "Name aur sahi age zaroori hai");

    string sql = "INSERT INTO patient (name, age, gender, phone, address) VALUES ('" +
                 sqlEscape(name) + "', " + to_string(age) + ", '" +
                 sqlEscape(req.get_param_value("gender")) + "', '" +
                 sqlEscape(req.get_param_value("phone")) + "', '" +
                 sqlEscape(req.get_param_value("address")) + "')";
    string err;
    if (execQuery(sql, err)) redirectOk(res, "/patients", "Patient add ho gaya");
    else redirectErr(res, "/patients", "Error: " + err);
}

void editPatientPage(const httplib::Request& req, httplib::Response& res) {
    int id = toInt(req.get_param_value("id"));
    Rows rows = selectQuery("SELECT patient_id, name, age, gender, phone, address FROM patient WHERE patient_id = " +
                            to_string(id));
    if (rows.empty()) return redirectErr(res, "/patients", "Patient nahi mila");
    auto& p = rows[0];

    string html =
        "<div class='card'><h2>Edit Patient #" + p[0] + "</h2>"
        "<form method='post' action='/patients/update'>"
        "<input type='hidden' name='id' value='" + p[0] + "'><div class='form-grid'>"
        "<div><label>Name</label><input name='name' value='" + htmlEscape(p[1]) + "' required></div>"
        "<div><label>Age</label><input type='number' name='age' min='0' max='120' value='" + p[2] + "' required></div>"
        "<div><label>Gender</label>" + genderSelect(p[3]) + "</div>"
        "<div><label>Phone</label><input name='phone' value='" + htmlEscape(p[4]) + "'></div>"
        "<div style='grid-column: span 2'><label>Address</label><input name='address' value='" + htmlEscape(p[5]) + "'></div>"
        "</div><div class='form-actions'><button class='btn'>Update</button> "
        "<a class='btn btn-grey' href='/patients'>Cancel</a></div></form></div>";

    res.set_content(renderPage("Edit Patient", html, req), "text/html");
}

void updatePatient(const httplib::Request& req, httplib::Response& res) {
    int id = toInt(req.get_param_value("id"));
    int age = toInt(req.get_param_value("age"));
    if (id < 0 || age < 0) return redirectErr(res, "/patients", "Galat input");

    string sql = "UPDATE patient SET name = '" + sqlEscape(req.get_param_value("name")) +
                 "', age = " + to_string(age) +
                 ", gender = '" + sqlEscape(req.get_param_value("gender")) +
                 "', phone = '" + sqlEscape(req.get_param_value("phone")) +
                 "', address = '" + sqlEscape(req.get_param_value("address")) +
                 "' WHERE patient_id = " + to_string(id);
    string err;
    if (execQuery(sql, err)) redirectOk(res, "/patients", "Patient update ho gaya");
    else redirectErr(res, "/patients", "Error: " + err);
}

void deletePatient(const httplib::Request& req, httplib::Response& res) {
    int id = toInt(req.get_param_value("id"));
    string err;
    // ON DELETE CASCADE ki wajah se is patient ki appointments bhi delete hongi
    if (execQuery("DELETE FROM patient WHERE patient_id = " + to_string(id), err))
        redirectOk(res, "/patients", "Patient (aur us ki appointments) delete ho gaye");
    else redirectErr(res, "/patients", "Error: " + err);
}

// =====================================================
//  DOCTORS
// =====================================================
void doctorsPage(const httplib::Request& req, httplib::Response& res) {
    Rows depts = selectQuery("SELECT dept_id, dept_name FROM department ORDER BY dept_name");
    string deptOptions;
    for (auto& d : depts) deptOptions += "<option value='" + d[0] + "'>" + htmlEscape(d[1]) + "</option>";

    string html =
        "<div class='card'><h2>Add New Doctor</h2>"
        "<form method='post' action='/doctors/add'><div class='form-grid'>"
        "<div><label>Name</label><input name='name' placeholder='Dr. ...' required></div>"
        "<div><label>Specialization</label><input name='specialization'></div>"
        "<div><label>Phone</label><input name='phone'></div>"
        "<div><label>Department</label><select name='dept_id'>" + deptOptions + "</select></div>"
        "</div><div class='form-actions'><button class='btn'>Add Doctor</button></div></form></div>";

    // LEFT JOIN: agar doctor ka department delete ho gaya ho tab bhi doctor dikhe
    Rows rows = selectQuery(
        "SELECT d.doctor_id, d.name, d.specialization, d.phone, IFNULL(dep.dept_name, '-') "
        "FROM doctor d LEFT JOIN department dep ON d.dept_id = dep.dept_id "
        "ORDER BY d.doctor_id DESC");

    html += "<div class='card'><h2>All Doctors</h2><table>"
            "<tr><th>ID</th><th>Name</th><th>Specialization</th><th>Phone</th><th>Department</th><th>Actions</th></tr>";
    if (rows.empty()) html += "<tr><td colspan='6' class='empty'>Koi doctor nahi</td></tr>";
    for (auto& r : rows) {
        html += "<tr><td>" + r[0] + "</td><td>" + htmlEscape(r[1]) + "</td><td>" + htmlEscape(r[2]) +
                "</td><td>" + htmlEscape(r[3]) + "</td><td>" + htmlEscape(r[4]) + "</td>"
                "<td class='actions'>" + deleteButton("/doctors/delete", r[0]) + "</td></tr>";
    }
    html += "</table></div>";

    res.set_content(renderPage("Doctors", html, req), "text/html");
}

void addDoctor(const httplib::Request& req, httplib::Response& res) {
    string name = req.get_param_value("name");
    int dept = toInt(req.get_param_value("dept_id"));
    if (name.empty() || dept < 0) return redirectErr(res, "/doctors", "Name aur department zaroori hai");

    string sql = "INSERT INTO doctor (name, specialization, phone, dept_id) VALUES ('" +
                 sqlEscape(name) + "', '" + sqlEscape(req.get_param_value("specialization")) + "', '" +
                 sqlEscape(req.get_param_value("phone")) + "', " + to_string(dept) + ")";
    string err;
    if (execQuery(sql, err)) redirectOk(res, "/doctors", "Doctor add ho gaya");
    else redirectErr(res, "/doctors", "Error: " + err);
}

void deleteDoctor(const httplib::Request& req, httplib::Response& res) {
    int id = toInt(req.get_param_value("id"));
    string err;
    if (execQuery("DELETE FROM doctor WHERE doctor_id = " + to_string(id), err))
        redirectOk(res, "/doctors", "Doctor delete ho gaya");
    else redirectErr(res, "/doctors", "Error: " + err);
}

// =====================================================
//  APPOINTMENTS
// =====================================================
void appointmentsPage(const httplib::Request& req, httplib::Response& res) {
    Rows patients = selectQuery("SELECT patient_id, name FROM patient ORDER BY name");
    Rows doctors  = selectQuery("SELECT doctor_id, name, specialization FROM doctor ORDER BY name");

    string pOpt, dOpt;
    for (auto& p : patients) pOpt += "<option value='" + p[0] + "'>" + htmlEscape(p[1]) + " (#" + p[0] + ")</option>";
    for (auto& d : doctors)  dOpt += "<option value='" + d[0] + "'>" + htmlEscape(d[1]) + " - " + htmlEscape(d[2]) + "</option>";

    string html =
        "<div class='card'><h2>Book Appointment</h2>"
        "<form method='post' action='/appointments/add'><div class='form-grid'>"
        "<div><label>Patient</label><select name='patient_id' required>" + pOpt + "</select></div>"
        "<div><label>Doctor</label><select name='doctor_id' required>" + dOpt + "</select></div>"
        "<div><label>Date</label><input type='date' name='appt_date' required></div>"
        "<div style='grid-column: span 3'><label>Reason</label><input name='reason'></div>"
        "</div><div class='form-actions'><button class='btn'>Book</button></div></form></div>";

    // Filter by status (WHERE)
    string status = req.get_param_value("status");
    string where;
    if (status == "Pending" || status == "Completed" || status == "Cancelled")
        where = " WHERE a.status = '" + status + "'";

    // 3 tables ka JOIN: appointment + patient + doctor (+ department)
    Rows rows = selectQuery(
        "SELECT a.appointment_id, p.name, d.name, IFNULL(dep.dept_name, '-'), a.appt_date, a.reason, a.status "
        "FROM appointment a "
        "INNER JOIN patient p ON a.patient_id = p.patient_id "
        "INNER JOIN doctor  d ON a.doctor_id  = d.doctor_id "
        "LEFT JOIN department dep ON d.dept_id = dep.dept_id" + where +
        " ORDER BY a.appt_date DESC");

    html += "<div class='card'><h2>All Appointments</h2>"
            "<p style='margin-bottom:12px'>Filter: "
            "<a href='/appointments'>All</a> | <a href='/appointments?status=Pending'>Pending</a> | "
            "<a href='/appointments?status=Completed'>Completed</a> | "
            "<a href='/appointments?status=Cancelled'>Cancelled</a></p><table>"
            "<tr><th>ID</th><th>Patient</th><th>Doctor</th><th>Department</th><th>Date</th>"
            "<th>Reason</th><th>Status</th><th>Actions</th></tr>";
    if (rows.empty()) html += "<tr><td colspan='8' class='empty'>Koi appointment nahi</td></tr>";
    for (auto& r : rows) {
        string actions;
        if (r[6] == "Pending") {
            actions += "<form method='post' action='/appointments/status'>"
                       "<input type='hidden' name='id' value='" + r[0] + "'>"
                       "<input type='hidden' name='status' value='Completed'>"
                       "<button class='btn btn-sm btn-green'>Complete</button></form>";
            actions += "<form method='post' action='/appointments/status'>"
                       "<input type='hidden' name='id' value='" + r[0] + "'>"
                       "<input type='hidden' name='status' value='Cancelled'>"
                       "<button class='btn btn-sm btn-grey'>Cancel</button></form>";
        }
        actions += deleteButton("/appointments/delete", r[0]);

        html += "<tr><td>" + r[0] + "</td><td>" + htmlEscape(r[1]) + "</td><td>" + htmlEscape(r[2]) +
                "</td><td>" + htmlEscape(r[3]) + "</td><td>" + r[4] + "</td><td>" + htmlEscape(r[5]) +
                "</td><td><span class='badge badge-" + r[6] + "'>" + r[6] + "</span></td>"
                "<td class='actions'>" + actions + "</td></tr>";
    }
    html += "</table></div>";

    res.set_content(renderPage("Appointments", html, req), "text/html");
}

void addAppointment(const httplib::Request& req, httplib::Response& res) {
    int pid = toInt(req.get_param_value("patient_id"));
    int did = toInt(req.get_param_value("doctor_id"));
    string date = req.get_param_value("appt_date");
    if (pid < 0 || did < 0 || date.empty())
        return redirectErr(res, "/appointments", "Patient, doctor aur date zaroori hain");

    string sql = "INSERT INTO appointment (patient_id, doctor_id, appt_date, reason) VALUES (" +
                 to_string(pid) + ", " + to_string(did) + ", '" + sqlEscape(date) + "', '" +
                 sqlEscape(req.get_param_value("reason")) + "')";
    string err;
    if (execQuery(sql, err)) redirectOk(res, "/appointments", "Appointment book ho gayi");
    else redirectErr(res, "/appointments", "Error: " + err);
}

void updateAppointmentStatus(const httplib::Request& req, httplib::Response& res) {
    int id = toInt(req.get_param_value("id"));
    string status = req.get_param_value("status");
    if (status != "Completed" && status != "Cancelled")
        return redirectErr(res, "/appointments", "Galat status");

    string err;
    if (execQuery("UPDATE appointment SET status = '" + status + "' WHERE appointment_id = " + to_string(id), err))
        redirectOk(res, "/appointments", "Status update: " + status);
    else redirectErr(res, "/appointments", "Error: " + err);
}

void deleteAppointment(const httplib::Request& req, httplib::Response& res) {
    int id = toInt(req.get_param_value("id"));
    string err;
    if (execQuery("DELETE FROM appointment WHERE appointment_id = " + to_string(id), err))
        redirectOk(res, "/appointments", "Appointment delete ho gayi");
    else redirectErr(res, "/appointments", "Error: " + err);
}

// =====================================================
//  MAIN
// =====================================================
int main() {
    conn = mysql_init(nullptr);
    if (!mysql_real_connect(conn, DB_HOST, DB_USER, DB_PASS, DB_NAME, DB_PORT, nullptr, 0)) {
        cerr << "Database connect nahi hua: " << mysql_error(conn) << "\n"
             << "Check karein: MySQL chal raha hai? database.sql run ki? password sahi hai?\n";
        return 1;
    }
    mysql_set_character_set(conn, "utf8mb4");
    cout << "Database connected.\n";

    httplib::Server svr;
    svr.set_mount_point("/static", "./public");   // CSS file

    svr.Get("/", dashboard);

    svr.Get("/patients", patientsPage);
    svr.Post("/patients/add", addPatient);
    svr.Get("/patients/edit", editPatientPage);
    svr.Post("/patients/update", updatePatient);
    svr.Post("/patients/delete", deletePatient);

    svr.Get("/doctors", doctorsPage);
    svr.Post("/doctors/add", addDoctor);
    svr.Post("/doctors/delete", deleteDoctor);

    svr.Get("/appointments", appointmentsPage);
    svr.Post("/appointments/add", addAppointment);
    svr.Post("/appointments/status", updateAppointmentStatus);
    svr.Post("/appointments/delete", deleteAppointment);

    cout << "Server chal raha hai: http://localhost:" << SERVER_PORT << "\n";
    svr.listen("0.0.0.0", SERVER_PORT);

    mysql_close(conn);
    return 0;
}
