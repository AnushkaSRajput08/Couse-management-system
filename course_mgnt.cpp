#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <limits>
#include <sstream>
using namespace std;

void clearScreen();
void pauseScreen();

// --- Admin Authentication Class ---
class AdminAuth {
private:
    string adminFile = "admin.txt";

public:
    bool authenticate(string& activeUser) {
        ensureAdminFile();

        for (int attempt = 1; attempt <= 3; ++attempt) {
            clearScreen();
            string username, password;
            cout << "\n=== ADMIN LOGIN (" << attempt << "/3) ===" << endl;

            cout << "Username: ";
            getline(cin >> ws, username);
            cout << "Password: ";
            getline(cin, password);

            if (credentialsMatch(username, password)) {
                activeUser = username;
                return true;
            }

            cout << "Invalid credentials! Attempts left: " << (3 - attempt) << endl;
            if (attempt < 3) {
                pauseScreen();
            }
        }
        return false;
    }

    void addAdmin() {
        ensureAdminFile();
        string username, password;

        cout << "\n=== ADD NEW ADMIN ===" << endl;
        cout << "Enter new admin username: ";
        getline(cin >> ws, username);
        cout << "Enter new admin password: ";
        getline(cin, password);

        if (username.empty() || password.empty()) {
            cout << "Username and password cannot be empty!" << endl;
            return;
        }

        if (credentialsMatch(username, password, false)) {
            cout << "Admin already exists!" << endl;
            return;
        }

        ofstream fout(adminFile, ios::app);
        if (!fout.is_open()) {
            cout << "Error: Cannot open admin file!" << endl;
            return;
        }

        fout << username << " " << password << endl;
        fout.close();
        cout << "Admin '" << username << "' added successfully!" << endl;
    }

    void deleteAdmin(const string& activeUser) {
        ensureAdminFile();
        cout << "\n=== DELETE ADMIN ===" << endl;
        string username;
        cout << "Enter admin username to delete: ";
        getline(cin >> ws, username);

        if (username.empty()) {
            cout << "Username cannot be empty!" << endl;
            return;
        }

        vector<pair<string,string>> admins = readAdmins();
        if (admins.empty()) {
            cout << "No admin records found!" << endl;
            return;
        }

        auto it = find_if(admins.begin(), admins.end(),
                          [&](const auto& entry){ return entry.first == username; });
        if (it == admins.end()) {
            cout << "Admin not found!" << endl;
            return;
        }

        if (admins.size() == 1) {
            cout << "Cannot delete the only admin account!" << endl;
            return;
        }

        if (username == activeUser) {
            cout << "Cannot delete the currently logged-in admin." << endl;
            return;
        }

        admins.erase(it);
        writeAdmins(admins);
        cout << "Admin '" << username << "' deleted successfully!" << endl;
    }

private:
    void ensureAdminFile() {
        ifstream file(adminFile);
        if (file.is_open()) {
            file.close();
            return;
        }
        createDefaultAdmin();
    }

    bool credentialsMatch(const string& username, const string& password, bool fullMatch = true) {
        ifstream file(adminFile);
        if (!file.is_open()) return false;

        string storedUsername, storedPassword;
        while (file >> storedUsername >> storedPassword) {
            if (storedUsername == username && storedPassword == password) {
                file.close();
                return true;
            }
            if (!fullMatch && storedUsername == username) {
                file.close();
                return true;
            }
        }
        file.close();
        return false;
    }

    vector<pair<string,string>> readAdmins() {
        vector<pair<string,string>> admins;
        ifstream file(adminFile);
        string user, pass;
        while (file >> user >> pass) {
            admins.emplace_back(user, pass);
        }
        return admins;
    }

    void writeAdmins(const vector<pair<string,string>>& admins) {
        ofstream file(adminFile, ios::trunc);
        for (const auto& entry : admins) {
            file << entry.first << " " << entry.second << endl;
        }
    }

    void createDefaultAdmin() {
        ofstream file(adminFile);
        file << "admin admin123" << endl;
        file.close();
        cout << "Default admin created (username: admin, password: admin123)" << endl;
    }
};

// --- Course Class ---
class Course {
private:
    string courseFile = "courses.txt";

public:
    int courseID;
    string courseName;
    int creditHours;
    string instructor;
    int maxStudents;
    int enrolledStudents;

