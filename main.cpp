#include <algorithm>
#include <cctype>
#include <cstdio>
#include <csignal>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using Socket = SOCKET;
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using Socket = int;
#define INVALID_SOCKET (-1)
#endif

using namespace std;

static const vector<string> catalog = {
    "COMP 350 - Operating Systems",
    "COMP 360 - Programming Languages",
    "COMP 267 - Database Design",
    "MATH 351 - Linear Algebra",
    "COMP 285 - Algorithms",
    "ENGL 101 - English Composition"
};

string esc(const string& s) {
    string o;

    for (char c : s) {
        if (c == '&') o += "&amp;";
        else if (c == '<') o += "&lt;";
        else if (c == '>') o += "&gt;";
        else if (c == '"') o += "&quot;";
        else if (c == '\'') o += "&#39;";
        else o += c;
    }

    return o;
}

string enc(const string& s) {
    const char* h = "0123456789ABCDEF";
    string o;

    for (unsigned char c : s) {
        if (isalnum(c) || c == '-' || c == '_' || c == '.') {
            o += char(c);
        } else if (c == ' ') {
            o += '+';
        } else {
            o += '%';
            o += h[c >> 4];
            o += h[c & 15];
        }
    }

    return o;
}

string dec(const string& s) {
    string o;

    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '+') {
            o += ' ';
        } else if (s[i] == '%' && i + 2 < s.size()) {
            try {
                o += char(stoi(s.substr(i + 1, 2), nullptr, 16));
                i += 2;
            } catch (...) {
                o += s[i];
            }
        } else {
            o += s[i];
        }
    }

    return o;
}

map<string, string> params(const string& s) {
    map<string, string> p;
    istringstream in(s);
    string kv;

    while (getline(in, kv, '&')) {
        auto x = kv.find('=');

        if (x != string::npos) {
            p[dec(kv.substr(0, x))] =
                dec(kv.substr(x + 1));
        }
    }

    return p;
}

string get(const map<string, string>& p, const string& k) {
    auto i = p.find(k);
    return i == p.end() ? "" : i->second;
}

string field(
    const string& name,
    const string& placeholder = "",
    const string& type = "text"
) {
    return "<input name='" + name +
           "' type='" + type +
           "' placeholder='" + esc(placeholder) +
           "' required>";
}

// Base student class
struct Student {
    string first;
    string last;
    string id;
    string phone;
    string address;

    map<string, string> courses;

    bool project = false;
    bool dissertation = false;

    virtual ~Student() = default;

    virtual string type() const = 0;

    virtual bool projectAllowed() const {
        return false;
    }

    virtual bool dissertationAllowed() const {
        return false;
    }

    double gpa() const {
        double sum = 0;
        int n = 0;

        for (const auto& c : courses) {
            string g = c.second;

            if (g == "A") sum += 4;
            else if (g == "B") sum += 3;
            else if (g == "C") sum += 2;
            else if (g == "D") sum += 1;
            else if (g == "F") sum += 0;
            else continue;

            n++;
        }

        return n ? sum / n : 0;
    }
};

// Undergraduate student
struct Undergraduate : Student {
    string type() const override {
        return "Undergraduate";
    }
};

// Master's student
struct MSStudent : Student {
    string type() const override {
        return "MS";
    }

    bool projectAllowed() const override {
        return true;
    }
};

// Doctoral student
struct PhDStudent : Student {
    string type() const override {
        return "PhD";
    }

    bool projectAllowed() const override {
        return true;
    }

    bool dissertationAllowed() const override {
        return true;
    }
};

map<string, unique_ptr<Student>> students;

unique_ptr<Student> makeStudent(const string& t) {
    if (t == "MS") {
        return make_unique<MSStudent>();
    }

    if (t == "PhD") {
        return make_unique<PhDStudent>();
    }

    return make_unique<Undergraduate>();
}

string storage = "students.db";

// Save student records
void save() {
    ofstream out(storage, ios::trunc);

    for (auto& entry : students) {
        Student& s = *entry.second;

        out << enc(s.type()) << '\t'
            << enc(s.id) << '\t'
            << enc(s.first) << '\t'
            << enc(s.last) << '\t'
            << enc(s.phone) << '\t'
            << enc(s.address) << '\t'
            << s.project << '\t'
            << s.dissertation << '\n';

        for (auto& c : s.courses) {
            out << "COURSE\t"
                << enc(s.id) << '\t'
                << enc(c.first) << '\t'
                << enc(c.second) << '\n';
        }
    }
}

