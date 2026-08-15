#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <chrono>
#include <thread>

#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#endif

using namespace std;

struct Position {
    int x;
    int y;
};

struct Vehicle {
    Position pos;
    int dirX;
    int dirY;
    bool police;
};

class GTAPrototype {
private:
    static const int MAP_WIDTH = 20;
    static const int MAP_HEIGHT = 18;

    Position player;
    vector<Vehicle> cars;
    vector<Position> pickups;
    int health = 100;
    int money = 0;
    int wanted = 0;
    bool running = true;
    bool gameWon = false;
    bool gameLost = false;

    void spawnCars() {
        cars.clear();
        for (int i = 0; i < 6; ++i) {
            Vehicle v;
            v.pos.x = rand() % MAP_WIDTH;
            v.pos.y = rand() % MAP_HEIGHT;
            if (v.pos.x == player.x && v.pos.y == player.y) {
                v.pos.x = (v.pos.x + 2) % MAP_WIDTH;
            }
            v.dirX = (rand() % 3) - 1;
            v.dirY = (rand() % 3) - 1;
            if (v.dirX == 0 && v.dirY == 0) {
                v.dirX = 1;
            }
            v.police = (i >= 4);
            cars.push_back(v);
        }
    }

    void spawnPickups() {
        pickups.clear();
        for (int i = 0; i < 5; ++i) {
            Position p;
            p.x = rand() % MAP_WIDTH;
            p.y = rand() % MAP_HEIGHT;
            if (p.x == player.x && p.y == player.y) {
                p.x = (p.x + 1) % MAP_WIDTH;
            }
            pickups.push_back(p);
        }
    }

    bool collides(int x1, int y1, int x2, int y2) const {
        return x1 == x2 && y1 == y2;
    }

    void updateWantedLevel() {
        if (wanted > 5) wanted = 5;
    }

    void handlePlayerMove(int dx, int dy) {
        int newX = player.x + dx;
        int newY = player.y + dy;

        if (newX < 0) newX = 0;
        if (newX >= MAP_WIDTH) newX = MAP_WIDTH - 1;
        if (newY < 0) newY = 0;
        if (newY >= MAP_HEIGHT) newY = MAP_HEIGHT - 1;

        player.x = newX;
        player.y = newY;

        for (auto &car : cars) {
            if (collides(player.x, player.y, car.pos.x, car.pos.y)) {
                health -= 15;
                wanted += 1;
                updateWantedLevel();
                car.pos.x = rand() % MAP_WIDTH;
                car.pos.y = rand() % MAP_HEIGHT;
                if (health <= 0) {
                    gameLost = true;
                    running = false;
                }
            }
        }

        for (size_t i = 0; i < pickups.size(); ++i) {
            if (collides(player.x, player.y, pickups[i].x, pickups[i].y)) {
                money += 20;
                pickups.erase(pickups.begin() + static_cast<int>(i));
                wanted = max(0, wanted - 1);
                if (money >= 100) {
                    gameWon = true;
                    running = false;
                }
                break;
            }
        }
    }

    void moveCars() {
        for (auto &car : cars) {
            int nextX = car.pos.x + car.dirX;
            int nextY = car.pos.y + car.dirY;

            if (nextX < 0 || nextX >= MAP_WIDTH || nextY < 0 || nextY >= MAP_HEIGHT) {
                car.dirX *= -1;
                car.dirY *= -1;
                nextX = car.pos.x + car.dirX;
                nextY = car.pos.y + car.dirY;
            }

            car.pos.x = nextX;
            car.pos.y = nextY;

            if (car.police && collides(player.x, player.y, car.pos.x, car.pos.y)) {
                health -= 10;
                wanted += 1;
                updateWantedLevel();
                if (health <= 0) {
                    gameLost = true;
                    running = false;
                }
            }
        }
    }

    char getTile(int x, int y) const {
        if (x == player.x && y == player.y) return 'P';

        for (const auto &car : cars) {
            if (car.pos.x == x && car.pos.y == y) {
                return car.police ? 'C' : 'V';
            }
        }

        for (const auto &pickup : pickups) {
            if (pickup.x == x && pickup.y == y) return '$';
        }

        return '.';
    }

    void render() {
#ifdef _WIN32
        system("cls");
#else
        cout << "\033[2J\033[H";
#endif

        cout << "========================================\n";
        cout << " GTA STYLE ARCADE PROTOTYPE\n";
        cout << "========================================\n";
        cout << "HP: " << health << " | Money: $" << money << " | Wanted: ";
        for (int i = 0; i < wanted; ++i) cout << "*";
        cout << "\n\n";

        for (int y = 0; y < MAP_HEIGHT; ++y) {
            for (int x = 0; x < MAP_WIDTH; ++x) {
                cout << getTile(x, y) << ' ';
            }
            cout << '\n';
        }

        cout << "\nControls: W A S D to move, Q to quit\n";
        cout << "Mission: collect $100 cash without dying.\n";
        cout << "========================================\n";
    }

public:
    GTAPrototype() {
        srand(static_cast<unsigned int>(time(nullptr)));
        player.x = MAP_WIDTH / 2;
        player.y = MAP_HEIGHT / 2;
        spawnCars();
        spawnPickups();
    }

    void handleInput() {
        if (!running) return;

#ifdef _WIN32
        if (_kbhit()) {
            char c = _getch();
            if (c == 'q' || c == 'Q') {
                running = false;
                return;
            }
            switch (c) {
                case 'w': case 'W': handlePlayerMove(0, -1); break;
                case 'a': case 'A': handlePlayerMove(-1, 0); break;
                case 's': case 'S': handlePlayerMove(0, 1); break;
                case 'd': case 'D': handlePlayerMove(1, 0); break;
            }
        }
#else
        int ch = getchar();
        if (ch == 'q' || ch == 'Q') {
            running = false;
            return;
        }
        switch (ch) {
            case 'w': case 'W': handlePlayerMove(0, -1); break;
            case 'a': case 'A': handlePlayerMove(-1, 0); break;
            case 's': case 'S': handlePlayerMove(0, 1); break;
            case 'd': case 'D': handlePlayerMove(1, 0); break;
        }
#endif
    }

    void run() {
        while (running) {
            render();
            handleInput();
            moveCars();
            this_thread::sleep_for(chrono::milliseconds(120));
        }

        render();
        cout << "\n";
        if (gameWon) {
            cout << "Mission complete! You escaped with the cash.\n";
        } else if (gameLost) {
            cout << "You were busted! Game over.\n";
        } else {
            cout << "You quit the city.\n";
        }
    }
};

int main() {
    cout << "Loading city...\n";
    GTAPrototype game;
    game.run();
    return 0;
}