    void addCourse() {
        ofstream fout(courseFile, ios::app);
        if (!fout.is_open()) {
            cout << "Error: Cannot open courses file!" << endl;
            return;
        }

        cout << "\n=== ADD NEW COURSE ===" << endl;
        cout << "Enter Course ID: ";
        cin >> courseID;
        cin.ignore();

        if (courseExists(courseID)) {
            cout << "Error: Course ID already exists!" << endl;
            fout.close();
            return;
        }

        cout << "Enter Course Name: ";
        getline(cin, courseName);
        cout << "Enter Credit Hours: ";
        cin >> creditHours;
        cin.ignore();
        cout << "Enter Instructor Name: ";
        getline(cin, instructor);
        cout << "Enter Maximum Students: ";
        cin >> maxStudents;
        enrolledStudents = 0;

        fout << courseID << "|" << courseName << "|" << creditHours << "|"
             << instructor << "|" << maxStudents << "|" << enrolledStudents << "\n";
        fout.close();
        cout << "✓ Course added successfully!" << endl;
    }

    void viewCourses() {
        ifstream fin(courseFile);
        if (!fin.is_open()) {
            cout << "No courses found!" << endl;
            return;
        }

        string line;
        cout << "\n=== AVAILABLE COURSES ===" << endl;
        cout << left << setw(8) << "ID" << setw(25) << "Course Name"
             << setw(8) << "Credits" << setw(20) << "Instructor"
             << setw(8) << "Enrolled" << setw(8) << "Max" << endl;
        cout << string(80, '-') << endl;

        while (getline(fin, line)) {
            vector<string> parts = split(line, '|');
            if (parts.size() >= 6) {
                cout << left << setw(8) << parts[0] << setw(25) << parts[1]
                     << setw(8) << parts[2] << setw(20) << parts[3]
                     << setw(8) << parts[5] << setw(8) << parts[4] << endl;
            }
        }
        fin.close();
    }

    void searchCourse() {
        int searchID;
        cout << "Enter Course ID to search: ";
        cin >> searchID;

        ifstream fin(courseFile);
        if (!fin.is_open()) {
            cout << "No courses found!" << endl;
            return;
        }

        string line;
        bool found = false;
        while (getline(fin, line)) {
            vector<string> parts = split(line, '|');
            if (parts.size() >= 6 && stoi(parts[0]) == searchID) {
                cout << "\n=== COURSE DETAILS ===" << endl;
                cout << "Course ID: " << parts[0] << endl;
                cout << "Course Name: " << parts[1] << endl;
                cout << "Credit Hours: " << parts[2] << endl;
                cout << "Instructor: " << parts[3] << endl;
                cout << "Maximum Students: " << parts[4] << endl;
                cout << "Enrolled Students: " << parts[5] << endl;
                found = true;
                break;
            }
        }
        fin.close();

        if (!found) {
            cout << "Course not found!" << endl;
        }
    }

    void deleteCourse() {
        int deleteID;
        cout << "Enter Course ID to delete: ";
        cin >> deleteID;

        ifstream fin(courseFile);
        if (!fin.is_open()) {
            cout << "No courses found!" << endl;
            return;
        }

        vector<string> lines;
        string line;
        bool found = false;

        while (getline(fin, line)) {
            vector<string> parts = split(line, '|');
            if (parts.size() >= 6 && stoi(parts[0]) == deleteID) {
                found = true;
                cout << "Course '" << parts[1] << "' deleted successfully!" << endl;
            } else {
                lines.push_back(line);
            }
        }
        fin.close();

        if (!found) {
            cout << "Course not found!" << endl;
            return;
        }

        ofstream fout(courseFile);
        for (const string& l : lines) {
            fout << l << endl;
        }
        fout.close();
    }

    bool courseExists(int id) {
        ifstream fin(courseFile);
        if (!fin.is_open()) return false;

        string line;
        while (getline(fin, line)) {
            vector<string> parts = split(line, '|');
            if (parts.size() >= 6 && stoi(parts[0]) == id) {
                fin.close();
                return true;
            }
        }
        fin.close();
        return false;
    }