// Load saved student records
void load() {
    ifstream in(storage);
    string line;

    while (getline(in, line)) {
        vector<string> a;
        istringstream ss(line);
        string x;

        while (getline(ss, x, '\t')) {
            a.push_back(x);
        }

        if (!line.empty() && line.back() == '\t') {
            a.push_back("");
        }

        if (a.size() >= 4 && a[0] == "COURSE") {
            auto it = students.find(dec(a[1]));

            if (it != students.end()) {
                it->second->courses[dec(a[2])] =
                    dec(a[3]);
            }
        } else if (a.size() >= 8) {
            auto s = makeStudent(dec(a[0]));

            s->id = dec(a[1]);
            s->first = dec(a[2]);
            s->last = dec(a[3]);
            s->phone = dec(a[4]);
            s->address = dec(a[5]);
            s->project = a[6] == "1";
            s->dissertation = a[7] == "1";

            students[s->id] = std::move(s);
        }
    }
}

string selectStudent() {
    string h =
        "<select name='id' required>"
        "<option value=''>Choose a student</option>";

    for (auto& v : students) {
        Student& s = *v.second;

        h += "<option value='" + esc(s.id) + "'>" +
             esc(s.first + " " + s.last +
                 " (" + s.id + ")") +
             "</option>";
    }

    return h + "</select>";
}

string selectCourse() {
    string h = "<select name='course' required>";

    for (auto& c : catalog) {
        h += "<option value='" + esc(c) + "'>" +
             esc(c) + "</option>";
    }

    return h + "</select>";
}

// Generate the web interface
string page(const string& message) {
    string h = R"HTML(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport"
      content="width=device-width, initial-scale=1">

<title>University Management System</title>

<style>
body {
    font: 15px system-ui, Arial;
    background: #f4f7fb;
    color: #15253b;
    margin: 0;
}

header {
    background: #14345b;
    color: white;
    padding: 25px max(20px, calc((100vw - 1080px)/2));
}

header h1 {
    margin: 0;
    font-size: 27px;
}

main {
    max-width: 1080px;
    margin: 25px auto;
    padding: 0 16px;
}

.grid {
    display: grid;
    grid-template-columns:
        repeat(auto-fit, minmax(320px, 1fr));
    gap: 18px;
}

.card {
    background: white;
    border: 1px solid #e2e8f0;
    border-radius: 12px;
    padding: 20px;
    box-shadow: 0 2px 8px #12253a09;
}

h2 {
    font-size: 19px;
    margin: 0 0 15px;
}

input, select {
    box-sizing: border-box;
    width: 100%;
    padding: 10px;
    border: 1px solid #bdc9d6;
    border-radius: 7px;
    margin: 5px 0 10px;
    background: white;
}

button {
    border: 0;
    background: #1765b2;
    color: white;
    border-radius: 7px;
    padding: 11px 15px;
    font-weight: 600;
    cursor: pointer;
}

button:hover {
    background: #124d88;
}

table {
    width: 100%;
    border-collapse: collapse;
}

th, td {
    text-align: left;
    padding: 9px;
    border-bottom: 1px solid #e4e9ef;
    vertical-align: top;
}

th {
    background: #f4f7fb;
}

.notice {
    padding: 12px;
    background: #e5f4e9;
    border: 1px solid #a9d9b8;
    border-radius: 8px;
    margin-bottom: 18px;
}

.muted {
    color: #617187;
}

.pill {
    display: inline-block;
    background: #e5edf8;
    padding: 4px 9px;
    border-radius: 20px;
    font-size: 12px;
}

footer {
    text-align: center;
    color: #617187;
    padding: 25px;
}

@media(max-width: 500px) {
    table {
        font-size: 12px;
    }

    .grid {
        grid-template-columns: 1fr;
    }
}
</style>
</head>

<body>

<header>
    <h1>University Management System</h1>
    <p>
        Student records · Course registration · Academic progress
    </p>
</header>

<main>
)HTML";

    if (!message.empty()) {
        h += "<div class='notice'>" +
             esc(message) + "</div>";
    }

    // Add student form
    h += "<div class='grid'>"
         "<section class='card'>"
         "<h2>Add a student</h2>"
         "<form method='post' action='/add'>";

    h += field("first", "First name");
    h += field("last", "Last name");
    h += field("id", "Student ID");
    h += field("phone", "Phone number");
    h += field("address", "Address");

    h += R"HTML(
<select name="type">
    <option value="Undergraduate">
        Undergraduate (BS)
    </option>
    <option value="MS">MS Student</option>
    <option value="PhD">PhD Student</option>
</select>

<button>Add student</button>
</form>
</section>
)HTML";

    // Course registration
    h += "<section class='card'>"
         "<h2>Register for a course</h2>"
         "<form method='post' action='/register'>";

    h += selectStudent();
    h += selectCourse();

    h += "<button>Register course</button></form>"
         "<h2 style='margin-top:25px'>"
         "Register graduate work</h2>"
         "<form method='post' action='/graduate'>";

    h += selectStudent();

    h += R"HTML(
