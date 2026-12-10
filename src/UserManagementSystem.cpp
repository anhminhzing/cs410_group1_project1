#include "UserManagementSystem.h"

#include "Admin.h"
#include "FileHandler.h"
#include "ReservationManagementSystem.h"

#include <iostream>

using namespace std;

UserManagementSystem::UserManagementSystem() {
}

// Destructor
UserManagementSystem::~UserManagementSystem() = default;

bool UserManagementSystem::saveChanges() const {
    if (userFile.empty() || FileHandler::saveUsers(userFile, users)) {
        return true;
    }
    cout << "Could not save users. No account changes were applied." << endl;
    return false;
}

bool UserManagementSystem::loadUsers(const string& filename) {
    unordered_map<string, unique_ptr<User>> loaded;
    if (!FileHandler::loadUsers(filename, loaded)) {
        return false;
    }
    users.swap(loaded);
    userFile = filename;
    return true;
}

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
    if (!saveChanges()) {
        users.erase(userID);
        return false;
    }
    return true;
}

bool UserManagementSystem::updateUser(std::unique_ptr<User> user) {
    if (!user) {
        return false;
    }
    auto it = users.find(user->getUserID());
    if (it == users.end()) {
        return false;
    }
    unique_ptr<User> previous = std::move(it->second);
    it->second = std::move(user);
    if (!saveChanges()) {
        it->second = std::move(previous);
        return false;
    }
    return true;
}

bool UserManagementSystem::deleteUser
    (const string& userID, ReservationManagementSystem& reservations) {
    auto it = users.find(userID);

    if (it == users.end()) {
        return false;
    }

    // Remove reservations first, so a failure can never leave reservations
    // pointing at a user who no longer exists.
    if (!reservations.deleteReservationsByUserID(userID)) {
        return false;
    }

    unique_ptr<User> removed = std::move(it->second);
    users.erase(it);
    if (!saveChanges()) {
        users[userID] = std::move(removed);
        return false;
    }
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