    void updateEnrollment(int courseId, int change) {
        ifstream fin(courseFile);
        if (!fin.is_open()) return;

        vector<string> lines;
        string line;

        while (getline(fin, line)) {
            vector<string> parts = split(line, '|');
            if (parts.size() >= 6 && stoi(parts[0]) == courseId) {
                int enrolled = stoi(parts[5]) + change;
                enrolled = max(0, enrolled);
                parts[5] = to_string(enrolled);
                line = parts[0];
                for (size_t i = 1; i < parts.size(); ++i) {
                    line += "|" + parts[i];
                }
            }
            lines.push_back(line);
        }
        fin.close();

        ofstream fout(courseFile);
        for (const string& l : lines) {
            fout << l << endl;
        }
        fout.close();
    }

private:
    vector<string> split(const string& str, char delimiter) {
        vector<string> tokens;
        stringstream ss(str);
        string token;
        while (getline(ss, token, delimiter)) {
            tokens.push_back(token);
        }
        return tokens;
    }
};

// --- Student Class ---
class Student {
private:
    string studentFile = "students.txt";

public:
    int studentID;
    string name;
    string department;
    string email;
    string phone;

    void addStudent() {
        ofstream fout(studentFile, ios::app);
        if (!fout.is_open()) {
            cout << "Error: Cannot open students file!" << endl;
            return;
        }

        cout << "\n=== ADD NEW STUDENT ===" << endl;
        cout << "Enter Student ID: ";
        cin >> studentID;
        cin.ignore();

        if (studentExists(studentID)) {
            cout << "Error: Student ID already exists!" << endl;
            fout.close();
            return;
        }

        cout << "Enter Student Name: ";
        getline(cin, name);
        cout << "Enter Department: ";
        getline(cin, department);
        cout << "Enter Email: ";
        getline(cin, email);
        cout << "Enter Phone: ";
        getline(cin, phone);

        fout << studentID << "|" << name << "|" << department << "|"
             << email << "|" << phone << "\n";
        fout.close();
        cout << "✓ Student added successfully!" << endl;
    }

    void viewStudents() {
        ifstream fin(studentFile);
        if (!fin.is_open()) {
            cout << "No students found!" << endl;
            return;
        }

        string line;
        cout << "\n=== REGISTERED STUDENTS ===" << endl;
        cout << left << setw(8) << "ID" << setw(25) << "Name"
             << setw(15) << "Department" << setw(25) << "Email"
             << setw(15) << "Phone" << endl;
        cout << string(90, '-') << endl;

        while (getline(fin, line)) {
            vector<string> parts = split(line, '|');
            if (parts.size() >= 5) {
                cout << left << setw(8) << parts[0] << setw(25) << parts[1]
                     << setw(15) << parts[2] << setw(25) << parts[3]
                     << setw(15) << parts[4] << endl;
            }
        }
        fin.close();
    }

    void searchStudent() {
        int searchID;
        cout << "Enter Student ID to search: ";
        cin >> searchID;

        ifstream fin(studentFile);
        if (!fin.is_open()) {
            cout << "No students found!" << endl;
            return;
        }

        string line;
        bool found = false;
        while (getline(fin, line)) {
            vector<string> parts = split(line, '|');
            if (parts.size() >= 5 && stoi(parts[0]) == searchID) {
                cout << "\n=== STUDENT DETAILS ===" << endl;
                cout << "Student ID: " << parts[0] << endl;
                cout << "Name: " << parts[1] << endl;
                cout << "Department: " << parts[2] << endl;
                cout << "Email: " << parts[3] << endl;
                cout << "Phone: " << parts[4] << endl;
                found = true;
                break;
            }
        }
        fin.close();

        if (!found) {
            cout << "Student not found!" << endl;
        }
    }

    void deleteStudent() {
        int deleteID;
        cout << "Enter Student ID to delete: ";
        cin >> deleteID;

        ifstream fin(studentFile);
        if (!fin.is_open()) {
            cout << "No students found!" << endl;
            return;
        }

        vector<string> lines;
        string line;
        bool found = false;

        while (getline(fin, line)) {
            vector<string> parts = split(line, '|');
            if (parts.size() >= 5 && stoi(parts[0]) == deleteID) {
                found = true;
                cout << "Student '" << parts[1] << "' deleted successfully!" << endl;
            } else {
                lines.push_back(line);
            }
        }
        fin.close();

        if (!found) {
            cout << "Student not found!" << endl;
            return;
        }

        ofstream fout(studentFile);
        for (const string& l : lines) {
            fout << l << endl;
        }
        fout.close();
    }

