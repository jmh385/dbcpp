#pragma once
#include <string>
#include <any>
#include <unordered_map>

namespace storage
{
    class Storage
    {
    private:
        /* data */
    public:
        Storage(/* args */);
        virtual ~Storage();
        virtual void load(std::string path, std::string bucket, std::unordered_map<std::string, std::any> data) = 0;
        virtual void load_path(std::string path, std::unordered_map<std::string, std::unordered_map<std::string, std::any>> buckets) = 0;
        virtual std::unordered_map<std::string, std::any> get(std::string path, std::string bucket) = 0;
        virtual std::unordered_map<std::string, std::unordered_map<std::string, std::any>> get_path(std::string path) = 0;
        virtual bool remove(std::string path, std::string bucket) = 0;
    };

    Storage::Storage(/* args */)
    {
    }

    Storage::~Storage()
    {
    }

} // namespace storage
