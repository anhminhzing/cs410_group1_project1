#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>

#include "Room.h"
#include "User.h"
#include "Student.h"
#include "Staff.h"
#include "Admin.h"
#include "Reservation.h"


using namespace std;

class FileHandler {
public:
    static bool loadReservations(const string& filename,
        unordered_map<string, Reservation>& reservations);
    static bool saveReservations(const string& filename,
        const unordered_map<string, Reservation>& reservations);

    static std::vector<Room> loadRooms(const string& filename);

    static bool saveRooms(
        const string& filename,
        const vector<Room>& rooms);
    
    // User file functions
    static bool loadUsers(
        const string& filename,
        std::unordered_map<std::string, std::unique_ptr<User>> &users
    );

    static bool saveUsers(
    const string& filename,
    const unordered_map<string, unique_ptr<User>>& users
    );
};

#endif
