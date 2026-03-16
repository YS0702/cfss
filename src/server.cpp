#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <thread>
#include <vector>
#include <string>
#include <cstring>
#include <iostream>
#include <sstream>

#include "common.hpp"
#include "logger.hpp"
#include "json_db.hpp"
#include "protocol.hpp"

using namespace std;

static const string ADMIN_PASS = "admin";

static string handle_command(JsonDb &db, const string &line)
{
    vector<string> tok = split_tokens(line);

    if (tok.empty())
    {
        return "ERR empty\n";
    }

    string cmd = to_upper_copy(tok[0]);

    if (cmd == "HELP")
    {
        return "OK Commands: HELP | ADMIN_ADD <adminPass> <user> <pass> | ADMIN_DEL <adminPass> <user> | "
               "REGISTER <user> <pass> | UNREGISTER <user> <pass> | "
               "ACTIVATE <user> <pass> <UNCONDITIONAL|NO_REPLY|BUSY> <targetUser> | "
               "DEACTIVATE <user> <pass> | CALL <from> <to>\n";
    }

    if (cmd == "ADMIN_ADD" && tok.size() == 4)
    {
        if (tok[1] != ADMIN_PASS)
        {
            return "ERR admin_auth\n";
        }

        bool ok = db.add_user(tok[2], tok[3]);

        db.save();

        if (ok)
        {
            Logger::log(LogLevel::INFO, "ADMIN_ADD user=" + tok[2] + " OK");
            return "OK admin_add\n";
        }
        else
        {
            Logger::log(LogLevel::INFO, "ADMIN_ADD user=" + tok[2] + " EXISTS");
            return "ERR exists\n";
        }
    }

    if (cmd == "ADMIN_DEL" && tok.size() == 3)
    {
        if (tok[1] != ADMIN_PASS)
        {
            return "ERR admin_auth\n";
        }

        bool ok = db.del_user(tok[2]);

        db.save();

        if (ok)
        {
            Logger::log(LogLevel::INFO, "ADMIN_DEL user=" + tok[2] + " OK");
            return "OK admin_del\n";
        }
        else
        {
            Logger::log(LogLevel::INFO, "ADMIN_DEL user=" + tok[2] + " NOUSER");
            return "ERR nouser\n";
        }
    }

    if (cmd == "REGISTER" && tok.size() == 3)
    {
        if (!db.auth(tok[1], tok[2]))
        {
            return "ERR auth\n";
        }

        bool ok = db.set_registered(tok[1], true);

        db.save();

        if (ok)
        {
            Logger::log(LogLevel::INFO, "REGISTER user=" + tok[1] + " OK");
            return "OK register\n";
        }
        else
        {
            Logger::log(LogLevel::INFO, "REGISTER user=" + tok[1] + " NOUSER");
            return "ERR nouser\n";
        }
    }

    if (cmd == "UNREGISTER" && tok.size() == 3)
    {
        if (!db.auth(tok[1], tok[2]))
        {
            return "ERR auth\n";
        }

        bool ok = db.set_registered(tok[1], false);

        db.save();

        if (ok)
        {
            Logger::log(LogLevel::INFO, "UNREGISTER user=" + tok[1] + " OK");
            return "OK unregister\n";
        }
        else
        {
            Logger::log(LogLevel::INFO, "UNREGISTER user=" + tok[1] + " NOUSER");
            return "ERR nouser\n";
        }
    }

    if (cmd == "ACTIVATE" && tok.size() == 5)
    {
        string user = tok[1];
        string pass = tok[2];

        if (!db.auth(user, pass))
        {
            return "ERR auth\n";
        }

        optional<bool> reg = db.is_registered(user);

        if (!reg.has_value() || !reg.value())
        {
            return "ERR not_registered\n";
        }

        string t = to_upper_copy(tok[3]);

        ForwardType ft = ForwardType::NONE;

        if (t == "UNCONDITIONAL")      { ft = ForwardType::UNCONDITIONAL; }
        else if (t == "NO_REPLY")      { ft = ForwardType::NO_REPLY; }
        else if (t == "BUSY")          { ft = ForwardType::BUSY; }
        else                           { return "ERR bad_type\n"; }

        bool ok = db.set_forward(user, ft, tok[4]);

        db.save();

        if (ok)
        {
            Logger::log(LogLevel::INFO, "ACTIVATE user=" + user + " type=" + t + " target=" + tok[4] + " OK");
            return "OK activate\n";
        }
        else
        {
            Logger::log(LogLevel::INFO, "ACTIVATE user=" + user + " NOUSER");
            return "ERR nouser\n";
        }
    }

    if (cmd == "DEACTIVATE" && tok.size() == 3)
    {
        string user = tok[1];
        string pass = tok[2];

        if (!db.auth(user, pass))
        {
            return "ERR auth\n";
        }

        bool ok = db.set_forward(user, ForwardType::NONE, "");

        db.save();

        if (ok)
        {
            Logger::log(LogLevel::INFO, "DEACTIVATE user=" + user + " OK");
            return "OK deactivate\n";
        }
        else
        {
            Logger::log(LogLevel::INFO, "DEACTIVATE user=" + user + " NOUSER");
            return "ERR nouser\n";
        }
    }

    if (cmd == "CALL" && tok.size() == 3)
    {
        string from = tok[1];
        string to   = tok[2];

        if (!db.user_exists(to))
        {
            return "ERR callee_unknown\n";
        }

        std::pair<ForwardType, std::string> fwd = db.get_forward(to);
        ForwardType ftype = fwd.first;
        std::string target = fwd.second;

        std::string final_to = to;
        std::string note = "direct";

        if (ftype != ForwardType::NONE)
        {
            if (ftype == ForwardType::UNCONDITIONAL)
            {
                final_to = target;
                note = "forwarded_unconditional";
            }
            else if (ftype == ForwardType::NO_REPLY)
            {
                final_to = target;
                note = "forwarded_no_reply";
            }
            else if (ftype == ForwardType::BUSY)
            {
                final_to = target;
                note = "forwarded_busy";
            }
        }

        Logger::log(LogLevel::INFO, "CALL " + from + " -> " + to + " => " + final_to + " (" + note + ")");

        std::ostringstream oss;
        oss << "OK call " << from << " -> " << final_to << " (" << note << ")\n";
        return oss.str();
    }

    return "ERR unknown\n";
}

