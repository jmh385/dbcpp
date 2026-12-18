#pragma once
#include <any>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "storage.cpp"

namespace storage
{
    namespace
    {
        std::string csv_escape(const std::string &value)
        {
            std::string escaped;
            escaped.reserve(value.size() + 2);
            escaped.push_back('"');
            for (char c : value)
            {
                if (c == '"')
                {
                    escaped.push_back('"');
                }
                escaped.push_back(c);
            }
            escaped.push_back('"');
            return escaped;
        }

        std::vector<std::vector<std::string>> parse_csv(const std::string &text)
        {
            std::vector<std::vector<std::string>> rows;
            std::vector<std::string> row;
            std::string field;
            bool quoted = false;

            for (std::string::size_type i = 0; i < text.size(); ++i)
            {
                char c = text[i];
                if (quoted)
                {
                    if (c == '"')
                    {
                        if (i + 1 < text.size() && text[i + 1] == '"')
                        {
                            field.push_back('"');
                            ++i;
                        }
                        else
                        {
                            quoted = false;
                        }
                    }
                    else
                    {
                        field.push_back(c);
                    }
                    continue;
                }

                if (c == '"')
                {
                    quoted = true;
                }
                else if (c == ',')
                {
                    row.push_back(std::move(field));
                    field.clear();
                }
                else if (c == '\n')
                {
                    row.push_back(std::move(field));
                    field.clear();
                    rows.push_back(std::move(row));
                    row.clear();
                }
                else if (c != '\r')
                {
                    field.push_back(c);
                }
            }

            if (!field.empty() || !row.empty())
            {
                row.push_back(std::move(field));
                rows.push_back(std::move(row));
            }
            return rows;
        }

        std::string encode_list(const std::vector<std::string> &values)
        {
            std::string encoded = std::to_string(values.size()) + ";";
            for (std::string::size_type i = 0; i < values.size(); ++i)
            {
                if (i != 0)
                {
                    encoded.push_back(',');
                }
                for (char c : values[i])
                {
                    if (c == '\\' || c == ',')
                    {
                        encoded.push_back('\\');
                    }
                    encoded.push_back(c);
                }
            }
            return encoded;
        }

        std::vector<std::string> decode_list(const std::string &text)
        {
            std::string::size_type separator = text.find(';');
            if (separator == std::string::npos)
            {
                throw std::runtime_error("Invalid encoded string list");
            }
            std::string::size_type expected = std::stoul(text.substr(0, separator));

            std::vector<std::string> values;
            values.reserve(expected);
            std::string current;
            bool escaped = false;
            for (std::string::size_type i = separator + 1; i < text.size(); ++i)
            {
                char c = text[i];
                if (escaped)
                {
                    current.push_back(c);
                    escaped = false;
                }
                else if (c == '\\')
                {
                    escaped = true;
                }
                else if (c == ',')
                {
                    values.push_back(std::move(current));
                    current.clear();
                }
                else
                {
                    current.push_back(c);
                }
            }
            if (values.size() < expected)
            {
                values.push_back(std::move(current));
            }
            if (values.size() != expected)
            {
                throw std::runtime_error("Invalid encoded string list");
            }
            return values;
        }

        void encode_any(const std::any &value, std::string &type, std::string &text)
        {
            if (const int *int_value = std::any_cast<int>(&value))
            {
                type = "int";
                text = std::to_string(*int_value);
                return;
            }
            if (const double *double_value = std::any_cast<double>(&value))
            {
                type = "double";
                std::ostringstream out;
                out << std::setprecision(17) << *double_value;
                text = out.str();
                return;
            }
            if (const bool *bool_value = std::any_cast<bool>(&value))
            {
                type = "bool";
                text = *bool_value ? "1" : "0";
                return;
            }
            if (const std::string *string_value = std::any_cast<std::string>(&value))
            {
                type = "string";
                text = *string_value;
                return;
            }
            if (const std::vector<std::string> *list_value = std::any_cast<std::vector<std::string>>(&value))
            {
                type = "strings";
                text = encode_list(*list_value);
                return;
            }
            throw std::runtime_error("CSV storage does not support this record value type");
        }

