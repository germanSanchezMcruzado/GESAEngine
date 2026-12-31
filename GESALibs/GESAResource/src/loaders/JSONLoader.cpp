#include "JSONLoader.h"
#include "interfaces/Log.h"

namespace GESA
{
    namespace Resource
    {
        bool JSONLoader::load(const std::vector<uint8_t>& data, void* memory)
        {
            try
            {
                nlohmann::json parsed = nlohmann::json::parse(data.begin(), data.end());
                new (memory) JSON(parsed);
                GESA_VERBOSE("JSON resource loaded successfully");
                return true;
            }
            catch (const nlohmann::json::parse_error& e)
            {
                GESA_ERROR("JSON parse error: " + std::string(e.what()));
                return false;
            }
        }

        bool JSONLoader::save(void* memory, std::vector<uint8_t>& outData)
        {
            if (!memory) return false;

            try
            {
                JSON* json = static_cast<JSON*>(memory);
                std::string dumped = json->data.dump(4); 

                outData.assign(dumped.begin(), dumped.end());

                GESA_VERBOSE("JSON resource saved in OUTDATA");
                return true;
            }
            catch (const nlohmann::json::exception& e)
            {
                GESA_ERROR("JSON save error: " + std::string(e.what()));
                return false;
            }
        }

        bool JSONLoader::rename(void* memory, [[maybe_unused]] const std::string& newName)
        {
            if (!memory) return false;

            //nothing to do here the file will be renamed by the manager not internal dependent name
            GESA_VERBOSE("JSON resource renamed correctly");
            return true;

        }

        bool JSONLoader::move(void* memory, [[maybe_unused]] const std::string& newPath)
        {
            if (!memory) return false;

            //nothing to do here the file will be moved by the manager not internal dependent name
            GESA_VERBOSE("JSON resource moved correctly");
            return true;
        }

        bool JSONLoader::remove(void* memory)
        {
            if (!memory) return false;

            //Nothing to do here, the manager will call dtor
            GESA_VERBOSE("JSON resource removed correctly");
            return true;
        }

        bool JSONLoader::create(void* memory)
        {
            if (memory == nullptr) return false;

            try
            {
                new (memory) JSON();
                GESA_VERBOSE("JSON resource created successfully");
                return true;
            }
            catch (const std::exception& e)
            {
                GESA_ERROR("JSON create empty error: " + std::string(e.what()));
                return false;
            }
        }
    }
}