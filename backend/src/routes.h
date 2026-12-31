#pragma once

#include "database.h"

#include <crow_all.h>

using App = crow::App<crow::CORSHandler>;

void register_routes(App& app, Database& database);