<select name="work">
    <option value="project">MS Project</option>
    <option value="dissertation">
        PhD Dissertation
    </option>
</select>

<button>Register work</button>
</form>
</section>
)HTML";

    // Available courses
    h += "<section class='card'>"
         "<h2>Available courses</h2>"
         "<table><tr><th>Course</th></tr>";

    for (auto& c : catalog) {
        h += "<tr><td>" + esc(c) + "</td></tr>";
    }

    h += "</table></section>";

    // Grade management
    h += "<section class='card'>"
         "<h2>Enter or update a course grade</h2>"
         "<p class='muted'>"
         "Only registered courses can be graded.</p>"
         "<form method='post' action='/grade'>";

    h += selectStudent();
    h += selectCourse();

    h += R"HTML(
<select name="grade">
    <option value="">Not graded</option>
    <option>A</option>
    <option>B</option>
    <option>C</option>
    <option>D</option>
    <option>F</option>
</select>

<button>Save grade</button>
</form>
</section>
</div>
)HTML";

    // Display student records
    h += "<section class='card' style='margin-top:18px'>"
         "<h2>Student records and registered courses</h2>";

    if (students.empty()) {
        h += "<p class='muted'>"
             "No students added yet.</p>";
    } else {
        for (auto& entry : students) {
            Student& s = *entry.second;

            ostringstream g;

            g.setf(ios::fixed);
            g.precision(2);
            g << s.gpa();

            h += "<div style='margin:18px 0'><h3>" +
                 esc(s.first + " " + s.last) +
                 " <span class='pill'>" +
                 esc(s.type()) + "</span></h3>";

            h += "<p>ID: " + esc(s.id) +
                 " · Phone: " + esc(s.phone) +
                 " · Address: " + esc(s.address) +
                 "<br>GPA (graded courses only): <b>" +
                 g.str() + "</b></p>";

            if (s.courses.empty()) {
                h += "<p class='muted'>"
                     "No registered courses.</p>";
            } else {
                h += "<table><tr>"
                     "<th>Registered course</th>"
                     "<th>Grade</th></tr>";

                for (auto& c : s.courses) {
                    h += "<tr><td>" +
                         esc(c.first) +
                         "</td><td>" +
                         esc(c.second.empty()
                             ? "Not graded"
                             : c.second) +
                         "</td></tr>";
                }

                h += "</table>";
            }

            if (s.projectAllowed()) {
                h += "<p>MS Project: " +
                     string(s.project
                         ? "Registered"
                         : "Not registered") +
                     "</p>";
            }

            if (s.dissertationAllowed()) {
                h += "<p>PhD Dissertation: " +
                     string(s.dissertation
                         ? "Registered"
                         : "Not registered") +
                     "</p>";
            }

            h += "</div>"
                 "<hr style='border:0;"
                 "border-top:1px solid #e4e9ef'>";
        }
    }

    h += "</section></main>"
         "<footer>"
         "Local application · Data saved in students.db"
         "</footer>"
         "</body></html>";

    return h;
}

// Process submitted forms
string process(
    const string& path,
    const map<string, string>& p
) {
    string id = get(p, "id");

    // Add student
    if (path == "/add") {
        string t = get(p, "type");

        if (id.empty() ||
            get(p, "first").empty() ||
            get(p, "last").empty()) {
            return "First name, last name and ID are required.";
        }

        if (students.count(id)) {
            return "Student ID already exists.";
        }

        auto s = makeStudent(t);

        s->id = id;
        s->first = get(p, "first");
        s->last = get(p, "last");
        s->phone = get(p, "phone");
        s->address = get(p, "address");

        students[id] = std::move(s);

        save();

        return "Student added successfully.";
    }

    auto it = students.find(id);

    if (it == students.end()) {
        return "Select a valid student.";
    }

    Student& s = *it->second;

    // Register course
    if (path == "/register") {
        string c = get(p, "course");

        if (find(catalog.begin(), catalog.end(), c)
            == catalog.end()) {
            return "Invalid course.";
        }

        if (s.courses.count(c)) {
            return "Course already registered.";
        }

        s.courses[c] = "";

        save();

        return "Course registered for " +
               s.first + " " + s.last +
               " (" + s.id + ").";
    }

    // Register graduate work
    if (path == "/graduate") {
        string w = get(p, "work");

        if (w == "project" && s.projectAllowed()) {
            s.project = true;

            save();

            return "MS project registered.";
        }

        if (w == "dissertation" &&
            s.dissertationAllowed()) {
            s.dissertation = true;

            save();

            return "PhD dissertation registered.";
        }

        return "This student type is not eligible for that registration.";
    }

    // Assign or update grade
    if (path == "/grade") {
        string c = get(p, "course");
        string g = get(p, "grade");

        if (!s.courses.count(c)) {
            return "Register the course before assigning a grade.";
        }

        if (g != "" &&
            g != "A" &&
            g != "B" &&
            g != "C" &&
            g != "D" &&
            g != "F") {
            return "Invalid grade.";
        }

        s.courses[c] = g;

        save();

        return "Grade saved.";
    }

    return "Unknown action.";
}