    bool studentExists(int id) {
        ifstream fin(studentFile);
        if (!fin.is_open()) return false;

        string line;
        while (getline(fin, line)) {
            vector<string> parts = split(line, '|');
            if (parts.size() >= 5 && stoi(parts[0]) == id) {
                fin.close();
                return true;
            }
        }
        fin.close();
        return false;
    }

private:
    vector<string> split(const string& str, char delimiter) {
        vector<string> tokens;
        stringstream ss(str);
        string token;
        while (getline(ss, token, delimiter)) {
            tokens.push_back(token);
        }
        return tokens;
    }
};

// --- Registration Class ---
class Registration {
private:
    string registrationFile = "registrations.txt";

public:
    int studentID;
    int courseID;

    void registerCourse() {
        cout << "\n=== COURSE REGISTRATION ===" << endl;
        cout << "Enter Student ID: ";
        cin >> studentID;
        cout << "Enter Course ID: ";
        cin >> courseID;

        Student s;
        if (!s.studentExists(studentID)) {
            cout << "Error: Student not found!" << endl;
            return;
        }

        Course c;
        if (!c.courseExists(courseID)) {
            cout << "Error: Course not found!" << endl;
            return;
        }

        if (isAlreadyRegistered(studentID, courseID)) {
            cout << "Error: Student is already registered for this course!" << endl;
            return;
        }

        if (!checkCourseCapacity(courseID)) {
            cout << "Error: Course is full!" << endl;
            return;
        }

        ofstream fout(registrationFile, ios::app);
        if (!fout.is_open()) {
            cout << "Error: Cannot open registrations file!" << endl;
            return;
        }

        fout << studentID << "|" << courseID << "\n";
        fout.close();

        c.updateEnrollment(courseID, 1);

        cout << "✓ Course registered successfully!" << endl;
    }

    void viewRegistrations() {
        ifstream fin(registrationFile);
        if (!fin.is_open()) {
            cout << "No registrations found!" << endl;
            return;
        }

        string line;
        cout << "\n=== COURSE REGISTRATIONS ===" << endl;
        cout << left << setw(12) << "Student ID" << setw(12) << "Course ID" << endl;
        cout << string(25, '-') << endl;

        while (getline(fin, line)) {
            vector<string> parts = split(line, '|');
            if (parts.size() >= 2) {
                cout << left << setw(12) << parts[0] << setw(12) << parts[1] << endl;
            }
        }
        fin.close();
    }

    void viewStudentCourses() {
        int targetStudentID;
        cout << "Enter Student ID to view courses: ";
        cin >> targetStudentID;

        ifstream fin(registrationFile);
        if (!fin.is_open()) {
            cout << "No registrations found!" << endl;
            return;
        }

        string line;
        vector<int> courseIDs;
        while (getline(fin, line)) {
            vector<string> parts = split(line, '|');
            if (parts.size() >= 2 && stoi(parts[0]) == targetStudentID) {
                courseIDs.push_back(stoi(parts[1]));
            }
        }
        fin.close();

        if (courseIDs.empty()) {
            cout << "No courses found for this student!" << endl;
            return;
        }

        cout << "\n=== STUDENT COURSES ===" << endl;
        for (int course : courseIDs) {
            displayCourseBrief(course);
            cout << string(40, '-') << endl;
        }
    }

    void dropCourse() {
        int targetStudentID, targetCourseID;
        cout << "Enter Student ID: ";
        cin >> targetStudentID;
        cout << "Enter Course ID to drop: ";
        cin >> targetCourseID;

        ifstream fin(registrationFile);
        if (!fin.is_open()) {
            cout << "No registrations found!" << endl;
            return;
        }

        vector<string> lines;
        string line;
        bool found = false;

        while (getline(fin, line)) {
            vector<string> parts = split(line, '|');
            if (parts.size() >= 2 && stoi(parts[0]) == targetStudentID && stoi(parts[1]) == targetCourseID) {
                found = true;
                cout << "Course dropped successfully!" << endl;
            } else {
                lines.push_back(line);
            }
        }
        fin.close();

        if (!found) {
            cout << "Registration not found!" << endl;
            return;
        }

        ofstream fout(registrationFile);
        for (const string& l : lines) {
            fout << l << endl;
        }
        fout.close();

        Course c;
        c.updateEnrollment(targetCourseID, -1);
    }

    bool isAlreadyRegistered(int sid, int cid) {
        ifstream fin(registrationFile);
        if (!fin.is_open()) return false;

        string line;
        while (getline(fin, line)) {
            vector<string> parts = split(line, '|');
            if (parts.size() >= 2 && stoi(parts[0]) == sid && stoi(parts[1]) == cid) {
                fin.close();
                return true;
            }
        }
        fin.close();
        return false;
    }

