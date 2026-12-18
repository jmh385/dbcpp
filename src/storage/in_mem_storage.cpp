#pragma once
#include <any>
#include <string>
#include <unordered_map>
#include <utility>
#include "storage.cpp"

namespace storage
{
    class InMemStorage : public Storage
    {
    private:
        using Record = std::unordered_map<std::string, std::any>;
        using BucketMap = std::unordered_map<std::string, Record>;
        using PathMap = std::unordered_map<std::string, BucketMap>;
        PathMap paths;

    public:
        InMemStorage(/* args */);
        ~InMemStorage();
        void load(std::string path, std::string bucket, std::unordered_map<std::string, std::any> data) override;
        void load_path(std::string path, std::unordered_map<std::string, std::unordered_map<std::string, std::any>> buckets) override;
        std::unordered_map<std::string, std::any> get(std::string path, std::string bucket) override;
        std::unordered_map<std::string, std::unordered_map<std::string, std::any>> get_path(std::string path) override;
        bool remove(std::string path, std::string bucket) override;
    };

    InMemStorage::InMemStorage(/* args */)
    {
    }

    InMemStorage::~InMemStorage()
    {
    }

    void InMemStorage::load(std::string path, std::string bucket, std::unordered_map<std::string, std::any> data)
    {
        BucketMap &buckets = this->paths[std::move(path)];
        buckets.insert_or_assign(std::move(bucket), std::move(data));
    }

    void InMemStorage::load_path(std::string path, std::unordered_map<std::string, std::unordered_map<std::string, std::any>> buckets)
    {
        this->paths.insert_or_assign(std::move(path), std::move(buckets));
    }

    std::unordered_map<std::string, std::any> InMemStorage::get(std::string path, std::string bucket)
    {
        PathMap::const_iterator path_it = this->paths.find(path);
        if (path_it == this->paths.end())
        {
            return Record();
        }

        BucketMap::const_iterator bucket_it = path_it->second.find(bucket);
        if (bucket_it == path_it->second.end())
        {
            return Record();
        }

        return bucket_it->second;
    }

    std::unordered_map<std::string, std::unordered_map<std::string, std::any>> InMemStorage::get_path(std::string path)
    {
        PathMap::const_iterator path_it = this->paths.find(path);
        if (path_it == this->paths.end())
        {
            return BucketMap();
        }
        return path_it->second;
    }

    bool InMemStorage::remove(std::string path, std::string bucket)
    {
        PathMap::iterator path_it = this->paths.find(path);
        if (path_it == this->paths.end())
        {
            return false;
        }

        BucketMap::size_type removed = path_it->second.erase(bucket);
        if (removed == 0)
        {
            return false;
        }

        if (path_it->second.empty())
        {
            this->paths.erase(path_it);
        }
        return true;
    }

} // namespace storage