// Close socket depending on operating system
void closeSocket(Socket s) {
#ifdef _WIN32
    closesocket(s);
#else
    close(s);
#endif
}

// Main program
int main() {

#ifndef _WIN32
    signal(SIGPIPE, SIG_IGN);
#endif

#ifdef _WIN32
    WSADATA w;

    if (WSAStartup(MAKEWORD(2, 2), &w) != 0) {
        cerr << "Winsock initialization failed\n";
        return 1;
    }
#endif

    load();

    Socket server = socket(AF_INET, SOCK_STREAM, 0);

    if (server == INVALID_SOCKET) {
        cerr << "Socket error\n";
        return 1;
    }

    int opt = 1;

    setsockopt(
        server,
        SOL_SOCKET,
        SO_REUSEADDR,
        (char*)&opt,
        sizeof(opt)
    );

    sockaddr_in addr{};

    addr.sin_family = AF_INET;
    addr.sin_port = htons(8765);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    // Explicit global namespace prevents std::bind conflict
    if (::bind(server, (sockaddr*)&addr, sizeof(addr)) < 0 ||
        ::listen(server, 8) < 0) {

        cerr << "Cannot start server on port 8765. "
             << "Is another instance running?\n";

        closeSocket(server);

#ifdef _WIN32
        WSACleanup();
#endif

        return 1;
    }

    cout << "University Management System running at "
         << "http://127.0.0.1:8765\n"
         << "Open this URL in a browser.\n"
         << "Keep this window open.\n"
         << "Press Ctrl+C to stop.\n"
         << flush;

    // Open browser automatically
#ifdef _WIN32
    system("start \"\" http://127.0.0.1:8765");
#elif defined(__APPLE__)
    system("open http://127.0.0.1:8765");
#else
    system("xdg-open http://127.0.0.1:8765 >/dev/null 2>&1");
#endif

    // Handle incoming HTTP requests
    while (true) {
        Socket client = accept(server, nullptr, nullptr);

        if (client == INVALID_SOCKET) {
            continue;
        }

        string req;
        char buf[4096];

        size_t headEnd = string::npos;
        int contentLength = 0;

        while (req.size() < 131072) {
            int n = recv(client, buf, sizeof(buf), 0);

            if (n <= 0) {
                break;
            }

            req.append(buf, n);

            headEnd = req.find("\r\n\r\n");

            if (headEnd != string::npos) {
                string head = req.substr(0, headEnd);
                string lower = head;

                transform(
                    lower.begin(),
                    lower.end(),
                    lower.begin(),
                    [](unsigned char c) {
                        return char(tolower(c));
                    }
                );

                auto pos = lower.find("content-length:");

                if (pos != string::npos) {
                    try {
                        contentLength =
                            stoi(head.substr(pos + 15));
                    } catch (...) {
                        contentLength = -1;
                    }
                }

                if (contentLength < 0 ||
                    contentLength > 65536) {
                    break;
                }

                if (req.size() >=
                    headEnd + 4 + size_t(contentLength)) {
                    break;
                }
            }
        }

        string message;
        string method;
        string path;

        istringstream first(req);

        first >> method >> path;

        // Process POST requests
        if (method == "POST" &&
            headEnd != string::npos &&
            contentLength >= 0 &&
            contentLength <= 65536 &&
            req.size() >=
                headEnd + 4 + size_t(contentLength)) {

            auto p = params(
                req.substr(headEnd + 4, contentLength)
            );

            message = process(path, p);
        }

        // Generate HTTP response
        string body = page(message);

        string response =
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/html; charset=utf-8\r\n"
            "Cache-Control: no-store\r\n"
            "Content-Length: " +
            to_string(body.size()) +
            "\r\nConnection: close\r\n\r\n" +
            body;

        size_t sent = 0;

        while (sent < response.size()) {
            int n = send(
                client,
                response.data() + sent,
                (int)min<size_t>(
                    16384,
                    response.size() - sent
                ),
                0
            );

            if (n <= 0) {
                break;
            }

            sent += n;
        }

        closeSocket(client);
    }

    closeSocket(server);

#ifdef _WIN32
    WSACleanup();
#endif

    return 0;
}