        std::any decode_any(const std::string &type, const std::string &text)
        {
            if (type == "int")
            {
                return std::any(std::stoi(text));
            }
            if (type == "double")
            {
                return std::any(std::stod(text));
            }
            if (type == "bool")
            {
                return std::any(text == "1");
            }
            if (type == "string")
            {
                return std::any(text);
            }
            if (type == "strings")
            {
                return std::any(decode_list(text));
            }
            throw std::runtime_error("Unknown CSV storage value type '" + type + "'");
        }

        std::string encode_segment(const std::string &segment)
        {
            static const char hex[] = "0123456789ABCDEF";
            std::string encoded;
            encoded.reserve(segment.size());
            for (unsigned char c : segment)
            {
                bool safe = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                            (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-';
                if (safe)
                {
                    encoded.push_back(static_cast<char>(c));
                    continue;
                }
                encoded.push_back('%');
                encoded.push_back(hex[(c >> 4) & 0x0F]);
                encoded.push_back(hex[c & 0x0F]);
            }
            if (encoded.empty())
            {
                encoded = "_";
            }
            return encoded;
        }
    } // namespace

    class CsvStorage : public Storage
    {
    private:
        using Record = std::unordered_map<std::string, std::any>;
        using BucketMap = std::unordered_map<std::string, Record>;
        using PathMap = std::unordered_map<std::string, BucketMap>;

        std::filesystem::path root;
        PathMap paths;

        std::filesystem::path path_file(const std::string &path) const;
        void persist(const std::string &path) const;
        void load_all();

    public:
        explicit CsvStorage(std::filesystem::path root);
        ~CsvStorage() override;
        void load(std::string path, std::string bucket, std::unordered_map<std::string, std::any> data) override;
        void load_path(std::string path, std::unordered_map<std::string, std::unordered_map<std::string, std::any>> buckets) override;
        std::unordered_map<std::string, std::any> get(std::string path, std::string bucket) override;
        std::unordered_map<std::string, std::unordered_map<std::string, std::any>> get_path(std::string path) override;
        bool remove(std::string path, std::string bucket) override;
    };

    CsvStorage::CsvStorage(std::filesystem::path root) : root(std::move(root))
    {
        if (this->root.empty())
        {
            throw std::invalid_argument("Storage root must not be empty");
        }
        std::error_code error;
        std::filesystem::create_directories(this->root, error);
        if (error)
        {
            throw std::runtime_error("Cannot create CSV storage directory '" + this->root.string() + "': " + error.message());
        }
        this->load_all();
    }

    CsvStorage::~CsvStorage()
    {
    }

    std::filesystem::path CsvStorage::path_file(const std::string &path) const
    {
        std::filesystem::path file = this->root;
        std::string::size_type start = 0;
        while (start <= path.size())
        {
            std::string::size_type end = path.find('/', start);
            std::string segment = path.substr(start, end == std::string::npos ? std::string::npos : end - start);
            file /= encode_segment(segment);
            if (end == std::string::npos)
            {
                break;
            }
            start = end + 1;
        }
        file += ".csv";
        return file;
    }

