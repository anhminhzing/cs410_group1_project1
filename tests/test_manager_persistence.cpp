// Room and user changes made through the managers are saved to their files,
// and a failed save leaves memory unchanged.
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <memory>
#include "FileHandler.h"
#include "ReservationManagementSystem.h"
#include "UserManagementSystem.h"
using namespace std;

namespace {
void testRooms(const filesystem::path& directory) {
    const string roomPath = (directory / "rooms.txt").string();
    { ofstream file(roomPath); file << "R101,Classroom,30,Library,1\n"; }

    ReservationManagementSystem system;
    assert(system.loadRooms(roomPath));
    assert(system.getRooms().size() == 1);
    assert(system.findRoom("R101") != nullptr);
    assert(system.findRoom("NOPE") == nullptr);

    // Add, duplicate add, update and update of a missing room.
    assert(system.addRoom(Room("R102", RoomType::STUDY_ROOM, 10, "Campus Center", true)));
    assert(!system.addRoom(Room("R102", RoomType::STUDY_ROOM, 99, "Elsewhere", true)));
    assert(system.updateRoom(Room("R101", RoomType::MEETING_ROOM, 12, "Library", false)));
    assert(!system.updateRoom(Room("NOPE", RoomType::CLASSROOM, 5, "Nowhere", true)));

    const auto saved = FileHandler::loadRooms(roomPath);
    assert(saved.size() == 2);
    assert(saved[0].getRoomID() == "R101");          // saved sorted by ID
    assert(saved[0].getMaxCapacity() == 12);
    assert(!saved[0].isAvailable());
    assert(saved[1].getRoomID() == "R102");

    // A room used by a reservation cannot be removed; an unused one can.
    const string resPath = (directory / "reservations.txt").string();
    assert(system.loadReservations(resPath));
    const auto start = chrono::time_point_cast<chrono::seconds>(
        chrono::system_clock::now()) + chrono::hours(24);
    assert(system.updateRoom(Room("R101", RoomType::MEETING_ROOM, 12, "Library", true)));
    assert(system.createReservation("R101", "S001", start, start + chrono::hours(1)));
    assert(!system.removeRoom("R101"));
    assert(system.removeRoom("R102"));
    assert(FileHandler::loadRooms(roomPath).size() == 1);

    // Failed save: nothing changes in memory.
    filesystem::create_directory(roomPath + ".tmp");
    assert(!system.addRoom(Room("R103", RoomType::CLASSROOM, 20, "Hall", true)));
    assert(system.findRoom("R103") == nullptr);
    assert(!system.updateRoom(Room("R101", RoomType::CLASSROOM, 99, "Hall", true)));
    assert(system.findRoom("R101")->getMaxCapacity() == 12);
    filesystem::remove(roomPath + ".tmp");
}

void testUsers(const filesystem::path& directory) {
    const string userPath = (directory / "users.txt").string();
    { ofstream file(userPath); file << "Admin,A001,Alice,alice@uni.edu,Main Office\n"; }

    UserManagementSystem users;
    ReservationManagementSystem reservations;
    assert(users.loadUsers(userPath));
    assert(users.isAdmin("A001"));

    assert(users.addUser(make_unique<Student>("S001", "Sam", "sam@uni.edu", "CS")));
    assert(!users.addUser(make_unique<Student>("S001", "Dup", "dup@uni.edu", "CS")));
    assert(users.updateUser(make_unique<Staff>("S001", "Sam", "sam@uni.edu", "IT")));
    assert(!users.updateUser(make_unique<Staff>("NOPE", "X", "x@uni.edu", "IT")));

    UserManagementSystem reloaded;
    assert(reloaded.loadUsers(userPath));
    assert(reloaded.getUsers().size() == 2);
    assert(reloaded.getUser("S001")->getUserType() == "Staff");

    assert(users.deleteUser("S001", reservations));
    assert(!users.deleteUser("S001", reservations));
    UserManagementSystem afterDelete;
    assert(afterDelete.loadUsers(userPath));
    assert(!afterDelete.userExists("S001"));

    // Failed save: add, update and delete are all undone.
    filesystem::create_directory(userPath + ".tmp");
    assert(!users.addUser(make_unique<Student>("S002", "Kim", "kim@uni.edu", "Math")));
    assert(!users.userExists("S002"));
    assert(!users.updateUser(make_unique<Staff>("A001", "Alice", "alice@uni.edu", "IT")));
    assert(users.isAdmin("A001"));
    assert(!users.deleteUser("A001", reservations));
    assert(users.userExists("A001"));
    filesystem::remove(userPath + ".tmp");
}
// Deleting a user removes all of their reservations from memory and the file.
void testDeleteUserReservations(const filesystem::path& directory) {
    const string userPath = (directory / "delete_users.txt").string();
    const string resPath = (directory / "delete_reservations.txt").string();
    { ofstream file(userPath);
      file << "Admin,A001,Alice,alice@uni.edu,Main Office\n"
           << "Student,S001,Sam,sam@uni.edu,CS\n"
           << "Student,S002,Kim,kim@uni.edu,Math\n"; }

    UserManagementSystem users;
    assert(users.loadUsers(userPath));
    ReservationManagementSystem reservations;
    assert(reservations.addRoom(Room("R101", RoomType::CLASSROOM, 30, "Library", true)));
    assert(reservations.loadReservations(resPath));

    const auto start = chrono::time_point_cast<chrono::seconds>(
        chrono::system_clock::now()) + chrono::hours(24);
    const auto hour = chrono::hours(1);
    assert(reservations.createReservation("R101", "S001", start, start + hour));            // RES_1
    assert(reservations.createReservation("R101", "S001", start + hour, start + 2 * hour)); // RES_2
    assert(reservations.cancelReservation("RES_2"));
    assert(reservations.createReservation("R101", "S002", start + 2 * hour, start + 3 * hour)); // RES_3
    assert(!reservations.isRoomAvailable("R101", start, start + hour));

    // Failed reservation save: neither the reservations nor the user change.
    filesystem::create_directory(resPath + ".tmp");
    assert(!users.deleteUser("S001", reservations));
    assert(users.userExists("S001"));
    assert(reservations.getReservations().size() == 3);
    filesystem::remove(resPath + ".tmp");

    // Deleting a user with no reservations still works.
    assert(users.deleteUser("A001", reservations)); // A001 has no reservations
    assert(!users.userExists("A001"));

    // Real delete: S001's Confirmed and Cancelled records are both removed.
    assert(users.deleteUser("S001", reservations));
    assert(!users.userExists("S001"));
    assert(reservations.getReservations().size() == 1);
    assert(reservations.getReservations().count("RES_3") == 1);
    assert(reservations.isRoomAvailable("R101", start, start + hour)); // slot is free again
    assert(!reservations.isRoomAvailable("R101", start + 2 * hour, start + 3 * hour));

    // After a restart, nothing points at the deleted user.
    unordered_map<string, Reservation> saved;
    assert(FileHandler::loadReservations(resPath, saved));
    assert(saved.size() == 1);
    for (const auto& entry : saved) assert(entry.second.getOwnerID() != "S001");
    UserManagementSystem reloaded;
    assert(reloaded.loadUsers(userPath));
    assert(!reloaded.userExists("S001"));
    assert(reloaded.userExists("S002"));
}
} // namespace

int main() {
    const auto directory = filesystem::temp_directory_path() /
        ("cs410-managers-" + to_string(chrono::steady_clock::now().time_since_epoch().count()));
    filesystem::create_directory(directory);
    testRooms(directory);
    testUsers(directory);
    testDeleteUserReservations(directory);
    filesystem::remove_all(directory);
    return 0;
}