    bool checkCourseCapacity(int cid) {
        ifstream fin("courses.txt");
        if (!fin.is_open()) return false;

        string line;
        while (getline(fin, line)) {
            vector<string> parts = split(line, '|');
            if (parts.size() >= 6 && stoi(parts[0]) == cid) {
                int enrolled = stoi(parts[5]);
                int maxStudents = stoi(parts[4]);
                fin.close();
                return enrolled < maxStudents;
            }
        }
        fin.close();
        return false;
    }

private:
    void displayCourseBrief(int cid) {
        ifstream fin("courses.txt");
        if (!fin.is_open()) return;

        string line;
        while (getline(fin, line)) {
            vector<string> parts = split(line, '|');
            if (parts.size() >= 6 && stoi(parts[0]) == cid) {
                cout << "Course ID: " << parts[0] << endl;
                cout << "Name: " << parts[1] << endl;
                cout << "Instructor: " << parts[3] << endl;
                cout << "Credits: " << parts[2] << endl;
                cout << "Enrolled: " << parts[5] << "/" << parts[4] << endl;
                break;
            }
        }
        fin.close();
    }

    vector<string> split(const string& str, char delimiter) {
        vector<string> tokens;
        stringstream ss(str);
        string token;
        while (getline(ss, token, delimiter)) {
            tokens.push_back(token);
        }
        return tokens;
    }
};

// --- Main Menu Functions ---
void displayMainMenu() {
    cout << "\n" << string(50, '=') << endl;
    cout << "        COURSE MANAGEMENT SYSTEM" << endl;
    cout << string(50, '=') << endl;
    cout << "1.  Add Course" << endl;
    cout << "2.  View All Courses" << endl;
    cout << "3.  Search Course" << endl;
    cout << "4.  Delete Course" << endl;
    cout << "5.  Add Student" << endl;
    cout << "6.  View All Students" << endl;
    cout << "7.  Search Student" << endl;
    cout << "8.  Delete Student" << endl;
    cout << "9.  Register Student in Course" << endl;
    cout << "10. View All Registrations" << endl;
    cout << "11. View Student Courses" << endl;
    cout << "12. Drop Course" << endl;
    cout << "13. Add Admin Account" << endl;
    cout << "14. Delete Admin Account" << endl;
    cout << "15. Exit" << endl;
    cout << string(50, '=') << endl;
    cout << "Enter your choice: ";
}

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pauseScreen() {
    cout << "\nPress Enter to continue...";
    if (cin.rdbuf()->in_avail() > 0) {
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
    cin.get();
}

// --- Main Function ---
int main() {
    AdminAuth auth;
    Course c;
    Student s;
    Registration r;
    int choice;
    string activeAdmin;

    if (!auth.authenticate(activeAdmin)) {
        cout << "Access denied! Invalid credentials." << endl;
        return 0;
    }

    cout << "Welcome to Course Management System!" << endl;
    pauseScreen();

    do {
        clearScreen();
        displayMainMenu();
        cin >> choice;

        switch (choice) {
            case 1:
                c.addCourse();
                pauseScreen();
                break;
            case 2:
                c.viewCourses();
                pauseScreen();
                break;
            case 3:
                c.searchCourse();
                pauseScreen();
                break;
            case 4:
                c.deleteCourse();
                pauseScreen();
                break;
            case 5:
                s.addStudent();
                pauseScreen();
                break;
            case 6:
                s.viewStudents();
                pauseScreen();
                break;
            case 7:
                s.searchStudent();
                pauseScreen();
                break;
            case 8:
                s.deleteStudent();
                pauseScreen();
                break;
            case 9:
                r.registerCourse();
                pauseScreen();
                break;
            case 10:
                r.viewRegistrations();
                pauseScreen();
                break;
            case 11:
                r.viewStudentCourses();
                pauseScreen();
                break;
            case 12:
                r.dropCourse();
                pauseScreen();
                break;
            case 13:
                auth.addAdmin();
                pauseScreen();
                break;
            case 14:
                auth.deleteAdmin(activeAdmin);
                pauseScreen();
                break;
            case 15:
                cout << "Thank you for using Course Management System!" << endl;
                break;
            default:
                cout << "Invalid choice! Please try again." << endl;
                pauseScreen();
        }
    } while (choice != 15);

    return 0;
}