static void client_thread(int cfd, sockaddr_in caddr, JsonDb &db)
{
    char ip[64];
    std::memset(ip, 0, sizeof(ip));
    inet_ntop(AF_INET, &caddr.sin_addr, ip, sizeof(ip));

    int port = static_cast<int>(ntohs(caddr.sin_port));

    Logger::log(LogLevel::INFO, string("CLIENT connected: ") + ip + ":" + to_string(port));

    std::string buf;
    buf.reserve(1024);

    char tmp[512];

    while (true)
    {
        ssize_t n = recv(cfd, tmp, sizeof(tmp) - 1, 0);

        if (n <= 0)
        {
            break;
        }

        tmp[n] = '\0';
        buf.append(tmp);

        size_t pos = 0;

        while ((pos = buf.find('\n')) != string::npos)
        {
            std::string line = buf.substr(0, pos);
            buf.erase(0, pos + 1);

            std::string resp = handle_command(db, line);
            send(cfd, resp.c_str(), resp.size(), 0);
        }
    }

    Logger::log(LogLevel::INFO, string("CLIENT disconnected: ") + ip + ":" + to_string(port));
    close(cfd);
}

int main()
{
    Logger::init("logs/server.log");
    Logger::set_level(LogLevel::DEBUG);

    JsonDb db("data/users.json");
    db.save();

    int sfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sfd < 0)
    {
        perror("socket");
        return 1;
    }

    int opt = 1;
    setsockopt(sfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port        = htons(SERVER_PORT);

    if (bind(sfd, (sockaddr *) &addr, sizeof(addr)) < 0)
    {
        perror("bind");
        return 1;
    }

    if (listen(sfd, 16) < 0)
    {
        perror("listen");
        return 1;
    }

    Logger::log(LogLevel::INFO, string("CFSS Server listening on port ") + to_string(SERVER_PORT));

    while (true)
    {
        sockaddr_in caddr;
        std::memset(&caddr, 0, sizeof(caddr));
        socklen_t clen = sizeof(caddr);

        int cfd = accept(sfd, (sockaddr *) &caddr, &clen);

        if (cfd < 0)
        {
            perror("accept");
            continue;
        }

        std::thread th(client_thread, cfd, caddr, std::ref(db));
        th.detach();
    }

    close(sfd);
    return 0;
}
