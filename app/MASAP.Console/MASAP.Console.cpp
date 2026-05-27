#include <crow.h>

#include <masap/core/ConfigManager.hpp>
#include <masap/api/APIServer.hpp>

using namespace masap::config;
using namespace masap::api::apiserver;

int main()
{
    ConfigManager::load("../../Config.conf");

    auto& cfg = ConfigManager::get();

    APIServer server(cfg);
    server.run();
}
