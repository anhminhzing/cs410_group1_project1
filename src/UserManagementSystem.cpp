#include "UserManagementSystem.h"

#include "Admin.h"

#include <iostream>

using namespace std;

UserManagementSystem::UserManagementSystem() {
}

// Destructor
UserManagementSystem::~UserManagementSystem() = default;

User* UserManagementSystem::getUser(
    const string& userID
) {
    auto it = users.find(userID);

    if (it != users.end()) {
        return it->second.get();
    }

    return nullptr;
}

std::unordered_map<std::string, std::unique_ptr<User>>&
UserManagementSystem::getUsers() {
    return users;
}

bool UserManagementSystem::addUser(std::unique_ptr<User> user) {
    if (!user) {
        return false;
    }
    string userID = user->getUserID();
    if (users.find(userID) != users.end()) {
        cout << "User ID already exists." << endl;
        return false;
    }
    users[userID] = std::move(user);
    return true;
}

bool UserManagementSystem::deleteUser
    (const string& userID) {
    auto it = users.find(userID);

    if (it == users.end()) {
        return false;
    }

    users.erase(it);
    return true;
}

bool UserManagementSystem::userExists(
    const string& userID
) const {
    return users.find(userID) != users.end();
}

bool UserManagementSystem::isAdmin(
    const string& userID
) {
    User* user = getUser(userID);

    if (user == nullptr) {
        return false;
    }

    return dynamic_cast<Admin*>(user) != nullptr;
}
