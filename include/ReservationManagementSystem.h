//
// Created by ernie on 10/13/26.
//

#ifndef CS410_GROUP1_RESERVATIONMANAGEMENTSYSTEM_H
#define CS410_GROUP1_RESERVATIONMANAGEMENTSYSTEM_H
#include <string>
#include <unordered_map>
#include <vector>
#include <chrono>

#include "Reservation.h"
#include "User.h"
#include "Room.h"
using namespace std;

class ReservationManagementSystem {
private:
    unordered_map<string, Room> rooms;
    unordered_map<string, Reservation> reservations;

    unordered_map<string, vector<string>> roomReservations;

    string timeFormat(std::chrono::system_clock::time_point tp) const;

    size_t nextReservationId;
    string reservationFile;
    string roomFile;
    bool saveChanges(const unordered_map<string, Reservation>& updated) const;
    bool saveRoomChanges(const unordered_map<string, Room>& updated) const;

public:
    ReservationManagementSystem();
    // Load rooms and enable automatic saves of room changes.
    // Call this before loadReservations, which checks that every room exists.
    bool loadRooms(const string& filename);
    // Load saved records, rebuild room indexes, and enable automatic saves.
    bool loadReservations(const string& filename);

    bool isRoomAvailable(const string &roomID, chrono::system_clock::time_point reqStart, chrono::system_clock::time_point
                         reqEnd);
    bool createReservation(const string roomID, const string userID, chrono::system_clock::time_point startTime, chrono::system_clock::time_point endTime);
    bool cancelReservation(const string& reservationID);
    bool deleteReservation(const string& reservationID);

    const unordered_map<string, Reservation>& getReservations() const {
        return reservations;
    }

    // Room changes are saved to the room file (if one was loaded) before
    // they are applied. Each returns false and changes nothing on failure.
    bool addRoom(const Room& room);       // false if the ID already exists
    bool updateRoom(const Room& room);    // false if the ID does not exist
    bool removeRoom(const string& roomID); // false if reservations use it

    const Room* findRoom(const string& roomID) const;
    vector<Room> getRooms() const;        // sorted by room ID

    vector<Room> getAvailableRooms(
        int requiredCapacity,
        chrono::system_clock::time_point reqStart,
        chrono::system_clock::time_point reqEnd
    );

    // Delete every reservation owned by userID (any status) and save.
    // Returns false and changes nothing if saving fails.
    bool deleteReservationsByUserID(const string& userID);

    void viewReservation(const string& resID) const;
    void viewAllReservations() const;



};
#endif //CS410_GROUP1_RESERVATIONMANAGEMENTSYSTEM_H
