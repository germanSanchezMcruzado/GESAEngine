#include "GESA.h"
#include <filesystem>

#ifdef _WIN32
    #include <windows.h>
#elif __APPLE__
    #include <mach-o/dyld.h>
    #include <climits>
#elif __linux__
    #include <unistd.h>
    #include <climits>
#endif

int main()
{
    #ifdef _WIN32
        char buffer[MAX_PATH];
        GetModuleFileNameA(NULL, buffer, MAX_PATH);
    #elif __APPLE__
        char buffer[PATH_MAX];
        uint32_t bufSize = PATH_MAX;
        _NSGetExecutablePath(buffer, &bufSize);
    #elif __linux__
        char buffer[PATH_MAX];
        ssize_t len = readlink("/proc/self/exe", buffer, PATH_MAX);
        buffer[len] = '\0';
    #endif

        std::filesystem::path exePath(buffer);
        std::string configPath = (exePath.parent_path() / "engineConfig.json").string();

        if (!GESA::init(configPath, "running"))
        {
            return -1;
        }

        while (GESA::run()) {}

        GESA::shutdown();
        return 0;
}