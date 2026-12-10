#ifndef USER_MANAGEMENT_SYSTEM_H
#define USER_MANAGEMENT_SYSTEM_H

#include <memory>
#include <string>
#include <unordered_map>

#include "User.h"
using namespace std;

class ReservationManagementSystem;

class UserManagementSystem {
private:
    std::unordered_map<std::string, std::unique_ptr<User>> users;
    std::string userFile;

    // Save users to userFile (if one was loaded). Prints a message on failure.
    bool saveChanges() const;

public:
    UserManagementSystem();

    // Load users and enable automatic saves of account changes.
    bool loadUsers(const std::string& filename);

    ~UserManagementSystem();

    // Get one user by ID
    User* getUser(const std::string& userID);

    // Access all users
    std::unordered_map<std::string, std::unique_ptr<User>>& getUsers();

    // User management. Changes are saved to the user file (if one was
    // loaded); if saving fails, the change is undone and false is returned.
    bool addUser(std::unique_ptr<User> user);     // false if the ID exists

    bool updateUser(std::unique_ptr<User> user);  // false if the ID is missing

    // Deletes the user's reservations first (saved), then the user (saved).
    // Returns false if the user does not exist or either save fails.
    bool deleteUser(const string& userID, ReservationManagementSystem& reservations);

    bool userExists(const string& userID) const;

    // Check whether a user is an Admin
    bool isAdmin(const string& userID);
};

#endif
