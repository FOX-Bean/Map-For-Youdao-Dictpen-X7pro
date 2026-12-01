
#pragma once

#include "Exception.hpp"
#include <sqlite3/sqlite3.h>

#define THROW_DATABASE_ERROR(message) throw DatabaseError(__FILE__, __LINE__, message)

class DatabaseError : public Exception
{
public:
    DatabaseError(const char *file, int line,
                  sqlite3 *conn)
        : Exception(file, line, "Database error: " + std::string(sqlite3_errmsg(conn))) {}
};
