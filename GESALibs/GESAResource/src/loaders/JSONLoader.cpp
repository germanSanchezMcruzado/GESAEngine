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
    }
}