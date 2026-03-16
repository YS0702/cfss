
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <limits>
#include <cstring>

#include "common.hpp"

using namespace std;

string forwardTypeFromNumber(int n)
{
    if (n == 1) return "UNCONDITIONAL";
    if (n == 2) return "NO_REPLY";
    if (n == 3) return "BUSY";
    return "NONE";
}

static void print_menu()
{
    cout << "\n===== CFSS CLIENT MENU =====" << endl;
    cout << "1. HELP" << endl;
    cout << "2. ADMIN_ADD" << endl;
    cout << "3. ADMIN_DEL" << endl;
    cout << "4. REGISTER" << endl;
    cout << "5. UNREGISTER" << endl;
    cout << "6. ACTIVATE FORWARDING (1=UNCONDITIONAL, 2=NO_REPLY, 3=BUSY)" << endl;
    cout << "7. DEACTIVATE FORWARDING" << endl;
    cout << "8. CALL" << endl;
    cout << "9. EXIT" << endl;
    cout << "10. TOGGLE BUSY (1=ON, 0=OFF)" << endl;
    cout << "Choose an option: " << endl;
}

static bool send_command_once(const string &server_ip, const string &command, string &response)
{
    response.clear();

    int sfd = socket(AF_INET, SOCK_STREAM, 0);

    if (sfd < 0)
    {
        perror("socket");
        return false;
    }

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));

    addr.sin_family = AF_INET;
    addr.sin_port   = htons(SERVER_PORT);

    if (inet_pton(AF_INET, server_ip.c_str(), &addr.sin_addr) != 1)
    {
        cerr << "Invalid IP" << endl;
        close(sfd);
        return false;
    }

    if (connect(sfd, (sockaddr *) &addr, sizeof(addr)) < 0)
    {
        perror("connect");
        close(sfd);
        return false;
    }

    string line = command + "\n";

    ssize_t sent = send(sfd, line.c_str(), line.size(), 0);
    if (sent < 0)
    {
        perror("send");
        close(sfd);
        return false;
    }

    char buf[4096];
    ssize_t n = recv(sfd, buf, sizeof(buf) - 1, 0);

    if (n < 0)
    {
        perror("recv");
        close(sfd);
        return false;
    }

    buf[n] = '\0';
    response.assign(buf);

    close(sfd);
    return true;
}

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        cerr << "Usage: " << argv[0] << " <server_ip>" << endl;
        cerr << "Example: " << argv[0] << " 127.0.0.1" << endl;
        return 1;
    }

    string server_ip = argv[1];

    while (true)
    {
        print_menu();

        int choice = 0;

        cout << "> ";

        if (!(cin >> choice))
        {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Enter a number." << endl;
            continue;
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        string cmd;

        if (choice == 1)
        {
            cmd = "HELP";

        }
        else if (choice == 2)
        {
            string adminPass, user, pass;
            cout << "Admin password: ";
            getline(cin, adminPass);
            cout << "New username: ";
            getline(cin, user);
            cout << "New user's password: ";
            getline(cin, pass);
            cmd = "ADMIN_ADD " + adminPass + " " + user + " " + pass;
        }
        else if (choice == 3)
        {
            string adminPass, user;
            cout << "Admin password: ";
            getline(cin, adminPass);
            cout << "Username to delete: ";
            getline(cin, user);
            cmd = "ADMIN_DEL " + adminPass + " " + user;
        }
        else if (choice == 4)
        {
            string user, pass;
            cout << "Username: ";
            getline(cin, user);
            cout << "Password: ";
            getline(cin, pass);
            cmd = "REGISTER " + user + " " + pass;
        }
        else if (choice == 5)
        {
            string user, pass;
            cout << "Username: ";
            getline(cin, user);
            cout << "Password: ";
            getline(cin, pass);
            cmd = "UNREGISTER " + user + " " + pass;
        }
        else if (choice == 6)
        {
            string user, pass, target;
            int typeNum;

            cout << "Username: ";
            getline(cin, user);

            cout << "Password: ";
            getline(cin, pass);

            cout << "Select Forward Type:\n";
            cout << "1. UNCONDITIONAL\n";
            cout << "2. NO_REPLY\n";
            cout << "3. BUSY\n";
            cout << "> ";
            cin >> typeNum;
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            string ftype = forwardTypeFromNumber(typeNum);
            if (ftype == "NONE")
            {
                cout << "Invalid forwarding type." << endl;
                continue;
            }

            cout << "Forward target user: ";
            getline(cin, target);

            cmd = "ACTIVATE " + user + " " + pass + " " + ftype + " " + target;
        }
        else if (choice == 7)
        {
            string user, pass;
            cout << "Username: ";
            getline(cin, user);
            cout << "Password: ";
            getline(cin, pass);
            cmd = "DEACTIVATE " + user + " " + pass;
        }
        else if (choice == 8)
        {
            string from, to;
            cout << "Caller (from): ";
            getline(cin, from);
            cout << "Callee (to): ";
            getline(cin, to);
            cmd = "CALL " + from + " " + to;
        }
        else if (choice == 9)
        {
            cout << "Exiting client." << endl;
            break;
        }
        else if (choice == 10)
        {
            string user, pass;
            int busyFlag;

            cout << "Username: ";
            getline(cin, user);

            cout << "Password: ";
            getline(cin, pass);

            cout << "Enter 1 for BUSY ON, 0 for BUSY OFF: ";
            cin >> busyFlag;
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            if (busyFlag == 1)
            {
                string target;
                cout << "Forward target user: ";
                getline(cin, target);
                cmd = "ACTIVATE " + user + " " + pass + " BUSY " + target;
            }
            else if (busyFlag == 0)
            {
                cmd = "DEACTIVATE " + user + " " + pass;
            }
            else
            {
                cout << "Invalid entry." << endl;
                continue;
            }
        }
        else
        {
            cout << "Invalid choice." << endl;
            continue;
        }

        string response;

        bool ok = send_command_once(server_ip, cmd, response);

        if (!ok)
        {
            cout << "Command failed. Is the server running?" << endl;
        }
        else
        {
            cout << "Server response: " << response;
        }
    }

    return 0;
}
