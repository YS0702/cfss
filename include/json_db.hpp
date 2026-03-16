#pragma once

#include <string>
#include <fstream>
#include <mutex>
#include <optional>

#include "third_party/json.hpp"
#include "protocol.hpp"

using json = nlohmann::json;

struct User
{
    std::string password;
    bool registered;
    ForwardType ftype;
    std::string ftarget;
};

class JsonDb
{
private:
    std::string path_;
    json db_;
    std::mutex mtx_;

public:
    explicit JsonDb(std::string path)
        : path_(std::move(path))
    {
        load();
    }

    void load()
    {
        std::lock_guard<std::mutex> lk(mtx_);

        std::ifstream ifs(path_);

        if (ifs.good())
        {
            ifs >> db_;
        }
        else
        {
            db_ = json::object();
            db_["users"] = json::object();
        }
    }

    void save()
    {
        std::lock_guard<std::mutex> lk(mtx_);
        std::ofstream ofs(path_, std::ios::trunc);
        ofs << db_.dump(2);
    }

    bool user_exists(const std::string &u)
    {
        std::lock_guard<std::mutex> lk(mtx_);
        if (!db_.contains("users")) { return false; }
        return db_["users"].contains(u);
    }

    bool add_user(const std::string &u, const std::string &p)
    {
        std::lock_guard<std::mutex> lk(mtx_);

        if (!db_.contains("users"))
        {
            db_["users"] = json::object();
        }

        if (db_["users"].contains(u))
        {
            return false;
        }

        db_["users"][u] = {
            { "password", p },
            { "registered", false },
            { "forward_type", "NONE" },
            { "forward_target", "" }
        };

        return true;
    }

    bool del_user(const std::string &u)
    {
        std::lock_guard<std::mutex> lk(mtx_);

        if (!db_["users"].contains(u)) { return false; }

        db_["users"].erase(u);
        return true;
    }

    bool auth(const std::string &u, const std::string &p)
    {
        std::lock_guard<std::mutex> lk(mtx_);

        if (!db_["users"].contains(u)) { return false; }

        std::string pass = db_["users"][u]["password"].get<std::string>();
        return pass == p;
    }

    bool set_registered(const std::string &u, bool r)
    {
        std::lock_guard<std::mutex> lk(mtx_);

        if (!db_["users"].contains(u)) { return false; }

        db_["users"][u]["registered"] = r;
        return true;
    }

    std::optional<bool> is_registered(const std::string &u)
    {
        std::lock_guard<std::mutex> lk(mtx_);

        if (!db_["users"].contains(u)) { return std::nullopt; }

        return db_["users"][u]["registered"].get<bool>();
    }

    bool set_forward(const std::string &u, ForwardType t, const std::string &target)
    {
        std::lock_guard<std::mutex> lk(mtx_);

        if (!db_["users"].contains(u)) { return false; }

        db_["users"][u]["forward_type"] = forward_type_to_string(t);
        db_["users"][u]["forward_target"] = target;

        return true;
    }

    std::pair<ForwardType, std::string> get_forward(const std::string &u)
    {
        std::lock_guard<std::mutex> lk(mtx_);

        ForwardType ft = ForwardType::NONE;
        std::string target = "";

        if (db_["users"].contains(u))
        {
            std::string t = db_["users"][u]["forward_type"].get<std::string>();
            target = db_["users"][u]["forward_target"].get<std::string>();

            if (t == "UNCONDITIONAL") { ft = ForwardType::UNCONDITIONAL; }
            else if (t == "NO_REPLY")  { ft = ForwardType::NO_REPLY; }
            else if (t == "BUSY")      { ft = ForwardType::BUSY; }
            else                       { ft = ForwardType::NONE; }
        }

        return { ft, target };
    }
};