    void CsvStorage::persist(const std::string &path) const
    {
        std::filesystem::path file = this->path_file(path);
        PathMap::const_iterator it = this->paths.find(path);
        if (it == this->paths.end() || it->second.empty())
        {
            std::error_code error;
            std::filesystem::remove(file, error);
            return;
        }

        std::error_code error;
        std::filesystem::create_directories(file.parent_path(), error);
        if (error)
        {
            throw std::runtime_error("Cannot create CSV storage directory '" + file.parent_path().string() + "': " + error.message());
        }

        std::ostringstream out;
        out << csv_escape("path") << ',' << csv_escape("bucket") << ',' << csv_escape("field")
            << ',' << csv_escape("type") << ',' << csv_escape("value") << '\n';
        for (const std::pair<const std::string, BucketMap::mapped_type> &bucket : it->second)
        {
            for (const std::pair<const std::string, std::any> &field : bucket.second)
            {
                std::string type;
                std::string text;
                encode_any(field.second, type, text);
                out << csv_escape(path) << ',' << csv_escape(bucket.first) << ',' << csv_escape(field.first)
                    << ',' << csv_escape(type) << ',' << csv_escape(text) << '\n';
            }
        }

        std::ofstream stream(file, std::ios::binary | std::ios::trunc);
        if (!stream)
        {
            throw std::runtime_error("Cannot write CSV storage file '" + file.string() + "'");
        }
        stream << out.str();
        stream.flush();
        if (!stream)
        {
            throw std::runtime_error("Failed to write CSV storage file '" + file.string() + "'");
        }
    }

    void CsvStorage::load_all()
    {
        std::error_code error;
        if (!std::filesystem::exists(this->root, error))
        {
            return;
        }

        std::filesystem::recursive_directory_iterator it(this->root, error);
        std::filesystem::recursive_directory_iterator end;
        if (error)
        {
            throw std::runtime_error("Cannot read CSV storage directory '" + this->root.string() + "': " + error.message());
        }

        for (; it != end; it.increment(error))
        {
            if (error)
            {
                throw std::runtime_error("Cannot read CSV storage directory '" + this->root.string() + "': " + error.message());
            }
            if (!it->is_regular_file() || it->path().extension() != ".csv")
            {
                continue;
            }

            std::ifstream stream(it->path(), std::ios::binary);
            if (!stream)
            {
                throw std::runtime_error("Cannot read CSV storage file '" + it->path().string() + "'");
            }
            std::ostringstream buffer;
            buffer << stream.rdbuf();
            if (stream.bad())
            {
                throw std::runtime_error("Failed to read CSV storage file '" + it->path().string() + "'");
            }

            std::vector<std::vector<std::string>> rows = parse_csv(buffer.str());
            for (std::vector<std::string>::size_type row_index = 0; row_index < rows.size(); ++row_index)
            {
                const std::vector<std::string> &row = rows[row_index];
                if (row.size() == 1 && row.front().empty())
                {
                    continue;
                }
                if (row.size() != 5)
                {
                    throw std::runtime_error("Invalid CSV storage row in '" + it->path().string() + "' at line " + std::to_string(row_index + 1));
                }
                if (row[0] == "path" && row[1] == "bucket" && row[2] == "field" && row[3] == "type" && row[4] == "value")
                {
                    continue;
                }
                this->paths[row[0]][row[1]][row[2]] = decode_any(row[3], row[4]);
            }
        }
    }

    void CsvStorage::load(std::string path, std::string bucket, std::unordered_map<std::string, std::any> data)
    {
        this->paths[path].insert_or_assign(std::move(bucket), std::move(data));
        this->persist(path);
    }

    void CsvStorage::load_path(std::string path, std::unordered_map<std::string, std::unordered_map<std::string, std::any>> buckets)
    {
        this->paths.insert_or_assign(path, std::move(buckets));
        this->persist(path);
    }

    std::unordered_map<std::string, std::any> CsvStorage::get(std::string path, std::string bucket)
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

    std::unordered_map<std::string, std::unordered_map<std::string, std::any>> CsvStorage::get_path(std::string path)
    {
        PathMap::const_iterator path_it = this->paths.find(path);
        if (path_it == this->paths.end())
        {
            return BucketMap();
        }
        return path_it->second;
    }

    bool CsvStorage::remove(std::string path, std::string bucket)
    {
        PathMap::iterator path_it = this->paths.find(path);
        if (path_it == this->paths.end())
        {
            return false;
        }
        if (path_it->second.erase(bucket) == 0)
        {
            return false;
        }
        if (path_it->second.empty())
        {
            this->paths.erase(path_it);
        }
        this->persist(path);
        return true;
    }

} // namespace storage
