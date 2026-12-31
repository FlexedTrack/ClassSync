// The HTTP API. See README.md for what each endpoint accepts and returns.
#pragma once

#include "database.h"

#include <crow_all.h>

// CORSHandler lets a frontend served from another address call this API.
using App = crow::App<crow::CORSHandler>;

// The database must outlive the app.
void register_routes(App& app, Database& database);
