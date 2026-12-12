/*
 * batcheck - a simple c++
 * utility program for notifying i3
 * users when their battery drains
 * below a certain percentage,
 * utilising dunst, with i3 in mind.
 *
 * intentional use as background service
 * initated in the i3 config.
 *
 * 2026, december 12. azsimuth
 * TODO: fix potential edge-cases with BAT1, BATT, and whatever might he
 * TODO: Resolve charging status as a string which may have more statuses than
 *       the one I checked against.
 */

#include <fstream>
#include <iostream>
#include <sstream>
#include <unistd.h>
#include <cstdio>
#include <glob.h>

constexpr int low_battery_below = 20;
constexpr int critical_battery_below = 5;
constexpr int wait_time = 2 * 60; // two-minutes

std::string read_file(std::string fileName) {
    // Thanks for - https://stackoverflow.com/a/19922123
    std::ifstream inFile;
    inFile.open(fileName);
    std::stringstream strStream;
    strStream << inFile.rdbuf(); //read the file
    std::string str = strStream.str(); //str holds the content of the file
    return str;
}

bool already_running() {
    int value = 0;
    FILE * fp = popen("pgrep -xc \"batcheck\" -c", "r");
    fscanf(fp, "%d", &value);
    pclose(fp);
    return (value > 1);
}


//int get_battery_percentage() {
//    int value = 0;
//    FILE * fp = popen("cat /sys/class/power_supply/BAT*/capacity", "r");
//    fscanf(fp, "%d", &value);
//    pclose(fp);
//    return value;
//}

//bool get_battery_charging() {
//    bool is_charging = false;
//    char read_string[16];
//    FILE * fp = popen("cat /sys/class/power_supply/BAT*/status", "r");
//    fscanf(fp, "%s", read_string);
//    std::string str = std::string(read_string);
//    pclose(fp);
//    return (str == "Charging" || str == "Full");
//    // Functionally, Full doesn't change things either, so it can be a "charging" state.
//}

int get_battery_percentage() {
    glob_t the_glob;
    int worked_out = glob("/sys/class/power_supply/BAT*/capacity", 0, NULL, &the_glob);

    std::string percentage = "0";
    if (worked_out != 0) {
        std::cerr << "could not read battery percentage.\n";
        globfree(&the_glob);
        return -1;
    }
    else {
        percentage = read_file(
            std::string(the_glob.gl_pathv[0])
        );
    }
    globfree(&the_glob);
    return std::stoi(percentage);
}

int get_battery_charging() {
    glob_t the_glob;
    int worked_out = glob("/sys/class/power_supply/BAT*/status", 0, NULL, &the_glob);

    std::string charging;
    if (worked_out != 0) {
        std::cerr << "could not read battery charging.\n";
        globfree(&the_glob);
        return -1;
    }
    else {
        charging = read_file(
            std::string(the_glob.gl_pathv[0])
        );
    }
    globfree(&the_glob);
    return (charging == "Charging\n" || charging == "Full\n");
}


void send_message(std::string title, std::string message) {
    std::string cmd = "notify-send \"" + title + "\" \"" + message + "\"";
    system(cmd.c_str());
}

void send_message(std::string title, std::string message, bool urgent) {
    if (not urgent) {
        send_message(title, message);
        return;
    }
    std::string cmd = "notify-send -u critical \"" + title + "\" \"" + message + "\"";
    system(cmd.c_str());
}

void health_check() {
    int dunst_exists =
        system("which dunst > /dev/null");
    int notify_send_exists =
        system("which notify-send > /dev/null");
    if (dunst_exists != 0) {
        std::cerr << "command: `dunst` not found!\n";
    }
    if (notify_send_exists != 0) {
        std::cerr << "command: `notify-send` not found!\n";
    }
    if (dunst_exists != 0 || notify_send_exists != 0) {
        exit(1);
    }
}

int main() {
    if (already_running()) {
        std::cout << "another instance of batcheck is running, quitting.\n";
        exit(0);
    }
    health_check();
    std::cout << "battery is at: " << get_battery_percentage()
    << ", and charging is " << get_battery_charging() << "\n";
    std::cout << "batcheck is running.\n";
    do {
        int battery_charge = get_battery_percentage();
        bool is_charging = get_battery_charging();
        if (battery_charge < 0) {
            send_message("My man", "You don't seem to have a battery at all!");
            exit(0);
        }
        else if (battery_charge < low_battery_below && !is_charging) {
                send_message(
                    "Battery Alert",
                    "The battery is at: " + std::to_string(battery_charge) +
                    "%. Please consider charging.",
                    ((battery_charge < critical_battery_below) ? true : false));
        }
        sleep(wait_time);
    } while (true);

    return 0;
}
